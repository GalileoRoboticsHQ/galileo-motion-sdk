/**
 * @file galileo_jni.cpp
 * @brief galileo robot SDK 的 JNI 桥接层
 *
 * 职责：
 *  - 托管 HermesMMCore / CServiceClient / RobotStateClient / SportClient 生命周期
 *  - 内部事件泵线程周期调用 ChannelEventLoop()（对齐 C++ normal 示例的心跳节奏）
 *  - C++ 结构体 <-> Java 数据对象转换
 *
 * 线程模型：v1 为同步轮询 API（与 C++ SDK 一致）。状态 getter 可能触发阻塞
 * RPC（未收到订阅数据时兜底），建议 Java 侧在后台线程调用。
 */

#include <jni.h>
#include <android/log.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>

#include "HermesMM/hermesmm_core.h"
#include "HermesMM/rpc/client.h"
#include "galileo/robot/e1/robot_state/robot_state_client.hpp"
#include "galileo/robot/e1/sport/sport_client.hpp"

#define LOG_TAG "GalileoRobotSDK"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

namespace {

// 事件泵周期：与 normal 示例的循环节奏一致
constexpr auto kPumpInterval = std::chrono::milliseconds(50);

struct RobotContext {
    hermesmm::core::HermesMMCore core;
    std::shared_ptr<hermesmm::CServiceClient> service_client;
    std::shared_ptr<galileo::robot::e1::RobotStateClient> robot_state;
    std::shared_ptr<galileo::robot::e1::SportClient> sport;
    std::thread pump_thread;
    std::atomic<bool> running{false};

    ~RobotContext() { StopPump(); }

    void StopPump() {
        bool expected = true;
        if (running.compare_exchange_strong(expected, false)) {
            if (pump_thread.joinable()) {
                pump_thread.join();
            }
        }
    }
};

inline RobotContext* AsCtx(jlong handle) { return reinterpret_cast<RobotContext*>(handle); }

inline std::string FromJString(JNIEnv* env, jstring jstr) {
    if (jstr == nullptr) return {};
    const char* chars = env->GetStringUTFChars(jstr, nullptr);
    std::string result(chars ? chars : "");
    if (chars != nullptr) env->ReleaseStringUTFChars(jstr, chars);
    return result;
}

inline jstring ToJString(JNIEnv* env, const std::string& str) {
    return env->NewStringUTF(str.c_str());
}

/** 异常保护：C++ 异常统一转为默认返回值并记日志，避免 crash Java 层 */
#define JNI_GUARD(ret, expr)                                  \
    do {                                                      \
        try {                                                 \
            return (expr);                                    \
        } catch (const std::exception& e) {                   \
            LOGE("%s: %s", __func__, e.what());               \
            return ret;                                       \
        } catch (...) {                                       \
            LOGE("%s: unknown exception", __func__);          \
            return ret;                                       \
        }                                                     \
    } while (0)

// ---------------------------------------------------------------------------
// Java 数据对象构造辅助
// ---------------------------------------------------------------------------

jobject MakeBatteryStatus(JNIEnv* env, const lcm_types::BatteryStatusData& s) {
    jclass clazz = env->FindClass("com/galileo/robot/sdk/model/BatteryStatus");
    if (clazz == nullptr) return nullptr;
    jmethodID ctor = env->GetMethodID(clazz, "<init>", "()V");
    jobject obj = env->NewObject(clazz, ctor);
    env->SetIntField(obj, env->GetFieldID(clazz, "busVoltage", "I"), s.bus_voltage);
    env->SetIntField(obj, env->GetFieldID(clazz, "chargePercentage", "I"), s.charge_percentage);
    env->SetIntField(obj, env->GetFieldID(clazz, "dischargeCurrent", "I"), s.discharge_current);
    env->SetIntField(obj, env->GetFieldID(clazz, "errorCode", "I"), s.error_code);
    env->SetIntField(obj, env->GetFieldID(clazz, "totalPackVoltage", "I"), s.total_pack_voltage);
    env->SetIntField(obj, env->GetFieldID(clazz, "cellBalanceStatus", "I"), s.cell_balance_status);
    env->SetObjectField(obj, env->GetFieldID(clazz, "batteryModel", "Ljava/lang/String;"),
                        env->NewStringUTF(s.battery_model.c_str()));

    // 温度路数/电芯节数随电池型号变化: 按实际数量下发, 并以 *_count 为上限防止越界。
    const int temperature_count =
        std::max(0, std::min(s.temperature_count, static_cast<int>(s.temperature.size())));
    jintArray temperature = env->NewIntArray(temperature_count);
    if (temperature_count > 0) {
        env->SetIntArrayRegion(temperature, 0, temperature_count, s.temperature.data());
    }
    env->SetObjectField(obj, env->GetFieldID(clazz, "temperature", "[I"), temperature);

    const int battery_cell_count =
        std::max(0, std::min(s.battery_cell_count, static_cast<int>(s.battery_cell.size())));
    jintArray cells = env->NewIntArray(battery_cell_count);
    if (battery_cell_count > 0) {
        env->SetIntArrayRegion(cells, 0, battery_cell_count, s.battery_cell.data());
    }
    env->SetObjectField(obj, env->GetFieldID(clazz, "batteryCell", "[I"), cells);
    return obj;
}

jobject MakeGnssData(JNIEnv* env, const galileo::robot::e1::RobotGnssData& d) {
    jclass clazz = env->FindClass("com/galileo/robot/sdk/model/RobotGnssData");
    if (clazz == nullptr) return nullptr;
    jmethodID ctor = env->GetMethodID(clazz, "<init>", "()V");
    jobject obj = env->NewObject(clazz, ctor);
    env->SetBooleanField(obj, env->GetFieldID(clazz, "devicePresent", "Z"), d.device_present != 0);
    env->SetIntField(obj, env->GetFieldID(clazz, "presenceState", "I"), d.device_state);
    env->SetBooleanField(obj, env->GetFieldID(clazz, "fixValid", "Z"), d.fix_valid != 0);
    env->SetIntField(obj, env->GetFieldID(clazz, "fixQuality", "I"), d.fix_quality);
    env->SetObjectField(obj, env->GetFieldID(clazz, "source", "Ljava/lang/String;"), env->NewStringUTF(d.sensor_id.c_str()));
    env->SetObjectField(obj, env->GetFieldID(clazz, "vendor", "Ljava/lang/String;"), env->NewStringUTF(d.vendor.c_str()));
    env->SetObjectField(obj, env->GetFieldID(clazz, "model", "Ljava/lang/String;"), env->NewStringUTF(d.model.c_str()));
    env->SetDoubleField(obj, env->GetFieldID(clazz, "latitude", "D"), d.latitude);
    env->SetDoubleField(obj, env->GetFieldID(clazz, "longitude", "D"), d.longitude);
    env->SetDoubleField(obj, env->GetFieldID(clazz, "altitude", "D"), d.altitude);
    env->SetIntField(obj, env->GetFieldID(clazz, "numSatellites", "I"), d.num_satellites);
    env->SetDoubleField(obj, env->GetFieldID(clazz, "speedKnots", "D"), d.speed_knots);
    env->SetDoubleField(obj, env->GetFieldID(clazz, "headingDeg", "D"), d.heading);
    return obj;
}

jobject MakeJointTemperature(JNIEnv* env, const lcm_types::JointTemperature& t) {
    jclass clazz = env->FindClass("com/galileo/robot/sdk/model/JointTemperature");
    if (clazz == nullptr) return nullptr;
    jmethodID ctor = env->GetMethodID(clazz, "<init>", "()V");
    jobject obj = env->NewObject(clazz, ctor);
    env->SetLongField(obj, env->GetFieldID(clazz, "utime", "J"), t.utime);
    env->SetIntField(obj, env->GetFieldID(clazz, "jointNum", "I"), t.joint_num);

    auto set_float_array = [&](const char* field, const std::vector<float>& src) {
        jfloatArray arr = env->NewFloatArray(static_cast<jsize>(src.size()));
        if (!src.empty()) {
            env->SetFloatArrayRegion(arr, 0, static_cast<jsize>(src.size()), src.data());
        }
        env->SetObjectField(obj, env->GetFieldID(clazz, field, "[F"), arr);
    };
    set_float_array("jointDriverTemp", t.joint_driver_temp);
    set_float_array("jointMotorTemp", t.joint_motor_temp);
    return obj;
}

jobject MakeJoystickValue(JNIEnv* env, const lcm_types::UserCommandData& j) {
    jclass clazz = env->FindClass("com/galileo/robot/sdk/model/JoystickValue");
    if (clazz == nullptr) return nullptr;
    jmethodID ctor = env->GetMethodID(clazz, "<init>", "()V");
    jobject obj = env->NewObject(clazz, ctor);
    env->SetDoubleField(obj, env->GetFieldID(clazz, "velocityX", "D"), j.velocity_x);
    env->SetDoubleField(obj, env->GetFieldID(clazz, "velocityY", "D"), j.velocity_y);
    env->SetDoubleField(obj, env->GetFieldID(clazz, "velocityYaw", "D"), j.velocity_yaw);
    return obj;
}

jobject MakeUserCommandScale(JNIEnv* env, const lcm_types::UserCommandScaleData& s) {
    jclass clazz = env->FindClass("com/galileo/robot/sdk/model/UserCommandScale");
    if (clazz == nullptr) return nullptr;
    jmethodID ctor = env->GetMethodID(clazz, "<init>", "()V");
    jobject obj = env->NewObject(clazz, ctor);
    env->SetDoubleField(obj, env->GetFieldID(clazz, "velocityXForwardScale", "D"), s.velocity_x_forward_scale);
    env->SetDoubleField(obj, env->GetFieldID(clazz, "velocityXBackwardScale", "D"), s.velocity_x_backward_scale);
    env->SetDoubleField(obj, env->GetFieldID(clazz, "velocityYScale", "D"), s.velocity_y_scale);
    env->SetDoubleField(obj, env->GetFieldID(clazz, "velocityYawScale", "D"), s.velocity_yaw_scale);
    return obj;
}

jobject MakeJointState(JNIEnv* env, const lcm_types::JointStateData& j) {
    jclass clazz = env->FindClass("com/galileo/robot/sdk/model/JointState");
    if (clazz == nullptr) return nullptr;
    jmethodID ctor = env->GetMethodID(clazz, "<init>", "()V");
    jobject obj = env->NewObject(clazz, ctor);
    env->SetLongField(obj, env->GetFieldID(clazz, "utime", "J"), j.utime);
    env->SetIntField(obj, env->GetFieldID(clazz, "jointNum", "I"), j.joint_num);

    auto set_string_array = [&](const char* field, const std::vector<std::string>& src) {
        jclass string_clazz = env->FindClass("java/lang/String");
        jobjectArray arr = env->NewObjectArray(static_cast<jsize>(src.size()), string_clazz, nullptr);
        for (jsize i = 0; i < static_cast<jsize>(src.size()); ++i) {
            env->SetObjectArrayElement(arr, i, env->NewStringUTF(src[i].c_str()));
        }
        env->SetObjectField(obj, env->GetFieldID(clazz, field, "[Ljava/lang/String;"), arr);
    };
    auto set_double_array = [&](const char* field, const std::vector<double>& src) {
        jdoubleArray arr = env->NewDoubleArray(static_cast<jsize>(src.size()));
        if (!src.empty()) {
            env->SetDoubleArrayRegion(arr, 0, static_cast<jsize>(src.size()), src.data());
        }
        env->SetObjectField(obj, env->GetFieldID(clazz, field, "[D"), arr);
    };
    set_string_array("jointName", j.joint_name);
    set_double_array("position", j.position);
    set_double_array("velocity", j.velocity);
    set_double_array("effort", j.effort);
    return obj;
}

jobject MakeImuData(JNIEnv* env, const lcm_types::ImuData& d) {
    jclass clazz = env->FindClass("com/galileo/robot/sdk/model/ImuData");
    if (clazz == nullptr) return nullptr;
    jmethodID ctor = env->GetMethodID(clazz, "<init>", "()V");
    jobject obj = env->NewObject(clazz, ctor);
    env->SetLongField(obj, env->GetFieldID(clazz, "utime", "J"), d.utime);

    auto set_double_array3 = [&](const char* field, const double (&src)[3]) {
        jdoubleArray arr = env->NewDoubleArray(3);
        env->SetDoubleArrayRegion(arr, 0, 3, src);
        env->SetObjectField(obj, env->GetFieldID(clazz, field, "[D"), arr);
    };
    set_double_array3("acceleration", d.acceleration);
    set_double_array3("angularVelocity", d.angular_velocity);

    jclass qclazz = env->FindClass("com/galileo/robot/sdk/model/Quaternion");
    if (qclazz == nullptr) return nullptr;
    jmethodID qctor = env->GetMethodID(qclazz, "<init>", "()V");
    jobject quat = env->NewObject(qclazz, qctor);
    env->SetDoubleField(quat, env->GetFieldID(qclazz, "x", "D"), d.quaternion.x);
    env->SetDoubleField(quat, env->GetFieldID(qclazz, "y", "D"), d.quaternion.y);
    env->SetDoubleField(quat, env->GetFieldID(qclazz, "z", "D"), d.quaternion.z);
    env->SetDoubleField(quat, env->GetFieldID(qclazz, "w", "D"), d.quaternion.w);
    env->SetObjectField(obj, env->GetFieldID(clazz, "quaternion", "Lcom/galileo/robot/sdk/model/Quaternion;"), quat);
    return obj;
}

}  // namespace

extern "C" {

// ---------------------------------------------------------------------------
// 生命周期
// ---------------------------------------------------------------------------

JNIEXPORT jlong JNICALL
Java_com_galileo_robot_sdk_GalileoRobot_nativeCreate(JNIEnv* env, jobject, jstring cfg_path, jboolean high_rate_data, jstring client_role) {
    const std::string path = FromJString(env, cfg_path);
    auto* ctx = new (std::nothrow) RobotContext();
    if (ctx == nullptr) return 0;
    try {
        hermesmm::core::HermesMMCore::Options options;
        options.cfg_file_path = path;
        ctx->core.Initialize(options);
        ctx->service_client = std::make_shared<hermesmm::CServiceClient>("service_client", ctx->core);
        // 与 normal 示例一致：共享同一个 core；仅 robot_state 需要显式 Init()
        ctx->robot_state = std::make_shared<galileo::robot::e1::RobotStateClient>(
            ctx->service_client, ctx->core);
        ctx->sport = std::make_shared<galileo::robot::e1::SportClient>(ctx->service_client, ctx->core);
        // 角色必须先于 Init()/首次控制调用设置 (进程级, RegisterClient 时上报)
        galileo::robot::e1::RobotStateClient::SetClientRole(FromJString(env, client_role));
        ctx->robot_state->Init(high_rate_data != JNI_TRUE ? false : true);
    } catch (const std::exception& e) {
        LOGE("nativeCreate: %s", e.what());
        delete ctx;
        return 0;
    } catch (...) {
        LOGE("nativeCreate: unknown exception");
        delete ctx;
        return 0;
    }

    ctx->running = true;
    ctx->pump_thread = std::thread([ctx]() {
        LOGI("channel event pump started");
        while (ctx->running.load()) {
            try {
                ctx->core.ChannelEventLoop();
            } catch (const std::exception& e) {
                LOGW("ChannelEventLoop: %s", e.what());
            } catch (...) {
                LOGW("ChannelEventLoop: unknown exception");
            }
            std::this_thread::sleep_for(kPumpInterval);
        }
        LOGI("channel event pump stopped");
    });
    LOGI("GalileoRobot created (cfg=%s)", path.c_str());
    return reinterpret_cast<jlong>(ctx);
}

JNIEXPORT void JNICALL
Java_com_galileo_robot_sdk_GalileoRobot_nativeDestroy(JNIEnv*, jobject, jlong handle) {
    RobotContext* ctx = AsCtx(handle);
    if (ctx == nullptr) return;
    if (ctx->sport) {
        ctx->sport->StopAutoHeartbeat();
    }
    ctx->StopPump();
    // 析构顺序：先客户端（持有 core 引用），再 core（成员最后析构）
    ctx->sport.reset();
    ctx->robot_state.reset();
    ctx->service_client.reset();
    delete ctx;
    LOGI("GalileoRobot destroyed");
}

// ---------------------------------------------------------------------------
// RobotStateClient
// ---------------------------------------------------------------------------

JNIEXPORT jstring JNICALL
Java_com_galileo_robot_sdk_RobotStateClient_nativeGetSdkVersion(JNIEnv* env, jobject, jlong h) {
    JNI_GUARD(nullptr, ToJString(env, AsCtx(h)->robot_state->GetSdkVersion()));
}

JNIEXPORT jstring JNICALL
Java_com_galileo_robot_sdk_RobotStateClient_nativeGetServerVersion(JNIEnv* env, jobject, jlong h) {
    JNI_GUARD(nullptr, ToJString(env, AsCtx(h)->robot_state->GetServerVersion()));
}

JNIEXPORT jstring JNICALL
Java_com_galileo_robot_sdk_RobotStateClient_nativeGetControlIdentity(JNIEnv* env, jobject, jlong h) {
    JNI_GUARD(nullptr, ToJString(env, AsCtx(h)->robot_state->GetControlIdentity()));
}

JNIEXPORT jboolean JNICALL
Java_com_galileo_robot_sdk_RobotStateClient_nativeSetRobotControlMode(JNIEnv* env, jobject, jlong h, jstring mode) {
    JNI_GUARD(false, AsCtx(h)->robot_state->SetRobotControlMode(FromJString(env, mode)));
}

JNIEXPORT jboolean JNICALL
Java_com_galileo_robot_sdk_RobotStateClient_nativeIsControlMine(JNIEnv*, jobject, jlong h) {
    JNI_GUARD(false, AsCtx(h)->robot_state->IsControlMine());
}

JNIEXPORT jboolean JNICALL
Java_com_galileo_robot_sdk_RobotStateClient_nativeGetChargeState(JNIEnv*, jobject, jlong h) {
    JNI_GUARD(false, AsCtx(h)->robot_state->GetChargeState());
}

JNIEXPORT jfloat JNICALL
Java_com_galileo_robot_sdk_RobotStateClient_nativeGetChargePercentage(JNIEnv*, jobject, jlong h) {
    JNI_GUARD(0.f, AsCtx(h)->robot_state->GetChargePercentage());
}

JNIEXPORT jobject JNICALL
Java_com_galileo_robot_sdk_RobotStateClient_nativeGetBatteryStatus(JNIEnv* env, jobject, jlong h) {
    JNI_GUARD(nullptr, MakeBatteryStatus(env, AsCtx(h)->robot_state->GetBatteryStatus()));
}

JNIEXPORT jint JNICALL
Java_com_galileo_robot_sdk_RobotStateClient_nativeGetRobotSystemErrorCode(JNIEnv*, jobject, jlong h) {
    JNI_GUARD(0, AsCtx(h)->robot_state->GetRobotSystemErrorCode());
}

JNIEXPORT jint JNICALL
Java_com_galileo_robot_sdk_RobotStateClient_nativeGetRobotBatteryErrorCode(JNIEnv*, jobject, jlong h) {
    JNI_GUARD(0, AsCtx(h)->robot_state->GetRobotBatteryErrorCode());
}

JNIEXPORT jstring JNICALL
Java_com_galileo_robot_sdk_RobotStateClient_nativeGetRobotControlMode(JNIEnv* env, jobject, jlong h) {
    JNI_GUARD(nullptr, ToJString(env, AsCtx(h)->robot_state->GetRobotControlMode()));
}

JNIEXPORT jstring JNICALL
Java_com_galileo_robot_sdk_RobotStateClient_nativeGetRobotMotionStatus(JNIEnv* env, jobject, jlong h) {
    JNI_GUARD(nullptr, ToJString(env, AsCtx(h)->robot_state->GetRobotMotionStatus()));
}

JNIEXPORT jint JNICALL
Java_com_galileo_robot_sdk_RobotStateClient_nativeGetRobotPolicyStatus(JNIEnv*, jobject, jlong h) {
    JNI_GUARD(0, AsCtx(h)->robot_state->GetRobotPolicyStatus());
}

JNIEXPORT jobject JNICALL
Java_com_galileo_robot_sdk_RobotStateClient_nativeGetRobotGnssData(JNIEnv* env, jobject, jlong h) {
    JNI_GUARD(nullptr, MakeGnssData(env, AsCtx(h)->robot_state->GetRobotGnssData()));
}

JNIEXPORT jobject JNICALL
Java_com_galileo_robot_sdk_RobotStateClient_nativeGetJointTemperature(JNIEnv* env, jobject, jlong h) {
    JNI_GUARD(nullptr, MakeJointTemperature(env, AsCtx(h)->robot_state->GetJointTemperature()));
}

JNIEXPORT jobject JNICALL
Java_com_galileo_robot_sdk_RobotStateClient_nativeGetUserCommandScale(JNIEnv* env, jobject, jlong h) {
    JNI_GUARD(nullptr, MakeUserCommandScale(env, AsCtx(h)->robot_state->GetUserCommandScale()));
}

JNIEXPORT jobject JNICALL
Java_com_galileo_robot_sdk_RobotStateClient_nativeGetJointState(JNIEnv* env, jobject, jlong h) {
    JNI_GUARD(nullptr, MakeJointState(env, AsCtx(h)->robot_state->GetJointState()));
}

JNIEXPORT jobject JNICALL
Java_com_galileo_robot_sdk_RobotStateClient_nativeGetImuData(JNIEnv* env, jobject, jlong h) {
    JNI_GUARD(nullptr, MakeImuData(env, AsCtx(h)->robot_state->GetImuData()));
}

JNIEXPORT jobject JNICALL
Java_com_galileo_robot_sdk_RobotStateClient_nativeGetJoystickValue(JNIEnv* env, jobject, jlong h) {
    JNI_GUARD(nullptr, MakeJoystickValue(env, AsCtx(h)->robot_state->GetJoystickValue()));
}

// ---------------------------------------------------------------------------
// SportClient（int32 错误码：0 成功，非 0 失败）
// ---------------------------------------------------------------------------

JNIEXPORT jint JNICALL
Java_com_galileo_robot_sdk_SportClient_nativeStandUp(JNIEnv*, jobject, jlong h) {
    JNI_GUARD(-1, AsCtx(h)->sport->StandUp());
}

JNIEXPORT jint JNICALL
Java_com_galileo_robot_sdk_SportClient_nativeStandDown(JNIEnv*, jobject, jlong h) {
    JNI_GUARD(-1, AsCtx(h)->sport->StandDown());
}

JNIEXPORT jint JNICALL
Java_com_galileo_robot_sdk_SportClient_nativeStopMove(JNIEnv*, jobject, jlong h) {
    JNI_GUARD(-1, AsCtx(h)->sport->StopMove());
}

JNIEXPORT jint JNICALL
Java_com_galileo_robot_sdk_SportClient_nativeMove(JNIEnv*, jobject, jlong h, jfloat x, jfloat y, jfloat yaw) {
    JNI_GUARD(-1, AsCtx(h)->sport->Move(galileo::robot::e1::PathPoint{x, y, yaw}));
}

JNIEXPORT jint JNICALL
Java_com_galileo_robot_sdk_SportClient_nativePassive(JNIEnv*, jobject, jlong h) {
    JNI_GUARD(-1, AsCtx(h)->sport->Passive());
}

JNIEXPORT jint JNICALL
Java_com_galileo_robot_sdk_SportClient_nativeRealtimeMotionControl(JNIEnv*, jobject, jlong h) {
    JNI_GUARD(-1, AsCtx(h)->sport->RealtimeMotionControl());
}

JNIEXPORT jint JNICALL
Java_com_galileo_robot_sdk_SportClient_nativeSetRobotPolicy(JNIEnv* env, jobject, jlong h, jstring policy) {
    JNI_GUARD(-1, AsCtx(h)->sport->SetRobotPolicy(FromJString(env, policy)));
}

JNIEXPORT jint JNICALL
Java_com_galileo_robot_sdk_SportClient_nativeSetRobotAction(JNIEnv* env, jobject, jlong h, jstring action) {
    JNI_GUARD(-1, AsCtx(h)->sport->SetRobotAction(FromJString(env, action)));
}

JNIEXPORT jint JNICALL
Java_com_galileo_robot_sdk_SportClient_nativeRecovery(JNIEnv*, jobject, jlong h) {
    JNI_GUARD(-1, AsCtx(h)->sport->Recovery());
}

JNIEXPORT jint JNICALL
Java_com_galileo_robot_sdk_SportClient_nativeForceSetControlMode(JNIEnv*, jobject, jlong h) {
    JNI_GUARD(-1, AsCtx(h)->sport->ForceSetControlMode());
}

JNIEXPORT jint JNICALL
Java_com_galileo_robot_sdk_SportClient_nativeHeartbeat(JNIEnv*, jobject, jlong h) {
    JNI_GUARD(-1, AsCtx(h)->sport->Heartbeat());
}

JNIEXPORT void JNICALL
Java_com_galileo_robot_sdk_SportClient_nativeStartAutoHeartbeat(JNIEnv*, jobject, jlong h, jint interval_ms) {
    if (h == 0) return;
    try {
        AsCtx(h)->sport->StartAutoHeartbeat(static_cast<uint32_t>(interval_ms > 0 ? interval_ms : 3000));
    } catch (...) {
    }
}

JNIEXPORT void JNICALL
Java_com_galileo_robot_sdk_SportClient_nativeStopAutoHeartbeat(JNIEnv*, jobject, jlong h) {
    if (h == 0) return;
    try {
        AsCtx(h)->sport->StopAutoHeartbeat();
    } catch (...) {
    }
}

JNIEXPORT jboolean JNICALL
Java_com_galileo_robot_sdk_SportClient_nativeIsAutoHeartbeatRunning(JNIEnv*, jobject, jlong h) {
    JNI_GUARD(false, AsCtx(h)->sport->IsAutoHeartbeatRunning());
}

JNIEXPORT jint JNICALL
Java_com_galileo_robot_sdk_SportClient_nativeReleaseControl(JNIEnv*, jobject, jlong h) {
    JNI_GUARD(-1, AsCtx(h)->sport->ReleaseControl());
}

JNIEXPORT jint JNICALL
Java_com_galileo_robot_sdk_SportClient_nativeReleaseGamepadOverride(JNIEnv* env, jobject, jlong h, jstring reason) {
    std::string reason_str;
    if (reason != nullptr) {
        const char* chars = env->GetStringUTFChars(reason, nullptr);
        if (chars != nullptr) {
            reason_str = chars;
            env->ReleaseStringUTFChars(reason, chars);
        }
    }
    JNI_GUARD(-1, AsCtx(h)->sport->ReleaseGamepadOverride(reason_str));
}

JNIEXPORT jboolean JNICALL
Java_com_galileo_robot_sdk_SportClient_nativeIsControlMine(JNIEnv*, jobject, jlong h) {
    JNI_GUARD(false, AsCtx(h)->sport->IsControlMine());
}

JNIEXPORT jlong JNICALL
Java_com_galileo_robot_sdk_SportClient_nativeGetClientToken(JNIEnv*, jobject, jlong h) {
    JNI_GUARD(0, static_cast<jlong>(AsCtx(h)->sport->GetClientToken()));
}

}  // extern "C"

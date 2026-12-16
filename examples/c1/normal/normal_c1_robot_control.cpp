#include <chrono>
#include <csignal>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>
#include <thread>

#include "HermesMM/hermesmm_core.h"
#include "galileo/robot/c1/robot_state/robot_state_client.hpp"
#include "galileo/robot/c1/sport/sport_client.hpp"

using namespace hermesmm::core;

namespace {

std::atomic<bool> g_terminate(false);

void signal_handler(int signal) {
    if (signal == SIGINT) {
        g_terminate.store(true);
    }
}

bool parse_enable_control(const char* arg) {
    return std::string(arg) == "true";
}

bool parse_motion_loop_count(const char* arg, int& motion_loop_count) {
    char* end = nullptr;
    const long parsed_value = std::strtol(arg, &end, 10);
    if (end == arg || *end != '\0' || parsed_value <= 0) {
        return false;
    }

    motion_loop_count = static_cast<int>(parsed_value);
    return true;
}

bool sleep_interruptible(std::chrono::milliseconds duration,
                         hermesmm::core::HermesMMCore* core = nullptr) {
    constexpr auto kStep = std::chrono::milliseconds(100);
    auto elapsed = std::chrono::milliseconds(0);
    while (elapsed < duration && !g_terminate.load()) {
        const auto remaining = duration - elapsed;
        std::this_thread::sleep_for(remaining < kStep ? remaining : kStep);
        if (core) { core->ChannelEventLoop(); }
        elapsed += remaining < kStep ? remaining : kStep;
    }
    return !g_terminate.load();
}

bool wait_for_motion_status(galileo::robot::c1::RobotStateClient& robot_state,
                            hermesmm::core::HermesMMCore& core,
                            const std::string& expected_status,
                            std::chrono::milliseconds timeout) {
    constexpr auto kPollInterval = std::chrono::milliseconds(200);
    auto elapsed = std::chrono::milliseconds(0);
    while (elapsed < timeout && !g_terminate.load()) {
        core.ChannelEventLoop();
        const auto current_status = robot_state.GetRobotMotionStatus();
        if (current_status == expected_status) {
            std::cout << "motion status reached: " << expected_status << std::endl;
            return true;
        }
        const auto step = std::min(kPollInterval, timeout - elapsed);
        if (!sleep_interruptible(step, &core)) {
            return false;
        }
        elapsed += step;
    }
    std::cerr << "timeout waiting for motion status: " << expected_status
              << ", current: " << robot_state.GetRobotMotionStatus() << std::endl;
    return false;
}

template <typename CommandFunc>
bool send_command_with_retry(galileo::robot::c1::RobotStateClient& robot_state,
                             hermesmm::core::HermesMMCore& core,
                             const std::string& command_name,
                             CommandFunc command_func,
                             const std::string& expected_status,
                             std::chrono::milliseconds wait_timeout,
                             int max_retries = 3) {
    for (int attempt = 1; attempt <= max_retries && !g_terminate.load(); ++attempt) {
        if (attempt > 1) {
            std::cout << "retrying " << command_name << " (attempt " << attempt
                      << "/" << max_retries << ")" << std::endl;
        }

        const auto result = command_func();
        if (result != 0) {
            std::cerr << command_name << " command failed, result: " << result << std::endl;
            if (attempt < max_retries) {
                sleep_interruptible(std::chrono::milliseconds(1000), &core);
            }
            continue;
        }

        if (wait_for_motion_status(robot_state, core, expected_status, wait_timeout)) {
            std::cout << command_name << " succeeded" << std::endl;
            return true;
        }

        std::cerr << command_name << ": motion status not reached after attempt " << attempt << std::endl;
    }
    std::cerr << command_name << " failed after " << max_retries << " attempts" << std::endl;
    return false;
}

void print_robot_snapshot(galileo::robot::c1::RobotStateClient& robot_state) {
    std::cout << "robot charge state: " << robot_state.GetChargeState() << std::endl;
    std::cout << "robot charge percentage: " << robot_state.GetChargePercentage() << "%" << std::endl;
    std::cout << "robot system error code: " << robot_state.GetRobotSystemErrorCode() << std::endl;
    std::cout << "robot battery error code: " << robot_state.GetRobotBatteryErrorCode() << std::endl;
    std::cout << "robot control mode: " << robot_state.GetRobotControlMode() << std::endl;
    std::cout << "robot motion status: " << robot_state.GetRobotMotionStatus() << std::endl;
    std::cout << "robot policy status: " << robot_state.GetRobotPolicyStatus() << std::endl;

    const auto battery_status = robot_state.GetBatteryStatus();
    std::cout << "[BatteryStatus] model=" << battery_status.battery_model
              << ", cell_balance_status=" << battery_status.cell_balance_status
              << ", cells=" << battery_status.battery_cell.size() << std::endl;
    std::cout << "[BatteryTemperature] Temps: [";
    for (size_t i = 0; i < battery_status.temperature.size(); ++i) {
        if (i > 0) std::cout << ", ";
        std::cout << battery_status.temperature[i] / 10.0f << "°C";
    }
    std::cout << "]" << std::endl;

    // Joint temperature
    const auto joint_temp = robot_state.GetJointTemperature();
    const int joint_count = static_cast<int>(joint_temp.joint_num);
    std::cout << "[JointTemperature] Joint count: " << joint_count << std::endl;
    std::cout << "[JointTemperature] Driver temps: [";
    for (int i = 0; i < joint_count; ++i) {
        if (i > 0) std::cout << ", ";
        std::cout << joint_temp.joint_driver_temp[i] << "°C";
    }
    std::cout << "]" << std::endl;
    std::cout << "[JointTemperature] Motor temps: [";
    for (int i = 0; i < joint_count; ++i) {
        if (i > 0) std::cout << ", ";
        std::cout << joint_temp.joint_motor_temp[i] << "°C";
    }
    std::cout << "]" << std::endl;

    {
        const auto saved_flags = std::cout.flags();
        const auto saved_prec = std::cout.precision();

        const auto gnss_data = robot_state.GetRobotGnssData();
        std::cout << "[GNSS] Present: " << (gnss_data.device_present ? "YES" : "NO")
                  << ", Fix: " << (gnss_data.fix_valid ? "YES" : "NO")
                  << " (qual=" << gnss_data.fix_quality << ", src=" << gnss_data.sensor_id << ")"
                  << ", Lat: " << std::fixed << std::setprecision(6) << gnss_data.latitude
                  << ", Lon: " << gnss_data.longitude
                  << ", Alt: " << std::setprecision(2) << gnss_data.altitude
                  << "m, Sats: " << gnss_data.num_satellites
                  << ", Speed: " << gnss_data.speed_knots << " knots";
        if (gnss_data.attitude_valid) {
            std::cout << ", Heading: " << std::setprecision(1) << gnss_data.heading << "deg";
        }
        std::cout << std::endl;

        const auto uwb_data = robot_state.GetRobotUwbData();
        std::cout << "[UWB] Present: " << (uwb_data.device_present ? "YES" : "NO")
                  << ", Valid: " << (uwb_data.position_valid ? "YES" : "NO")
                  << ", Dist: " << std::fixed << std::setprecision(2) << uwb_data.distance << "m"
                  << ", Angle: " << std::setprecision(1) << uwb_data.angle << "deg"
                  << ", Pos: (" << std::setprecision(2) << uwb_data.x << ", " << uwb_data.y << ")"
                  << " [hb=" << uwb_data.heart_cnt
                  << ", rng=0x" << std::hex << uwb_data.range_status
                  << ", rdr=0x" << uwb_data.radar_status << std::dec
                  << ", conf=" << uwb_data.pos_confidence << "]";
        if (uwb_data.sentry_valid) {
            std::cout << " [Sentry living=" << static_cast<int>(uwb_data.living_body_detected)
                      << ", touch=" << static_cast<int>(uwb_data.head_touched)
                      << ", dist=" << std::setprecision(2) << uwb_data.sentry_distance_m << "m]";
        }
        std::cout << std::endl;

        std::cout.flags(saved_flags);
        std::cout.precision(saved_prec);
    }

    // 1kHz 高频透传: 关节状态 (mc 侧 utime 当前恒为 0, 以 joint_num 判断是否有数据)
    const auto joint_state = robot_state.GetJointState();
    if (joint_state.joint_num > 0) {
        std::cout << "[JointState] Joint count: " << static_cast<int>(joint_state.joint_num) << std::endl;
        std::cout << "[JointState] Names: [";
        for (int i = 0; i < joint_state.joint_num; ++i) {
            if (i > 0) std::cout << ", ";
            std::cout << joint_state.joint_name[i];
        }
        std::cout << "]" << std::endl;
        std::cout << "[JointState] Position: [";
        for (int i = 0; i < joint_state.joint_num; ++i) {
            if (i > 0) std::cout << ", ";
            std::cout << std::fixed << std::setprecision(3) << joint_state.position[i];
        }
        std::cout << "]" << std::endl;
        std::cout << "[JointState] Velocity: [";
        for (int i = 0; i < joint_state.joint_num; ++i) {
            if (i > 0) std::cout << ", ";
            std::cout << std::fixed << std::setprecision(3) << joint_state.velocity[i];
        }
        std::cout << "]" << std::endl;
        std::cout << "[JointState] Effort: [";
        for (int i = 0; i < joint_state.joint_num; ++i) {
            if (i > 0) std::cout << ", ";
            std::cout << std::fixed << std::setprecision(3) << joint_state.effort[i];
        }
        std::cout << "]" << std::endl;
    } else {
        std::cout << "[JointState] no data yet" << std::endl;
    }

    // 1kHz 高频透传: IMU
    // 注: mc 侧当前广播的 utime 恒为 0, 不能以 utime 判断是否收到数据, 直接打印数值。
    const auto imu = robot_state.GetImuData();
    std::cout << "[Imu] acc: [" << imu.acceleration[0] << ", " << imu.acceleration[1]
              << ", " << imu.acceleration[2] << "]"
              << ", gyro: [" << imu.angular_velocity[0] << ", " << imu.angular_velocity[1]
              << ", " << imu.angular_velocity[2] << "]" << std::endl;
    std::cout << "[Imu] quat: (w=" << imu.quaternion.w << " x=" << imu.quaternion.x
              << " y=" << imu.quaternion.y << " z=" << imu.quaternion.z << ")" << std::endl;

    // 摇杆值 (100Hz, 处理后速度)
    const auto joystick = robot_state.GetJoystickValue();
    std::cout << "[Joystick] x=" << joystick.velocity_x << " y=" << joystick.velocity_y
              << " yaw=" << joystick.velocity_yaw << std::endl;

    // 1kHz 高频透传: 速度缩放
    const auto scale = robot_state.GetUserCommandScale();
    std::cout << "[UserCommandScale] x_forward=" << scale.velocity_x_forward_scale
              << " x_backward=" << scale.velocity_x_backward_scale
              << " y=" << scale.velocity_y_scale
              << " yaw=" << scale.velocity_yaw_scale << std::endl;
}

void move_for(galileo::robot::c1::SportClient& robot_control,
              galileo::robot::c1::RobotStateClient& robot_state,
              hermesmm::core::HermesMMCore& core,
              float x, float y, float yaw,
              std::chrono::milliseconds duration) {
    constexpr auto kCommandInterval = std::chrono::milliseconds(100);
    galileo::robot::c1::PathPoint point{};
    point.x = x;
    point.y = y;
    point.yaw = yaw;

    std::cout << "sending move command: x=" << x << " y=" << y << " yaw=" << yaw << std::endl;

    auto elapsed = std::chrono::milliseconds(0);
    while (elapsed < duration && !g_terminate.load()) {
        // 多客户端仲裁(v1.4.0): 控制权被其他客户端拿走时立即停止发送
        if (!robot_state.IsControlMine()) {
            std::cout << "control lost (another client owns control), abort move" << std::endl;
            return;
        }
        robot_control.Move(point);
        core.ChannelEventLoop();

        const auto remaining = duration - elapsed;
        const auto step = remaining < kCommandInterval ? remaining : kCommandInterval;
        if (!sleep_interruptible(step, &core)) {
            break;
        }

        elapsed += step;
    }

    robot_control.StopMove();
    core.ChannelEventLoop();

    // wait for robot to leave rl_control state (confirm stop)
    constexpr auto kStopTimeout = std::chrono::milliseconds(5000);
    constexpr auto kPollInterval = std::chrono::milliseconds(200);
    auto stop_elapsed = std::chrono::milliseconds(0);
    while (stop_elapsed < kStopTimeout && !g_terminate.load()) {
        core.ChannelEventLoop();
        // 等待停止期间控制权丢失: 放弃等待 (此后运动状态变化来自新控制方)
        if (!robot_state.IsControlMine()) {
            std::cout << "control lost while waiting for move stop, abort" << std::endl;
            return;
        }
        const auto status = robot_state.GetRobotMotionStatus();
        if (status != "rl_control") {
            std::cout << "move completed, motion status: " << status << std::endl;
            return;
        }
        const auto step = std::min(kPollInterval, kStopTimeout - stop_elapsed);
        if (!sleep_interruptible(step, &core)) {
            return;
        }
        stop_elapsed += step;
    }
    std::cerr << "timeout waiting for move to stop, current motion status: "
              << robot_state.GetRobotMotionStatus() << std::endl;
}

void run_motion_sequence(galileo::robot::c1::SportClient& robot_control,
                         galileo::robot::c1::RobotStateClient& robot_state,
                         hermesmm::core::HermesMMCore& core) {
    move_for(robot_control, robot_state, core, 1.0f, 0.0f, 0.0f, std::chrono::milliseconds(2000));
    move_for(robot_control, robot_state, core, -1.0f, 0.0f, 0.0f, std::chrono::milliseconds(2000));
    move_for(robot_control, robot_state, core, 0.0f, 1.0f, 0.0f, std::chrono::milliseconds(3000));
    move_for(robot_control, robot_state, core, 0.0f, -1.0f, 0.0f, std::chrono::milliseconds(3000));
    move_for(robot_control, robot_state, core, 0.0f, 0.0f, 1.0f, std::chrono::milliseconds(2000));
    move_for(robot_control, robot_state, core, 0.0f, 0.0f, -1.0f, std::chrono::milliseconds(2000));
}

void run_motion_cycles(galileo::robot::c1::SportClient& robot_control,
                       galileo::robot::c1::RobotStateClient& robot_state,
                       hermesmm::core::HermesMMCore& core,
                       int motion_loop_count) {
    for (int current_cycle = 0; current_cycle < motion_loop_count && !g_terminate.load(); ++current_cycle) {
        // 控制权不在本机 (被他机接管/看门狗释放): 立即退出运动循环
        if (!robot_state.IsControlMine()) {
            std::cout << "control lost (another client owns control), exit motion loop" << std::endl;
            break;
        }
        std::cout << "Running motion cycle " << (current_cycle + 1)
                  << "/" << motion_loop_count << std::endl;
        run_motion_sequence(robot_control, robot_state, core);
    }
}

int enter_control_mode(galileo::robot::c1::RobotStateClient& robot_state,
                       galileo::robot::c1::SportClient& robot_control,
                       hermesmm::core::HermesMMCore& core) {
    if (!robot_state.SetRobotControlMode("GalileoClientSdkControl")) {
        std::cerr << "failed to set robot control mode" << std::endl;
        return 1;
    }
    if (!sleep_interruptible(std::chrono::milliseconds(2000), &core)) {
        return 0;
    }

    if (!send_command_with_retry(robot_state, core, "StandDown",
            [&robot_control]() { return robot_control.StandDown(); },
            "passive", std::chrono::milliseconds(5000))) {
        std::cerr << "StandDown failed after retries" << std::endl;
        return 1;
    }

    if (!send_command_with_retry(robot_state, core, "StandUp",
            [&robot_control]() { return robot_control.StandUp(); },
            "joint_default", std::chrono::milliseconds(10000))) {
        std::cerr << "StandUp failed after retries" << std::endl;
        return 1;
    }

    if (robot_control.RealtimeMotionControl() != 0) {
        std::cerr << "RealtimeMotionControl failed" << std::endl;
        return 1;
    }

    sleep_interruptible(std::chrono::milliseconds(2000), &core);
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Usage: " << argv[0]
                  << " <config_file> <enable_control> [motion_loop_count]" << std::endl;
        return 1;
    }

    std::signal(SIGINT, signal_handler);

    HermesMMCore hermes_mm_core{};
    HermesMMCore::Options options;
    options.cfg_file_path = argv[1];
    hermes_mm_core.Initialize(options);

    galileo::robot::c1::ServiceClient service_client =
        std::make_shared<hermesmm::CServiceClient>("service_client", hermes_mm_core);
    // 【第三方接入提示】"galileo-app" 与 "galileo-slam" 为 Galileo 官方 APP/SLAM 专用保留角色，
    // 第三方业务接入请务必调用 SetClientRole("<自定义角色名>") 使用独立角色，避免与官方端互相影响。
    galileo::robot::c1::RobotStateClient::SetClientRole("thirdparty-demo");
    galileo::robot::c1::RobotStateClient robot_state(service_client, hermes_mm_core);
    galileo::robot::c1::SportClient robot_control(service_client, hermes_mm_core);
    robot_state.Init();
    // 注: SportClient 已内置 3s 自动心跳（看门狗保活 + 120s 活跃维持 + 服务端重启自动重注册），无需用户主动调用
    sleep_interruptible(std::chrono::milliseconds(500), &hermes_mm_core);

    std::cout << "Galileo Sdk Version: " << robot_state.GetSdkVersion() << std::endl;

    const bool robot_control_enable = parse_enable_control(argv[2]);
    int motion_loop_count = 1;
    if (argc >= 4 && !parse_motion_loop_count(argv[3], motion_loop_count)) {
        std::cerr << "motion_loop_count must be a positive integer" << std::endl;
        return 1;
    }

    if (robot_control_enable) {
        std::cout << "Robot control enabled." << std::endl;
        std::cout << "Configured motion loop count: " << motion_loop_count << std::endl;
        const int ret = enter_control_mode(robot_state, robot_control, hermes_mm_core);
        if (ret != 0) {
            return ret;
        }
    }

    bool motion_cycles_completed = false;
    auto next_snapshot_time = std::chrono::steady_clock::now();

    while (!g_terminate.load()) {
        hermes_mm_core.ChannelEventLoop();

        const auto now = std::chrono::steady_clock::now();
        if (now >= next_snapshot_time) {
            print_robot_snapshot(robot_state);
            next_snapshot_time = now + std::chrono::milliseconds(2000);
        }

        if (robot_control_enable && !motion_cycles_completed && !g_terminate.load()) {
            run_motion_cycles(robot_control, robot_state, hermes_mm_core, motion_loop_count);
            if (!g_terminate.load()) {
                motion_cycles_completed = true;
                std::cout << "Motion cycles completed. Sending stop commands continuously."
                          << std::endl;
            }
            continue;
        }

        if (robot_control_enable && motion_cycles_completed) {
            // 控制权不在本机: 停止零速心跳并退出主循环
            if (!robot_state.IsControlMine()) {
                std::cout << "control lost (another client owns control), exit program" << std::endl;
                break;
            }
            robot_control.StopMove();
            hermes_mm_core.ChannelEventLoop();
            if (!sleep_interruptible(std::chrono::milliseconds(100), &hermes_mm_core)) {
                break;
            }
            continue;
        }

        if (!sleep_interruptible(std::chrono::milliseconds(2000), &hermes_mm_core)) {
            break;
        }
    }

    // Ctrl+C / 控制权丢失退出: 先泵一次事件并短暂等待在途 RPC/回调返回,
    // 避免 zenoh 运行时线程与对象析构竞争 (Ctrl+C 时循环在跑, 在途调用概率高)
    hermes_mm_core.ChannelEventLoop();
    std::this_thread::sleep_for(std::chrono::milliseconds(300));

    if (robot_control_enable) {
        // 控制权已不在本机(被他机接管)时不再归还模式, 交给当前控制方
        if (robot_state.IsControlMine()) {
            robot_control.StopMove();
            hermes_mm_core.ChannelEventLoop();
            robot_state.SetRobotControlMode("GalileoJoystickControl");
        }
    }

    return 0;
}

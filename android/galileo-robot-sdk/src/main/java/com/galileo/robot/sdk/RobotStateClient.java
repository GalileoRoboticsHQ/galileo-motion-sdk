package com.galileo.robot.sdk;

import com.galileo.robot.sdk.model.BatteryStatus;
import com.galileo.robot.sdk.model.ImuData;
import com.galileo.robot.sdk.model.JoystickValue;
import com.galileo.robot.sdk.model.JointState;
import com.galileo.robot.sdk.model.JointTemperature;
import com.galileo.robot.sdk.model.RobotGgaData;
import com.galileo.robot.sdk.model.RobotRmcData;
import com.galileo.robot.sdk.model.UserCommandScale;

/**
 * 机器人状态客户端（数据来源：状态话题订阅缓存 + 阻塞 RPC 兜底）。
 *
 * <p>getter 可能阻塞（首次未收到订阅数据时走 RPC），建议后台线程调用。
 */
public final class RobotStateClient {

    /** 控制模式：SLAM 控制 */
    public static final String MODE_SLAM_CONTROL = "GalileoSlamControl";
    /** 控制模式：摇杆控制 */
    public static final String MODE_JOYSTICK_CONTROL = "GalileoJoystickControl";
    /** 控制模式：网络 App 控制 */
    public static final String MODE_NETWORK_APP_CONTROL = "GalileoNetworkAppControl";
    /** 控制模式：客户端 SDK 控制 */
    public static final String MODE_CLIENT_SDK_CONTROL = "GalileoClientSdkControl";

    /**
     * Galileo 官方保留角色：SLAM（绑定手柄 RB+A 定向交权，需服务端 ≥ 1.3.0）。
     * 【重要提示】仅限 Galileo 官方 SLAM 使用；第三方接入请务必使用自定义角色名，切勿复用此角色！
     */
    public static final String ROLE_SLAM = "galileo-slam";
    /**
     * Galileo 官方保留角色：APP（绑定手柄 UP+Y 定向交权，需服务端 ≥ 1.3.0）。
     * 【重要提示】仅限 Galileo 官方 APP 使用；第三方接入请务必使用自定义角色名，切勿复用此角色！
     */
    public static final String ROLE_APP = "galileo-app";

    private final long mNativeHandle;

    RobotStateClient(long nativeHandle) {
        mNativeHandle = nativeHandle;
    }

    /** SDK 版本号 */
    public String getSdkVersion() {
        return nativeGetSdkVersion(mNativeHandle);
    }

    /** 机器人服务端版本号，用于版本兼容判断；查询失败或服务端为未提供此接口的旧版本时返回空串 */
    public String getServerVersion() {
        return nativeGetServerVersion(mNativeHandle);
    }

    /**
     * 当前控制身份，格式 "mode|role"，例如 "GalileoClientSdkControl|galileo-slam"、
     * "GalileoJoystickControl|gamepad"；旧版服务端返回空串。
     */
    public String getControlIdentity() {
        return nativeGetControlIdentity(mNativeHandle);
    }

    /** 设置控制模式，见 {@link #MODE_SLAM_CONTROL} 等常量；控制权被其他客户端持有时返回 false（服务端 -5） */
    public boolean setRobotControlMode(String mode) {
        return nativeSetRobotControlMode(mNativeHandle, mode);
    }

    /** 便捷方法：切入 SDK 控制（对应 MODE_CLIENT_SDK_CONTROL） */
    public boolean enterSdkControl() {
        return setRobotControlMode(MODE_CLIENT_SDK_CONTROL);
    }

    /** 便捷方法：恢复摇杆控制（对应 MODE_JOYSTICK_CONTROL） */
    public boolean restoreJoystickControl() {
        return setRobotControlMode(MODE_JOYSTICK_CONTROL);
    }

    /** 当前进程是否持有 SDK 控制权（多客户端仲裁，需服务端 ≥ 1.1.0；旧版服务端退化为判断当前模式） */
    public boolean isControlMine() {
        return nativeIsControlMine(mNativeHandle);
    }

    /**
     * 摇杆处理后速度（缩放/死区/低通/限幅后，服务端按摇杆频率 100Hz 广播）；
     * 未收到数据返回默认构造值（全 0），建议后台线程调用。
     */
    public JoystickValue getJoystickValue() {
        return nativeGetJoystickValue(mNativeHandle);
    }

    /** 是否充电中 */
    public boolean getChargeState() {
        return nativeGetChargeState(mNativeHandle);
    }

    /** 充电百分比 */
    public float getChargePercentage() {
        return nativeGetChargePercentage(mNativeHandle);
    }

    /** 电池状态详情 */
    public BatteryStatus getBatteryStatus() {
        return nativeGetBatteryStatus(mNativeHandle);
    }

    /** 整机错误码 */
    public int getRobotSystemErrorCode() {
        return nativeGetRobotSystemErrorCode(mNativeHandle);
    }

    /** 电池错误码 */
    public int getRobotBatteryErrorCode() {
        return nativeGetRobotBatteryErrorCode(mNativeHandle);
    }

    /** 当前控制模式 */
    public String getRobotControlMode() {
        return nativeGetRobotControlMode(mNativeHandle);
    }

    /** 运动状态：joint_default / joint_down / rl_control / passive */
    public String getRobotMotionStatus() {
        return nativeGetRobotMotionStatus(mNativeHandle);
    }

    /** 运动策略状态（含义见运动控制文档） */
    public int getRobotPolicyStatus() {
        return nativeGetRobotPolicyStatus(mNativeHandle);
    }

    /** GPS GGA 定位数据 */
    public RobotGgaData getRobotGgaData() {
        return nativeGetRobotGgaData(mNativeHandle);
    }

    /** GPS RMC 运动数据 */
    public RobotRmcData getRobotRmcData() {
        return nativeGetRobotRmcData(mNativeHandle);
    }

    /** 关节温度 */
    public JointTemperature getJointTemperature() {
        return nativeGetJointTemperature(mNativeHandle);
    }

    /** 运动控制速度缩放系数（服务端 1kHz 透传；未收到数据返回默认值） */
    public UserCommandScale getUserCommandScale() {
        return nativeGetUserCommandScale(mNativeHandle);
    }

    /** 关节状态（服务端 1kHz 透传；未收到数据返回默认值） */
    public JointState getJointState() {
        return nativeGetJointState(mNativeHandle);
    }

    /** IMU 数据（服务端 1kHz 透传；未收到数据返回默认值） */
    public ImuData getImuData() {
        return nativeGetImuData(mNativeHandle);
    }

    // native 方法（实现见 android/jni/galileo_jni.cpp）

    private native String nativeGetSdkVersion(long h);

    private native String nativeGetServerVersion(long h);

    private native String nativeGetControlIdentity(long h);

    private native boolean nativeSetRobotControlMode(long h, String mode);

    private native boolean nativeIsControlMine(long h);

    private native JoystickValue nativeGetJoystickValue(long h);

    private native boolean nativeGetChargeState(long h);

    private native float nativeGetChargePercentage(long h);

    private native BatteryStatus nativeGetBatteryStatus(long h);

    private native int nativeGetRobotSystemErrorCode(long h);

    private native int nativeGetRobotBatteryErrorCode(long h);

    private native String nativeGetRobotControlMode(long h);

    private native String nativeGetRobotMotionStatus(long h);

    private native int nativeGetRobotPolicyStatus(long h);

    private native RobotGgaData nativeGetRobotGgaData(long h);

    private native RobotRmcData nativeGetRobotRmcData(long h);

    private native JointTemperature nativeGetJointTemperature(long h);

    private native UserCommandScale nativeGetUserCommandScale(long h);

    private native JointState nativeGetJointState(long h);

    private native ImuData nativeGetImuData(long h);
}

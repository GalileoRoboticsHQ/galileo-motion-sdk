package com.galileo.robot.sdk;

/**
 * 运动控制客户端。
 *
 * <p>所有方法返回错误码：0 成功，非 0 失败；{@link #move(float, float, float)}
 * 建议以约 10Hz 持续发送，停止时调用 {@link #stopMove()}。
 */
public final class SportClient {

    /** 运动策略：平地盲走 */
    public static final String POLICY_LOCOMOTION_BLIND = "locomotion_blind";
    /** 运动策略：下楼梯 */
    public static final String POLICY_LOCOMOTION_BLIND_DOWN_STAIR = "locomotion_blind-down-stair";
    /** 运动策略：左坡 */
    public static final String POLICY_LOCOMOTION_BLIND_LEFT_SLOPE = "locomotion_blind-left-slope";
    /** 运动策略：右侧平地 */
    public static final String POLICY_LOCOMOTION_BLIND_RIGHT_FLAT = "locomotion_blind-right-flat";

    /** 默认线速度（示例演示用） */
    public static final float DEFAULT_VELOCITY = 0.2f;

    private final long mNativeHandle;

    SportClient(long nativeHandle) {
        mNativeHandle = nativeHandle;
    }

    /** 站立（需服务端 ≥ 1.2.0，v1.4.2 起内部经动作透传通道下发）。错误码：0 成功 */
    public int standUp() {
        return nativeStandUp(mNativeHandle);
    }

    /** 趴下（需服务端 ≥ 1.2.0，v1.4.2 起内部经动作透传通道下发）。错误码：0 成功 */
    public int standDown() {
        return nativeStandDown(mNativeHandle);
    }

    /** 急停。错误码：0 成功 */
    public int stopMove() {
        return nativeStopMove(mNativeHandle);
    }

    /**
     * 速度控制（坐标系与 C++ SDK PathPoint 一致：x 前进、y 横移、yaw 旋转）。
     *
     * @param velocityX     前进速度（m/s）
     * @param velocityY     横移速度（m/s）
     * @param velocityYaw   角速度（rad/s）
     * @return 错误码：0 成功
     */
    public int move(float velocityX, float velocityY, float velocityYaw) {
        return nativeMove(mNativeHandle, velocityX, velocityY, velocityYaw);
    }

    /** 被动模式。错误码：0 成功 */
    public int passive() {
        return nativePassive(mNativeHandle);
    }

    /** 实时运动控制（需服务端 ≥ 1.2.0，v1.4.2 起内部经动作透传通道下发）。错误码：0 成功 */
    public int realtimeMotionControl() {
        return nativeRealtimeMotionControl(mNativeHandle);
    }

    /** 设置运动策略，策略名称与数字码见 SDK README「策略名称与数字码对照表」。错误码：0 成功 */
    public int setRobotPolicy(String policy) {
        return nativeSetRobotPolicy(mNativeHandle, policy);
    }

    /**
     * 动作透传通道（与 setRobotPolicy 策略通道相互独立），动作名称与手柄 mc_desired_group
     * 动作一致（如 passive / joint_default / joint_down / rl_control / rl_control_recovery，
     * 以运动控制侧支持为准）。需服务端 ≥ 1.2.0。错误码：0 成功
     */
    public int setRobotAction(String action) {
        return nativeSetRobotAction(mNativeHandle, action);
    }

    /** 摔倒恢复（需服务端 ≥ 1.2.0，v1.4.2 起内部经动作透传通道下发）。错误码：0 成功 */
    public int recovery() {
        return nativeRecovery(mNativeHandle);
    }

    /**
     * 强制切换到 SDK 控制并夺取控制权（多客户端仲裁，需服务端 ≥ 1.1.0；
     * 旧版服务端自动降级为普通模式切换）。
     * 错误码原样透传：0 成功；-5 控制权被其他客户端占用；-6 非 owner；
     * -7 令牌非法；-8 物理手柄接管中（需手柄交权或先调 {@link #releaseGamepadOverride(String)}）
     */
    public int forceSetControlMode() {
        return nativeForceSetControlMode(mNativeHandle);
    }

    /**
     * 显式解除物理手柄锁（无手柄/远程运维恢复通道，需服务端 ≥ 1.3.1）。
     * 仅清锁，不改变控制模式；成功后仍需要 {@link #forceSetControlMode()} 进入 SDK 控制。
     *
     * @param reason 审计原因（写入服务端日志），可为空串
     * @return 0 成功（含锁原本未激活）；-7 令牌非法/未注册；-1 旧版服务端不支持
     */
    public int releaseGamepadOverride(String reason) {
        return nativeReleaseGamepadOverride(mNativeHandle, reason);
    }

    /** {@link #releaseGamepadOverride(String)} 的无原因重载。 */
    public int releaseGamepadOverride() {
        return releaseGamepadOverride("");
    }

    /**
     * 客户端心跳（需服务端 ≥ 1.3.2）。控制态静止时可维持 10s 在线看门狗，非控制态刷新
     * 服务端活跃窗口；若服务端重启导致返回 -7，SDK 会自动以原角色重注册并重试。
     *
     * @return 0 成功；-7 重注册后仍失败；-1 旧版服务端或传输失败
     */
    public int heartbeat() {
        return nativeHeartbeat(mNativeHandle);
    }

    /**
     * 启动后台自动心跳线程（默认周期 3000ms，合法范围 500~30000ms）。
     * 持有控制权且静止不发速度指令时自动保活，并在服务端重启后自动重注册令牌。
     */
    public void startAutoHeartbeat(int intervalMs) {
        nativeStartAutoHeartbeat(mNativeHandle, intervalMs);
    }

    /** 以默认 3000ms 周期启动后台自动心跳线程。 */
    public void startAutoHeartbeat() {
        startAutoHeartbeat(3000);
    }

    /** 停止后台自动心跳线程（线程安全、幂等，{@link GalileoRobot#close()} 时也会自动停止）。 */
    public void stopAutoHeartbeat() {
        nativeStopAutoHeartbeat(mNativeHandle);
    }

    /** 查询后台自动心跳线程是否运行中。 */
    public boolean isAutoHeartbeatRunning() {
        return nativeIsAutoHeartbeatRunning(mNativeHandle);
    }

    /**
     * 显式主动释放本客户端持有的 SDK 控制权（幂等，需服务端 ≥ 1.3.3；旧服务端自动回退切回手柄模式）。
     *
     * @return 0 成功；-6 当前由其他客户端持有；-7 令牌非法；-1 传输失败
     */
    public int releaseControl() {
        return nativeReleaseControl(mNativeHandle);
    }

    /**
     * 当前进程是否持有 SDK 控制权（多客户端仲裁，需服务端 ≥ 1.1.0；
     * 旧版服务端恒返回 false）。
     */
    public boolean isControlMine() {
        return nativeIsControlMine(mNativeHandle);
    }

    /**
     * 本进程的客户端令牌（多客户端仲裁身份，需服务端 ≥ 1.1.0）。
     * 返回 0 表示处于 legacy 降级模式（注册未成功，速度指令走旧话题且会被服务端丢弃）。
     */
    public long getClientToken() {
        return nativeGetClientToken(mNativeHandle);
    }

    // native 方法（实现见 android/jni/galileo_jni.cpp）

    private native int nativeStandUp(long h);

    private native int nativeStandDown(long h);

    private native int nativeStopMove(long h);

    private native int nativeMove(long h, float velocityX, float velocityY, float velocityYaw);

    private native int nativePassive(long h);

    private native int nativeRealtimeMotionControl(long h);

    private native int nativeSetRobotPolicy(long h, String policy);

    private native int nativeSetRobotAction(long h, String action);

    private native int nativeRecovery(long h);

    private native int nativeForceSetControlMode(long h);

    private native int nativeReleaseGamepadOverride(long h, String reason);

    private native int nativeHeartbeat(long h);

    private native void nativeStartAutoHeartbeat(long h, int intervalMs);

    private native void nativeStopAutoHeartbeat(long h);

    private native boolean nativeIsAutoHeartbeatRunning(long h);

    private native int nativeReleaseControl(long h);

    private native boolean nativeIsControlMine(long h);

    private native long nativeGetClientToken(long h);
}

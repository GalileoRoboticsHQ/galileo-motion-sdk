package com.galileo.robot.sdk;

/** GalileoRobot 连接配置 */
public final class GalileoRobotConfig {

    /** 机器人 IP（必填） */
    public final String robotIp;
    /** zenoh 通道端口（默认 7450） */
    public final int zenohPort;
    /** zmq RPC 端口（默认 5555） */
    public final int zmqPort;
    /**
     * 是否订阅 1kHz 高频话题（joint_state / imu / user_command_scale，合计 ~2MB/s 下行）。
     * 默认 false：移动端不使用对应 getter 时务必保持关闭，否则 WiFi 链路排队会造成
     * 速度指令与 RPC 秒级波动延迟；需要 GetJointState()/GetImuData()/GetUserCommandScale() 时开启。
     */
    public final boolean subscribeHighRateData;
    /**
     * 客户端角色（进程级，需服务端 ≥ 1.3.0）。
     * <p><b>重要提示：</b>{@link RobotStateClient#ROLE_SLAM}（{@code "galileo-slam"}）与
     * {@link RobotStateClient#ROLE_APP}（{@code "galileo-app"}）为 Galileo 官方保留角色，
     * 绑定物理手柄定向交权与同角色仲裁。<b>第三方应用/二次开发接入时严禁复用这两个角色</b>，
     * 请传入独立自定义角色名（如 {@code "partner-app"}），避免与官方 APP/SLAM 互相响应或冲突。
     * 默认空串：不声明角色，行为与旧版 SDK 一致。
     */
    public final String clientRole;
    /**
     * 是否在 {@link GalileoRobot#create} 时自动开启后台心跳线程（默认 {@code true}）。
     * 开启后 APP / 第三方客户端无需自行编写心跳定时器即可维持在线看门狗、手柄交权活跃窗口，
     * 并在服务端重启后自动完成令牌重注册；{@link GalileoRobot#close()} 时自动停止。
     */
    public final boolean autoHeartbeat;
    /** 后台自动心跳周期（毫秒，默认 3000ms，合法范围 500~30000ms）。 */
    public final int heartbeatIntervalMs;

    private GalileoRobotConfig(Builder b) {
        this.robotIp = b.robotIp;
        this.zenohPort = b.zenohPort;
        this.zmqPort = b.zmqPort;
        this.subscribeHighRateData = b.subscribeHighRateData;
        this.clientRole = b.clientRole;
        this.autoHeartbeat = b.autoHeartbeat;
        this.heartbeatIntervalMs = b.heartbeatIntervalMs;
    }

    public static Builder builder() {
        return new Builder();
    }

    public static final class Builder {
        private String robotIp;
        private int zenohPort = 7450;
        private int zmqPort = 5555;
        private boolean subscribeHighRateData = false;
        private String clientRole = "";
        private boolean autoHeartbeat = true;
        private int heartbeatIntervalMs = 3000;

        /** 机器人 IP（必填） */
        public Builder robotIp(String robotIp) {
            this.robotIp = robotIp;
            return this;
        }

        /** zenoh 通道端口（机器人侧默认 7450） */
        public Builder zenohPort(int port) {
            this.zenohPort = port;
            return this;
        }

        /** zmq RPC 端口（机器人侧默认 5555） */
        public Builder zmqPort(int port) {
            this.zmqPort = port;
            return this;
        }

        /** 订阅 1kHz 高频话题（默认 false；需要 GetJointState/GetImuData/GetUserCommandScale 时开启） */
        public Builder subscribeHighRateData(boolean enable) {
            this.subscribeHighRateData = enable;
            return this;
        }

        /**
         * 设置客户端角色（默认空串，需服务端 ≥ 1.3.0）。
         * <p><b>第三方接入重要提示：</b>{@code "galileo-app"} 与 {@code "galileo-slam"} 为
         * Galileo 官方保留角色，第三方客户端请使用独立的自定义角色名（如 {@code "thirdparty-control"}），
         * 避免与官方 APP / SLAM 产生手柄误交权或控制权互相影响。
         */
        public Builder clientRole(String role) {
            this.clientRole = role == null ? "" : role;
            return this;
        }

        /** 是否在创建连接后自动开启后台心跳线程（默认 {@code true}）。 */
        public Builder autoHeartbeat(boolean enable) {
            this.autoHeartbeat = enable;
            return this;
        }

        /** 设置后台自动心跳周期（毫秒，默认 3000ms，合法范围 500~30000ms）。 */
        public Builder heartbeatIntervalMs(int intervalMs) {
            this.heartbeatIntervalMs = intervalMs;
            return this;
        }

        public GalileoRobotConfig build() {
            if (robotIp == null || robotIp.trim().isEmpty()) {
                throw new IllegalArgumentException("robotIp 不能为空");
            }
            return new GalileoRobotConfig(this);
        }
    }
}

package com.galileo.robot.sdk;

import android.content.Context;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;

/**
 * galileo robot SDK 入口（E1/C1 通用）。
 *
 * <p>用法示例：
 * <pre>{@code
 * try (GalileoRobot robot = GalileoRobot.create(context,
 *         GalileoRobotConfig.builder().robotIp("192.168.144.130").build())) {
 *     robot.getSportClient().enterSdkControl();
 *     robot.getSportClient().standUp();
 *     BatteryStatus battery = robot.getStateClient().getBatteryStatus();
 *     ...
 *     robot.getSportClient().standDown();
 *     robot.getSportClient().restoreJoystickControl();
 * }
 * }</pre>
 *
 * <p>线程说明：内部持有 HermesMMCore 与事件泵线程；状态 getter 仅读取本地
 * pub/sub 缓存（无数据前返回默认值，不阻塞网络）；控制/动作类 RPC 建议在后台线程调用，
 * 服务端重启后会自动重注册令牌。{@link #create} 默认自动开启 3s 后台心跳线程
 * （{@link GalileoRobotConfig#autoHeartbeat} 默认为 {@code true}），APP 与第三方客户端
 * 无需自行编写心跳定时器。使用完毕必须 {@link #close()}。
 */
public final class GalileoRobot implements AutoCloseable {

    static {
        System.loadLibrary("galileo_jni");
    }

    private long mNativeHandle;
    private final RobotStateClient mStateClient;
    private final SportClient mSportClient;

    private GalileoRobot(long nativeHandle) {
        mNativeHandle = nativeHandle;
        mStateClient = new RobotStateClient(nativeHandle);
        mSportClient = new SportClient(nativeHandle);
    }

    /**
     * 创建机器人连接（同步初始化通讯链路）。
     *
     * @param context 任意 Context，配置文件写入其 filesDir
     * @param config  连接配置
     * @throws GalileoSdkException 初始化失败（机器人不可达/配置错误等）
     */
    public static GalileoRobot create(Context context, GalileoRobotConfig config) {
        File cfgFile = new File(context.getFilesDir(), "galileo_robot_sdk.yaml");
        try {
            writeConfig(cfgFile, config);
        } catch (IOException e) {
            throw new GalileoSdkException("写入配置文件失败: " + cfgFile, e);
        }
        long handle = nativeCreate(cfgFile.getAbsolutePath(), config.subscribeHighRateData, config.clientRole);
        if (handle == 0) {
            throw new GalileoSdkException(
                    "初始化失败：机器人 " + config.robotIp + " 不可达或通讯配置错误（详见 logcat GalileoRobotSDK）");
        }
        GalileoRobot robot = new GalileoRobot(handle);
        // 底层 SportClient 构造时已默认开启 3000ms 自动心跳；仅在关闭或自定义周期时覆盖
        if (!config.autoHeartbeat) {
            robot.getSportClient().stopAutoHeartbeat();
        } else if (config.heartbeatIntervalMs != 3000) {
            robot.getSportClient().startAutoHeartbeat(config.heartbeatIntervalMs);
        }
        return robot;
    }

    /** 状态查询客户端 */
    public RobotStateClient getStateClient() {
        return mStateClient;
    }

    /** 运动控制客户端 */
    public SportClient getSportClient() {
        return mSportClient;
    }

    @Override
    public synchronized void close() {
        if (mNativeHandle != 0) {
            nativeDestroy(mNativeHandle);
            mNativeHandle = 0;
        }
    }

    // ------------------------------------------------------------------
    // 配置文件：与 examples/*/normal/config/*.yaml 模板一致的静态连接配置
    // ------------------------------------------------------------------

    private static void writeConfig(File file, GalileoRobotConfig config) throws IOException {
        String yaml = "HermesMM:\n"
                + "  channel:\n"
                + "    backends:\n"
                + "      - type: zenoh\n"
                + "        name: zenoh-default\n"
                + "        options:\n"
                + "          mode: \"peer\"\n"
                + "          connect: \"tcp/" + config.robotIp + ":" + config.zenohPort + "\"\n"
                + "          multicast_scouting: false\n"
                + "          log_level: \"warn\"\n"
                + "          pub_topics_options:\n"
                + "            - topic_name: \"(.*)\"\n"
                + "              shm_enabled: false\n"
                + "              low_latency: true\n"
                + "          sub_topics_options:\n"
                + "            - topic_name: \"(.*)\"\n"
                + "              shm_enabled: false\n"
                + "    pub_topics_options:\n"
                + "      - topic_name: \"(.*)\"\n"
                + "        enable_backends: [zenoh-default]\n"
                + "    sub_topics_options:\n"
                + "      - topic_name: \"(.*)\"\n"
                + "        enable_backends: [zenoh-default]\n"
                + "\n"
                + "  rpc:\n"
                + "    backends:\n"
                + "      - type: zmq\n"
                + "        name: zmq_client\n"
                + "        options:\n"
                + "          zmq_address: \"tcp://" + config.robotIp + ":" + config.zmqPort + "\"\n"
                + "          clients_options:\n"
                + "            - func_name: \"(.*)\"\n"
                + "              shm_enabled: false\n";
        try (FileOutputStream fos = new FileOutputStream(file)) {
            fos.write(yaml.getBytes(StandardCharsets.UTF_8));
        }
    }

    // ------------------------------------------------------------------
    // native 方法（实现见 android/jni/galileo_jni.cpp）
    // ------------------------------------------------------------------

    private static native long nativeCreate(String cfgPath, boolean highRateData, String clientRole);

    private static native void nativeDestroy(long handle);
}

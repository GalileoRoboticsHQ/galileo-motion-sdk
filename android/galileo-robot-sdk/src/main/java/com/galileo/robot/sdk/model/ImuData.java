package com.galileo.robot.sdk.model;

/** IMU 数据（服务端 1kHz 透传） */
public final class ImuData {
    /** 时间戳（us） */
    public long utime;
    /** 加速度（m/s²，3 维） */
    public double[] acceleration = new double[0];
    /** 角速度（rad/s，3 维） */
    public double[] angularVelocity = new double[0];
    /** 姿态四元数 */
    public Quaternion quaternion = new Quaternion();

    @Override
    public String toString() {
        StringBuilder sb = new StringBuilder("ImuData{utime=" + utime
                + ", acc=[");
        for (double v : acceleration) sb.append(String.format("%.3f ", v));
        sb.append("], gyro=[");
        for (double v : angularVelocity) sb.append(String.format("%.3f ", v));
        sb.append("], ").append(quaternion).append("}");
        return sb.toString();
    }
}

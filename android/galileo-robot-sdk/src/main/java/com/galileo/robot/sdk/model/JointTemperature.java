package com.galileo.robot.sdk.model;

/** 关节温度 */
public final class JointTemperature {
    /** 时间戳（us） */
    public long utime;
    /** 关节数 */
    public int jointNum;
    /** 关节驱动器温度 */
    public float[] jointDriverTemp = new float[0];
    /** 关节电机温度 */
    public float[] jointMotorTemp = new float[0];

    @Override
    public String toString() {
        StringBuilder sb = new StringBuilder("JointTemperature{jointNum=" + jointNum
                + ", driver=[");
        for (float t : jointDriverTemp) sb.append(String.format("%.1f ", t));
        sb.append("], motor=[");
        for (float t : jointMotorTemp) sb.append(String.format("%.1f ", t));
        sb.append("]}");
        return sb.toString();
    }
}

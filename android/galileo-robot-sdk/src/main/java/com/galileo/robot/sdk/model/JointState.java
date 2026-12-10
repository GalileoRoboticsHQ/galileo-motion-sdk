package com.galileo.robot.sdk.model;

/** 关节状态（服务端 1kHz 透传） */
public final class JointState {
    /** 时间戳（us） */
    public long utime;
    /** 关节数 */
    public int jointNum;
    /** 关节名称 */
    public String[] jointName = new String[0];
    /** 关节位置（rad） */
    public double[] position = new double[0];
    /** 关节速度（rad/s） */
    public double[] velocity = new double[0];
    /** 关节力矩（N·m） */
    public double[] effort = new double[0];

    @Override
    public String toString() {
        StringBuilder sb = new StringBuilder("JointState{utime=" + utime
                + ", jointNum=" + jointNum
                + ", position=[");
        for (double v : position) sb.append(String.format("%.3f ", v));
        sb.append("], velocity=[");
        for (double v : velocity) sb.append(String.format("%.3f ", v));
        sb.append("], effort=[");
        for (double v : effort) sb.append(String.format("%.3f ", v));
        sb.append("]}");
        return sb.toString();
    }
}

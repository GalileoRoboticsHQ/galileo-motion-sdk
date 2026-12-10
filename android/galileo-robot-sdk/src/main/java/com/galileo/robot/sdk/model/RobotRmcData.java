package com.galileo.robot.sdk.model;

/** GPS RMC 运动数据 */
public final class RobotRmcData {
    /** RMC 是否有效 */
    public boolean valid;
    /** 速度（节） */
    public double speedKnots;

    @Override
    public String toString() {
        return "RobotRmcData{valid=" + valid + ", speedKnots=" + speedKnots + "}";
    }
}

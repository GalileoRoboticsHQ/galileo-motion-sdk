package com.galileo.robot.sdk.model;

/** GPS GGA 定位数据 */
public final class RobotGgaData {
    public double latitude;
    public double longitude;
    public double altitude;
    public int numSatellites;

    @Override
    public String toString() {
        return "RobotGgaData{lat=" + latitude + ", lon=" + longitude
                + ", alt=" + altitude + ", satellites=" + numSatellites + "}";
    }
}

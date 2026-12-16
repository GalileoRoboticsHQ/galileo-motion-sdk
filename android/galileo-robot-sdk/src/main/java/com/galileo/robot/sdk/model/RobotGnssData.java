package com.galileo.robot.sdk.model;

/** 全量 GNSS / RTK 定位数据（v1.6.0 起取代旧 RobotGgaData/RobotRmcData） */
public final class RobotGnssData {
    public boolean devicePresent;
    public int presenceState;
    public boolean fixValid;
    public int fixQuality;
    public String source = "";
    public String vendor = "";
    public String model = "";
    public double latitude;
    public double longitude;
    public double altitude;
    public int numSatellites;
    public double speedKnots;
    public double headingDeg;

    @Override
    public String toString() {
        return "RobotGnssData{present=" + devicePresent + ", fix=" + fixValid
                + ", qual=" + fixQuality + ", src=" + source
                + ", lat=" + latitude + ", lon=" + longitude
                + ", alt=" + altitude + ", sats=" + numSatellites + "}";
    }
}

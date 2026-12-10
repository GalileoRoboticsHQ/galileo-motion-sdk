package com.galileo.robot.sdk.model;

/** 四元数（x, y, z, w） */
public final class Quaternion {
    public double x;
    public double y;
    public double z;
    public double w;

    @Override
    public String toString() {
        return "Quaternion{x=" + x + ", y=" + y + ", z=" + z + ", w=" + w + "}";
    }
}

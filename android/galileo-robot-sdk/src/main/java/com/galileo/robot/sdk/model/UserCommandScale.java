package com.galileo.robot.sdk.model;

/** 运动控制速度缩放系数（服务端 1kHz 透传） */
public final class UserCommandScale {
    /** 前进速度缩放 */
    public double velocityXForwardScale;
    /** 后退速度缩放 */
    public double velocityXBackwardScale;
    /** 横移速度缩放 */
    public double velocityYScale;
    /** 旋转速度缩放 */
    public double velocityYawScale;

    @Override
    public String toString() {
        return "UserCommandScale{forward=" + velocityXForwardScale
                + ", backward=" + velocityXBackwardScale
                + ", y=" + velocityYScale
                + ", yaw=" + velocityYawScale + "}";
    }
}

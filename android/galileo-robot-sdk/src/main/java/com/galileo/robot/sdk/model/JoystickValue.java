package com.galileo.robot.sdk.model;

/** 摇杆处理后速度（服务端按摇杆频率 100Hz 广播，缩放/死区/低通/限幅后的值） */
public final class JoystickValue {
    /** 前进速度（m/s） */
    public double velocityX;
    /** 横移速度（m/s） */
    public double velocityY;
    /** 旋转角速度（rad/s） */
    public double velocityYaw;

    @Override
    public String toString() {
        return "JoystickValue{x=" + velocityX + ", y=" + velocityY + ", yaw=" + velocityYaw + "}";
    }
}

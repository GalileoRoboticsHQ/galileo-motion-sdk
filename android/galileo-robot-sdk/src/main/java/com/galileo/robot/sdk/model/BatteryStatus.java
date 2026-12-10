package com.galileo.robot.sdk.model;

/** 电池状态（字段与 lcm_types::BatteryStatusData 一一对应，由 JNI 层填充） */
public final class BatteryStatus {
    /** 母线电压（原始整数值） */
    public int busVoltage;
    /**
     * 充电百分比原始值（×10，即 455 表示 45.5%）。
     * 建议使用 {@link com.galileo.robot.sdk.RobotStateClient#getChargePercentage()}，
     * 其已按 C++ SDK 语义做 /10 换算。
     */
    public int chargePercentage;
    /** 放电电流 */
    public int dischargeCurrent;
    /** 电池错误码 */
    public int errorCode;
    /** 电池组总电压 */
    public int totalPackVoltage;
    /** 电芯均衡状态 */
    public int cellBalanceStatus;
    /** 电池型号（空串表示未识别） */
    public String batteryModel = "";
    /** 温度（路数随电池型号变化，长度以实际下发为准） */
    public int[] temperature = new int[0];
    /** 电芯电压（节数随电池型号变化，长度以实际下发为准） */
    public int[] batteryCell = new int[0];

    @Override
    public String toString() {
        return "BatteryStatus{charge=" + chargePercentage + "%, busVoltage=" + busVoltage
                + ", totalPackVoltage=" + totalPackVoltage + ", dischargeCurrent=" + dischargeCurrent
                + ", errorCode=" + errorCode + ", cellBalanceStatus=" + cellBalanceStatus
                + ", batteryModel=" + batteryModel + "}";
    }
}

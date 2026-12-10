# 状态数据模型

下表列出 C++（`lcm_types::*` / `galileo::robot::e1::*`）与 Android（`com.galileo.robot.sdk.model.*`）中全部公开状态结构体与字段定义。

## 电池状态 `BatteryStatusData` / `BatteryStatus`

| 字段名 (C++) | 类型 | 说明 |
| :--- | :--- | :--- |
| `bus_voltage` | `int32_t` | 母线电压 |
| `charge_percentage` | `int32_t` | 电量百分比原始值（`GetChargePercentage()` 已除以 `10.0f` 转为 `0~100%`） |
| `discharge_current` | `int32_t` | 放电电流 |
| `error_code` | `int32_t` | 电池故障码（`0` 正常） |
| `total_pack_voltage` | `int32_t` | 电池包总电压 |
| `temperature_count` | `int32_t` | 温度传感器数量 |
| `temperature` | `std::vector<int32_t>` | 各测点温度数组（长度 `temperature_count`） |
| `battery_cell_count` | `int32_t` | 电芯串数 |
| `battery_cell` | `std::vector<int32_t>` | 各串电芯电压数组（长度 `battery_cell_count`） |
| `cell_balance_status` | `int32_t` | 电芯均衡状态位掩码 |
| `battery_model` | `std::string` | 电池型号标识字符串 |

## 关节温度 `JointTemperature`

| 字段名 (C++) | 类型 | 说明 |
| :--- | :--- | :--- |
| `utime` | `int64_t` | 时间戳（微秒） |
| `joint_num` | `int8_t` | 关节数量 |
| `joint_driver_temp` | `std::vector<float>` | 各关节驱动板温度（°C） |
| `joint_motor_temp` | `std::vector<float>` | 各关节电机绕组温度（°C） |

## 关节状态 `JointStateData` / `JointState`（1kHz）

| 字段名 (C++) | 类型 | 说明 |
| :--- | :--- | :--- |
| `utime` | `int64_t` | 时间戳（微秒） |
| `joint_num` | `int8_t` | 关节数量 |
| `joint_name` | `std::vector<std::string>` | 各关节名称列表 |
| `position` | `std::vector<double>` | 关节位置（rad） |
| `velocity` | `std::vector<double>` | 关节速度（rad/s） |
| `effort` | `std::vector<double>` | 关节力矩（N·m） |

## 惯性测量单元 `ImuData`（1kHz）

| 字段名 (C++) | 类型 | 说明 |
| :--- | :--- | :--- |
| `utime` | `int64_t` | 时间戳（微秒） |
| `acceleration[3]` | `double[3]` | 三轴线加速度 `[ax, ay, az]`（m/s²） |
| `angular_velocity[3]` | `double[3]` | 三轴角速度 `[gx, gy, gz]`（rad/s） |
| `quaternion` | `lcm_types::Quaternion` | 姿态四元数（`w`, `x`, `y`, `z`） |

## 速度缩放 `UserCommandScaleData` / `UserCommandScale`（1kHz）

| 字段名 (C++) | 类型 | 说明 |
| :--- | :--- | :--- |
| `velocity_x_forward_scale` | `double` | 前进速度上限缩放系数 |
| `velocity_x_backward_scale` | `double` | 后退速度上限缩放系数 |
| `velocity_y_scale` | `double` | 横移速度上限缩放系数 |
| `velocity_yaw_scale` | `double` | 偏航角速度上限缩放系数 |

## 摇杆速度 `UserCommandData` / `JoystickValue`（100Hz）

| 字段名 (C++) | 类型 | 说明 |
| :--- | :--- | :--- |
| `velocity_x` | `double` | 摇杆处理后前进速度（m/s） |
| `velocity_y` | `double` | 摇杆处理后横移速度（m/s） |
| `velocity_yaw` | `double` | 摇杆处理后旋转角速度（rad/s） |

## GPS 定位 `RobotGgaData` & `RobotRmcData`

| 结构体 | 字段名 | 类型 | 说明 |
| :--- | :--- | :--- | :--- |
| `RobotGgaData` | `latitude` / `longitude` | `double` | 纬度 / 经度 |
| `RobotGgaData` | `altitude` | `double` | 海拔高度（m） |
| `RobotGgaData` | `num_satellites` | `int` | 可见卫星数量 |
| `RobotRmcData` | `valid` | `bool` | RMC 定位是否有效 |
| `RobotRmcData` | `speed_knots` | `double` | 地面速度（节） |

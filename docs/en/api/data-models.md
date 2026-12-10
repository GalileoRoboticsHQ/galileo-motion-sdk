# Data Models

Complete field definitions for C++ (`lcm_types::*` / `galileo::robot::e1::*`) and Android (`com.galileo.robot.sdk.model.*`) telemetry structs.

## Battery (`BatteryStatusData` / `BatteryStatus`)

| Field (C++) | Type | Description |
| :--- | :--- | :--- |
| `bus_voltage` | `int32_t` | Bus voltage |
| `charge_percentage` | `int32_t` | Raw battery charge percentage (`GetChargePercentage()` divides by `10.0f` for `0~100%`) |
| `discharge_current` | `int32_t` | Discharge current |
| `error_code` | `int32_t` | Battery fault code (`0` = healthy) |
| `total_pack_voltage` | `int32_t` | Total battery pack voltage |
| `temperature_count` | `int32_t` | Number of temperature sensors |
| `temperature` | `std::vector<int32_t>` | Sensor temperatures (length `temperature_count`) |
| `battery_cell_count` | `int32_t` | Number of battery cells |
| `battery_cell` | `std::vector<int32_t>` | Per-cell voltages (length `battery_cell_count`) |
| `cell_balance_status` | `int32_t` | Cell balancing status bitmask |
| `battery_model` | `std::string` | Battery model identifier |

## Joint Temperature (`JointTemperature`)

| Field (C++) | Type | Description |
| :--- | :--- | :--- |
| `utime` | `int64_t` | Timestamp (microseconds) |
| `joint_num` | `int8_t` | Number of joints |
| `joint_driver_temp` | `std::vector<float>` | Driver board temperatures (°C) |
| `joint_motor_temp` | `std::vector<float>` | Motor winding temperatures (°C) |

## Joint State (`JointStateData` / `JointState`, 1 kHz)

| Field (C++) | Type | Description |
| :--- | :--- | :--- |
| `utime` | `int64_t` | Timestamp (microseconds) |
| `joint_num` | `int8_t` | Number of joints |
| `joint_name` | `std::vector<std::string>` | Joint names |
| `position` | `std::vector<double>` | Joint positions (rad) |
| `velocity` | `std::vector<double>` | Joint velocities (rad/s) |
| `effort` | `std::vector<double>` | Joint torques (N·m) |

## IMU (`ImuData`, 1 kHz)

| Field (C++) | Type | Description |
| :--- | :--- | :--- |
| `utime` | `int64_t` | Timestamp (microseconds) |
| `acceleration[3]` | `double[3]` | Linear acceleration `[ax, ay, az]` (m/s²) |
| `angular_velocity[3]` | `double[3]` | Angular velocity `[gx, gy, gz]` (rad/s) |
| `quaternion` | `lcm_types::Quaternion` | Orientation quaternion (`w`, `x`, `y`, `z`) |

## Velocity Scale (`UserCommandScaleData` / `UserCommandScale`, 1 kHz)

| Field (C++) | Type | Description |
| :--- | :--- | :--- |
| `velocity_x_forward_scale` | `double` | Forward linear velocity scaling factor |
| `velocity_x_backward_scale` | `double` | Backward linear velocity scaling factor |
| `velocity_y_scale` | `double` | Lateral linear velocity scaling factor |
| `velocity_yaw_scale` | `double` | Yaw angular velocity scaling factor |

## Joystick Velocity (`UserCommandData` / `JoystickValue`, 100 Hz)

| Field (C++) | Type | Description |
| :--- | :--- | :--- |
| `velocity_x` | `double` | Processed joystick forward velocity (m/s) |
| `velocity_y` | `double` | Processed joystick lateral velocity (m/s) |
| `velocity_yaw` | `double` | Processed joystick yaw rate (rad/s) |

## GPS (`RobotGgaData` & `RobotRmcData`)

| Struct | Field | Type | Description |
| :--- | :--- | :--- | :--- |
| `RobotGgaData` | `latitude` / `longitude` | `double` | Latitude / longitude |
| `RobotGgaData` | `altitude` | `double` | Altitude (m) |
| `RobotGgaData` | `num_satellites` | `int` | Visible satellite count |
| `RobotRmcData` | `valid` | `bool` | RMC fix validity flag |
| `RobotRmcData` | `speed_knots` | `double` | Ground speed (knots) |

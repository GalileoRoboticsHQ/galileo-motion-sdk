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

## GNSS / RTK (`RobotGnssData` / `lcm_types::GnssSensorData`)

> Replaces legacy `RobotGgaData` / `RobotRmcData` since v1.6.0. Android counterpart: `com.galileo.robot.sdk.model.RobotGnssData`.

| Field (C++) | Type | Description |
| :--- | :--- | :--- |
| `device_state` | `int32_t` | `0`=`NOT_PRESENT`, `1`=`ONLINE_NO_FIX`, `2`=`ONLINE_ACTIVE` |
| `device_present` / `fix_valid` / `writable` | `int8_t` | Physical presence / fix validity / downlink write permission |
| `sensor_id` / `category` / `vendor` / `model` / `protocol` | `std::string` | Logical ID, category (`"rtk"`/`"gps"`), vendor, model, protocol driver |
| `latitude` / `longitude` / `altitude` / `undulation` | `double` | Latitude (°), longitude (°), altitude (m), geoid separation (m) |
| `fix_quality` / `heading_quality` / `pos_type_str` | `int32_t` / `std::string` | Fix quality (`0` invalid, `1` single, `2` DGPS, `4` RTK fix, `5` RTK float, `6` INS) & solution type string |
| `num_satellites` / `secondary_satellites` / `tracked_satellites` | `int32_t` | Primary / secondary / tracked satellite counts |
| `hdop` / `pdop` / `vdop` / `lat_std` / `lon_std` / `alt_std` / `diff_age` | `float` | DOP, standard deviations (m), and differential age (s) |
| `attitude_valid` / `heading` / `pitch` / `roll` | `int8_t` / `double` | Dual-antenna attitude validity and heading / pitch / roll (°) |
| `speed_mps` / `speed_knots` / `track_angle` | `double` | Ground speed (m/s, knots) and true-north track angle (°) |
| `diff_link_mode` / `net_4g_status` / `net_4g_rssi` | `std::string` / `int32_t` | Differential link mode, integrated 4G status (`-1..2`), RSSI (`0..31`) |
| `extra_json` | `std::string` | Extensible vendor-specific JSON payload |

`RobotGnssSystemData` (`lcm_types::GnssSystemData`) bundles `active_source`, `preferred_source`, `timestamp_ms`, and the three `RobotGnssData` snapshots `active`, `rtk`, and `gps`.

## UWB Ranging & Radar (`RobotUwbData` / `lcm_types::UwbStatusData`)

| Field (C++) | Type | Description |
| :--- | :--- | :--- |
| `device_state` / `device_present` / `position_valid` / `writable` | `int32_t` / `int8_t` | 3-state presence, physical presence, valid fix, writable flag |
| `sensor_id` / `vendor` / `model` / `protocol` / `firmware_version` / `sn` | `std::string` | Device metadata, firmware version, and serial number |
| `heart_cnt` / `range_status` / `radar_status` / `anchor_mask` / `ranging_anchor_mask` | `int32_t` | Heartbeat counter, ranging/radar status, and anchor bitmasks |
| `distance` / `angle` / `pitch_valid` / `pitch` / `xy_valid` / `x` / `y` | `float` / `int8_t` | Distance (m), azimuth (° `[-180,180]`), pitch, and planar coordinates (m) |
| `pos_state` / `pos_confidence` / `uwb_rssi` / `ble_rssi` | `int32_t` | Position state, confidence (`0..100`), and UWB/BLE RSSI |
| `sentry_valid` / `living_body_detected` / `head_touched` / `sentry_distance_m` | `int8_t` / `float` | Living-body sentry detection, head-touch state, and detection range (m) |

## External Sensor Inventory (`ExternalSensorInventory` & `ExternalSensorInfo`)

- `ExternalSensorInventory` contains `active_gnss_source`, `preferred_gnss_source`, `timestamp_ms`, and `std::vector<ExternalSensorInfo> sensors`.
- `ExternalSensorInfo` exposes `id`, `category`, `vendor`, `model`, `protocol`, `enabled`, `writable`, `state` (`ExternalSensorState`), `state_name`, `device_present`, `data_valid`, `port`, `firmware_version`, `hardware_version`, `sn`, `last_rx_age_ms`, and `extra_json`.

## MCU3 Board & Thermal Status (`McuBoardStatus`)

| Field (C++) | Type | Description |
| :--- | :--- | :--- |
| `hw_ready` / `board_status_valid` / `fan_duty_valid` | `bool` | MCU3 readiness and board/fan readback validity |
| `battery_voltage_v` / `motor_bus_voltage_v` / `motor_bus_current_a` / `board_temperature_c` | `uint16_t` / `float` | Battery voltage (V), motor bus voltage (V) / current (A), board temperature (°C) |
| `fan_ch1_pct` / `fan_ch2_pct` / `fan_power_on` | `uint16_t` / `bool` | Channel 1 & 2 fan duty (%) and master fan power state |
| `fan_control_mode` / `fan_default_profile` | `std::string` | `"default"`\|`"custom"`; default sub-profile `"quiet"`\|`"balanced"`\|`"performance"` |
| `fan_auto_temp_enabled` / `fan_zone_mode` / `soc_temperature_c` | `bool` / `std::string` / `float` | Auto thermal control state, `"split"`/`"unified"` zoning, SoC temperature (°C) |
| `fan_dominant_source_ch1` / `fan_dominant_source_ch2` | `std::string` | Active dominant heat source for Ch1 / Ch2 (e.g. `"front_motor(68.0C)"` / `"idle_floor"`) |
| `light_on` / `radar_power_on` / `led_control_mode` / `led_red` / `led_green` / `led_blue` / `led_period` / `led_mode` | `bool` / `std::string` / `uint8_t` / `uint16_t` | Headlight, radar power, and RGB LED policy & parameters |
| `host_estop_active` / `physical_estop_active` / `estop_source` | `bool` / `std::string` | Host/physical E-Stop states and trigger source (`"none"`/`"joystick"`/`"web"`/`"sdk"`/`"hardware"`) |
| `cap_*` / `allow_*` | `bool` | Per-model hardware capability flags and server policy permission flags |

## Dynamic Capabilities (`RobotCapabilities` & `PeripheralCapability`)

- `PeripheralCapability` contains `bool supported` (hardware present on this model) and `bool allowed` (policy allows SDK control).
- `RobotCapabilities` contains `valid`, `robot_model`, `server_version`, `robot_status_driver`, seven `PeripheralCapability` fields (`light`, `fan`, `rgb_led`, `radar_power`, `imu_reset`, `mcu_reset`, `board_status`), plus `external_sensors`, `gnss_has_rtk`, `gnss_has_gps`, `gnss_source_switch_supported`, `uwb_configured`, and `raw_json`.

## Joint Over-Temperature Diagnostics (`JointOverTempStatus` & `OverTempJointInfo`)

| Struct | Field | Type | Description |
| :--- | :--- | :--- | :--- |
| `JointOverTempStatus` | `valid` / `motor_overtemp` / `driver_overtemp` | `bool` | Validity and whether any motor / driver is over-temperature |
| `JointOverTempStatus` | `motor_threshold` / `driver_threshold` / `max_motor_temp` / `max_driver_temp` | `float` | Protection thresholds and peak temperatures across all joints (°C) |
| `JointOverTempStatus` | `joint_count` / `joint_names` | `int32_t` / `std::vector<std::string>` | Total joint count and full joint name table |
| `JointOverTempStatus` | `overtemp_motors` / `overtemp_drivers` | `std::vector<OverTempJointInfo>` | Detailed lists of over-heated motors and driver boards |
| `OverTempJointInfo` | `index` / `name` / `temperature` / `threshold` | `int32_t` / `std::string` / `float` | Over-heated joint index, name, live temperature, and threshold (°C) |

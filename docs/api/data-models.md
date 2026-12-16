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

## GNSS / RTK 定位 `RobotGnssData`（`lcm_types::GnssSensorData`）

> v1.6.0 起取代旧版 `RobotGgaData` / `RobotRmcData`。Android 侧对应 `com.galileo.robot.sdk.model.RobotGnssData`。

| 字段名 (C++) | 类型 | 说明 |
| :--- | :--- | :--- |
| `device_state` | `int32_t` | `0`=`NOT_PRESENT`，`1`=`ONLINE_NO_FIX`，`2`=`ONLINE_ACTIVE` |
| `device_present` / `fix_valid` / `writable` | `int8_t` | 设备是否接入 / 定位解是否有效 / 是否允许下行写控制 |
| `sensor_id` / `category` / `vendor` / `model` / `protocol` | `std::string` | 传感器逻辑 ID、分类（`"rtk"`/`"gps"`）、厂商、型号与协议名 |
| `latitude` / `longitude` / `altitude` / `undulation` | `double` | 纬度（°）、经度（°）、海拔（m）、大地水准面高（m） |
| `fix_quality` / `heading_quality` / `pos_type_str` | `int32_t` / `std::string` | 定位质量（`0` 无效、`1` 单点、`2` DGPS、`4` RTK 固定解、`5` RTK 浮点解、`6` INS）与解类型名 |
| `num_satellites` / `secondary_satellites` / `tracked_satellites` | `int32_t` | 主天线使用卫星数 / 副天线卫星数 / 跟踪卫星数 |
| `hdop` / `pdop` / `vdop` / `lat_std` / `lon_std` / `alt_std` / `diff_age` | `float` | 精度因子、标准差（m）与差分龄期（s） |
| `attitude_valid` / `heading` / `pitch` / `roll` | `int8_t` / `double` | 双天线定向有效性及航向/俯仰/横滚角（°） |
| `speed_mps` / `speed_knots` / `track_angle` | `double` | 地面速度（m/s、节）与真北航迹角（°） |
| `diff_link_mode` / `net_4g_status` / `net_4g_rssi` | `std::string` / `int32_t` | RTK 差分模式、内置 4G 在线状态（`-1..2`）与信号强度（`0..31`） |
| `extra_json` | `std::string` | 厂商扩展状态 JSON |

`RobotGnssSystemData`（`lcm_types::GnssSystemData`）聚合了 `active_source`、`preferred_source`、`timestamp_ms` 及 `active`、`rtk`、`gps` 三个 `RobotGnssData` 通道快照。

## UWB 定位与活体雷达 `RobotUwbData`（`lcm_types::UwbStatusData`）

| 字段名 (C++) | 类型 | 说明 |
| :--- | :--- | :--- |
| `device_state` / `device_present` / `position_valid` / `writable` | `int32_t` / `int8_t` | 在线三态、是否接入、定位是否有效、是否可写 |
| `sensor_id` / `vendor` / `model` / `protocol` / `firmware_version` / `sn` | `std::string` | 外设元数据与固件/序列号 |
| `heart_cnt` / `range_status` / `radar_status` / `anchor_mask` / `ranging_anchor_mask` | `int32_t` | 心跳计数、测距/雷达状态及锚点位掩码 |
| `distance` / `angle` / `pitch_valid` / `pitch` / `xy_valid` / `x` / `y` | `float` / `int8_t` | 距离（m）、水平角（° `[-180,180]`）、俯仰角与平面坐标（m） |
| `pos_state` / `pos_confidence` / `uwb_rssi` / `ble_rssi` | `int32_t` | 定位状态、置信度（`0..100`）与 UWB/BLE 信号强度 |
| `sentry_valid` / `living_body_detected` / `head_touched` / `sentry_distance_m` | `int8_t` / `float` | 哨兵活体探测、摸头检测与探测距离（m） |

## 外部传感器清单 `ExternalSensorInventory` & `ExternalSensorInfo`

- `ExternalSensorInventory` 包含 `active_gnss_source`、`preferred_gnss_source`、`timestamp_ms` 以及 `std::vector<ExternalSensorInfo> sensors`。
- `ExternalSensorInfo` 包含每个传感器的 `id`、`category`、`vendor`、`model`、`protocol`、`enabled`、`writable`、`state`（`ExternalSensorState`）、`state_name`、`device_present`、`data_valid`、`port`、`firmware_version`、`hardware_version`、`sn`、`last_rx_age_ms` 与 `extra_json`。

## MCU3 主板与热管理状态 `McuBoardStatus`

| 字段名 (C++) | 类型 | 说明 |
| :--- | :--- | :--- |
| `hw_ready` / `board_status_valid` / `fan_duty_valid` | `bool` | MCU3 就绪及板载状态/风扇回读有效性 |
| `battery_voltage_v` / `motor_bus_voltage_v` / `motor_bus_current_a` / `board_temperature_c` | `uint16_t` / `float` | 电池电压（V）、电机母线电压（V）/电流（A）与主板温度（°C） |
| `fan_ch1_pct` / `fan_ch2_pct` / `fan_power_on` | `uint16_t` / `bool` | 第 1/2 路风扇占空比（%）与风扇总电源状态 |
| `fan_control_mode` / `fan_default_profile` | `std::string` | `"default"`\|`"custom"`；默认策略子挡位 `"quiet"`\|`"balanced"`\|`"performance"` |
| `fan_auto_temp_enabled` / `fan_zone_mode` / `soc_temperature_c` | `bool` / `std::string` / `float` | 多热源自动温控启用状态、`"split"`/`"unified"` 分区模式与 SoC 温度（°C） |
| `fan_dominant_source_ch1` / `fan_dominant_source_ch2` | `std::string` | 前/后区当前主导热源（如 `"front_motor(68.0C)"` / `"idle_floor"`） |
| `light_on` / `radar_power_on` / `led_control_mode` / `led_red` / `led_green` / `led_blue` / `led_period` / `led_mode` | `bool` / `std::string` / `uint8_t` / `uint16_t` | 补光灯、雷达电源及 RGB 灯效策略与参数 |
| `host_estop_active` / `physical_estop_active` / `estop_source` | `bool` / `std::string` | 上位机硬急停、实体急停键及触发来源（`"none"`/`"joystick"`/`"web"`/`"sdk"`/`"hardware"`） |
| `cap_*` / `allow_*` | `bool` | 各 MCU 外设的机型硬件能力与服务端策略允许标记 |

## 动态能力清单 `RobotCapabilities` & `PeripheralCapability`

- `PeripheralCapability` 包含 `bool supported`（机型是否具备该硬件）与 `bool allowed`（策略是否允许 SDK 控制）。
- `RobotCapabilities` 包含 `valid`、`robot_model`、`server_version`、`robot_status_driver`，七组 `PeripheralCapability`（`light`、`fan`、`rgb_led`、`radar_power`、`imu_reset`、`mcu_reset`、`board_status`），以及 `external_sensors`、`gnss_has_rtk`、`gnss_has_gps`、`gnss_source_switch_supported`、`uwb_configured`、`raw_json`。

## 关节过温明细 `JointOverTempStatus` & `OverTempJointInfo`

| 结构体 | 字段名 | 类型 | 说明 |
| :--- | :--- | :--- | :--- |
| `JointOverTempStatus` | `valid` / `motor_overtemp` / `driver_overtemp` | `bool` | 数据有效性、电机/驱动板是否存在过温 |
| `JointOverTempStatus` | `motor_threshold` / `driver_threshold` / `max_motor_temp` / `max_driver_temp` | `float` | 电机与驱动板告警阈值及全量最高温度（°C） |
| `JointOverTempStatus` | `joint_count` / `joint_names` | `int32_t` / `std::vector<std::string>` | 关节总数与全量关节名表 |
| `JointOverTempStatus` | `overtemp_motors` / `overtemp_drivers` | `std::vector<OverTempJointInfo>` | 触发过温的电机与驱动板明细列表 |
| `OverTempJointInfo` | `index` / `name` / `temperature` / `threshold` | `int32_t` / `std::string` / `float` | 单个过温关节索引、名称、当前温度与阈值（°C） |

# C++ RobotStateClient (Telemetry & Control Mode)

- **Header**: `#include "galileo/robot/e1/robot_state/robot_state_client.hpp"`
- **Namespace**: `galileo::robot::e1` (aliases: `c1`, `c1w`, `e1w`, `x1w`)

::: tip Non-Blocking Local Snapshots
Telemetry getters (battery, joints, IMU, joystick, GNSS/RTK, UWB) read directly from a local **pub/sub cache snapshot** in microseconds without ever blocking; before the first frame arrives, clean default values are returned. Control/query RPCs (`GetServerVersion()`, `SetRobotControlMode()`, `GetControlIdentity()`, `IsControlMine()`, `GetExternalSensors()`, `GetMcuBoardStatus()`, `GetFanDefaultProfile()`, `GetRobotCapabilities()`, `GetSystemStatusJson()`, `GetJointOverTempStatus()`) execute synchronously over ZMQ RPC.
:::

## Initialization & Bandwidth Control

```cpp
RobotStateClient(ServiceClient client,
                 hermesmm::core::HermesMMCore& core,
                 const std::string& name = "RobotStateClient");

void Init();
void Init(bool subscribe_high_rate_data);
```

- `subscribe_high_rate_data = true` (default for `Init()`): subscribes to all telemetry topics including GNSS/UWB and the three 1 kHz streams.
- `subscribe_high_rate_data = false`: disables the three 1 kHz streams (`sdk_status_joint_state`, `sdk_status_imu`, `sdk_status_user_command_scale`, ~**2 MB/s** combined). Strongly recommended on **Wi-Fi / mobile** links to avoid queuing latency on uplink commands.

## Roles, Modes & Version Queries

| Method | Description |
| :--- | :--- |
| `static void SetClientRole(const std::string& role)` | Set process-wide client role before `Init()`. ⚠️ `kRoleApp` (`"galileo-app"`) and `kRoleSlam` (`"galileo-slam"`) are reserved for Galileo official clients; third-party integrations must pass a custom role name. |
| `bool SetRobotControlMode(const std::string& mode)` | Switch control mode (`"GalileoClientSdkControl"` / `"GalileoJoystickControl"`); auto-re-registers on `-7`. |
| `bool IsControlMine()` | Query whether this process holds SDK control ownership (auto-re-registers on `-7`). |
| `std::string GetControlIdentity()` | Returns `"mode\|role"`, e.g. `"GalileoClientSdkControl\|thirdparty-nav"` or `"GalileoJoystickControl\|gamepad"` (empty string on legacy servers). |
| `std::string GetSdkVersion()` | Returns SDK version string (e.g. `"1.6.5"`). |
| `std::string GetServerVersion()` | Queries on-robot server version via RPC (e.g. `"1.5.5"`; empty string if unsupported or unreachable). |

## Telemetry Getters

### System & Battery (10 Hz / 100 Hz)

| Method | Return Type | Description | Default (before first frame) |
| :--- | :--- | :--- | :--- |
| `GetChargeState()` | `bool` | Whether the battery is currently charging | `false` |
| `GetChargePercentage()` | `float` | Remaining battery percentage (`0.0 ~ 100.0`) | `0.0f` |
| `GetBatteryStatus()` | `lcm_types::BatteryStatusData` | Detailed battery telemetry (voltage, current, cells, temps, balance, model) | zeroed / empty |
| `GetRobotSystemErrorCode()` | `int` | Robot system error code | `-1` |
| `GetRobotBatteryErrorCode()` | `int` | Battery error code | `-1` |
| `GetRobotControlMode()` | `std::string` | Active robot control mode string | `""` |
| `GetRobotMotionStatus()` | `std::string` | Active motion state (`joint_default`, `joint_down`, `rl_control`, `passive`, etc.) | `""` |
| `GetRobotPolicyStatus()` | `int` | Active locomotion policy numeric code | `-1` |

### Adaptive External Sensors (GNSS / RTK / UWB), Temps & Joystick (10 Hz / 100 Hz)

::: warning Breaking Change in v1.6.0
Legacy `GetRobotGgaData()` / `GetRobotRmcData()` were removed in v1.6.0 and replaced by `GetRobotGnssData()` and `GetRobotUwbData()`. When a sensor is unplugged or times out, `device_present == 0` and `device_state == 0 (NOT_PRESENT)`.
:::

| Method | Return Type | Description |
| :--- | :--- | :--- |
| `GetRobotGnssData()` | `RobotGnssData` | Primary GNSS fix (RTK-first by default, switchable via `SetGnssSource()`; server ≥ 1.5.0) |
| `GetRobotRtkData()` | `RobotGnssData` | Dedicated RTK channel telemetry (server ≥ 1.5.0) |
| `GetRobotGpsData()` | `RobotGnssData` | Standalone 4G-GPS channel telemetry (`device_present == 0` if not equipped) |
| `GetRobotGnssSystemData()` | `RobotGnssSystemData` | Full GNSS system snapshot (`active_source` / `preferred_source` / `active` / `rtk` / `gps`) |
| `GetRobotUwbData()` | `RobotUwbData` | UWB ranging / AOA positioning and living-body radar status (server ≥ 1.5.0) |
| `GetExternalSensors()` | `ExternalSensorInventory` | Live RPC inventory of configured external sensors (presence state, vendor, model, firmware, writability) |
| `GetJointTemperature()` | `lcm_types::JointTemperature` | Joint driver & motor winding temperatures |
| `GetJoystickValue()` | `lcm_types::UserCommandData` | Processed joystick velocity (`x`, `y`, `yaw`, 100 Hz) |

### MCU3 Board Status, Capabilities & System Health Diagnostics (RPC)

| Method | Return Type | Description |
| :--- | :--- | :--- |
| `GetMcuBoardStatus(bool refresh = false)` | `McuBoardStatus` | MCU3 voltages/current/board temp, dual-channel fan duty & default thermal profile, SoC temp & dominant heat sources, RGB LED, hardware E-Stop source, and capability/permission flags (server ≥ 1.4.0; `refresh=true` forces immediate MCU readback) |
| `GetFanDefaultProfile()` | `std::string` | Active default fan thermal profile: `"quiet"` / `"balanced"` / `"performance"` (server ≥ 1.5.5; defaults to `"balanced"` on older servers) |
| `GetRobotCapabilities()` | `RobotCapabilities` | Dynamic per-model peripheral capabilities, policy permissions, and external sensor inventory (server ≥ 1.5.1 with automatic fallback) |
| `GetRobotCapabilitiesJson()` | `std::string` | Raw capabilities JSON for direct Web / gateway passthrough |
| `GetSystemStatusJson()` | `std::string` | Full system FSM health JSON (`lifecycle_state`, `system_flags`, `connections`, `active_faults`, `clearable_fault_count`; server ≥ 1.5.2) |
| `GetJointOverTempStatus()` | `JointOverTempStatus` | Per-joint motor & driver over-temperature diagnostics (index, name, temp, threshold; server ≥ 1.5.4 with automatic fallback) |

### 1 kHz High-Rate Telemetry (`Init(true)`)

| Method | Return Type | Description |
| :--- | :--- | :--- |
| `GetUserCommandScale()` | `lcm_types::UserCommandScaleData` | Motion-control velocity scaling factors |
| `GetJointState()` | `lcm_types::JointStateData` | Joint names, positions, velocities, and torques |
| `GetImuData()` | `lcm_types::ImuData` | 3-axis acceleration, angular velocity, and quaternion |

> See [Data Models](/en/api/data-models) for complete field definitions.

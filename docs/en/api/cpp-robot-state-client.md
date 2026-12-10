# C++ RobotStateClient (Telemetry & Control Mode)

- **Header**: `#include "galileo/robot/e1/robot_state/robot_state_client.hpp"`
- **Namespace**: `galileo::robot::e1` (aliases: `c1`, `c1w`, `e1w`, `x1w`)

::: tip Non-Blocking Local Snapshots
Except for the RPC methods (`GetServerVersion()`, `SetRobotControlMode()`, `GetControlIdentity()`, `IsControlMine()`), every state getter reads directly from a local **pub/sub cache snapshot** in microseconds without ever blocking. Before the first frame arrives, clean default values are returned.
:::

## Initialization & Bandwidth Control

```cpp
RobotStateClient(ServiceClient client,
                 hermesmm::core::HermesMMCore& core,
                 const std::string& name = "RobotStateClient");

void Init();
void Init(bool subscribe_high_rate_data);
```

- `subscribe_high_rate_data = true` (default for `Init()`): subscribes to all 10 telemetry topics including the three 1 kHz streams.
- `subscribe_high_rate_data = false`: disables the three 1 kHz streams (`sdk_status_joint_state`, `sdk_status_imu`, `sdk_status_user_command_scale`, ~**2 MB/s** combined). Strongly recommended on **Wi-Fi / mobile** links to avoid queuing latency on uplink commands.

## Roles, Modes & Version Queries

| Method | Description |
| :--- | :--- |
| `static void SetClientRole(const std::string& role)` | Set process-wide client role before `Init()`. ⚠️ `kRoleApp` (`"galileo-app"`) and `kRoleSlam` (`"galileo-slam"`) are reserved for Galileo official clients; third-party integrations must pass a custom role name. |
| `bool SetRobotControlMode(const std::string& mode)` | Switch control mode (`"GalileoClientSdkControl"` / `"GalileoJoystickControl"`); auto-re-registers on `-7`. |
| `bool IsControlMine()` | Query whether this process holds SDK control ownership (auto-re-registers on `-7`). |
| `std::string GetControlIdentity()` | Returns `"mode\|role"`, e.g. `"GalileoClientSdkControl\|thirdparty-nav"` or `"GalileoJoystickControl\|gamepad"` (empty string on legacy servers). |
| `std::string GetSdkVersion()` | Returns SDK version string (e.g. `"1.4.6"`). |
| `std::string GetServerVersion()` | Queries on-robot server version via RPC (empty string if unsupported or unreachable). |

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

### GPS, Temperatures & Joystick (10 Hz / 100 Hz)

| Method | Return Type | Description |
| :--- | :--- | :--- |
| `GetRobotGgaData()` | `RobotGgaData` | GPS GGA fix (latitude, longitude, altitude, satellites) |
| `GetRobotRmcData()` | `RobotRmcData` | GPS RMC status (valid flag, speed in knots) |
| `GetJointTemperature()` | `lcm_types::JointTemperature` | Joint driver & motor winding temperatures |
| `GetJoystickValue()` | `lcm_types::UserCommandData` | Processed joystick velocity (`x`, `y`, `yaw`, 100 Hz) |

### 1 kHz High-Rate Telemetry (`Init(true)`)

| Method | Return Type | Description |
| :--- | :--- | :--- |
| `GetUserCommandScale()` | `lcm_types::UserCommandScaleData` | Motion-control velocity scaling factors |
| `GetJointState()` | `lcm_types::JointStateData` | Joint names, positions, velocities, and torques |
| `GetImuData()` | `lcm_types::ImuData` | 3-axis acceleration, angular velocity, and quaternion |

> See [Data Models](/en/api/data-models) for complete field definitions.

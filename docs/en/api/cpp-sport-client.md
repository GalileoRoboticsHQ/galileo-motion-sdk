# C++ SportClient (Motion Control)

- **Header**: `#include "galileo/robot/e1/sport/sport_client.hpp"` (replace `e1` with `c1` / `c1w` / `e1w` / `x1w` as needed)
- **Namespace**: `galileo::robot::e1` (aliases: `c1`, `c1w`, `e1w`, `x1w`)

::: tip Built-In 3s Auto-Heartbeat
Constructing `SportClient` automatically starts a built-in `3 s` background heartbeat thread (first tick delayed by `3 s` to avoid racing with `SetClientRole()`/`Init()`) and stops it cleanly in `~SportClient()`. Application code **does not need to call `Heartbeat()` or `StartAutoHeartbeat()`**.
:::

## Constructor & Destructor

```cpp
explicit SportClient(ServiceClient client,
                     hermesmm::core::HermesMMCore& core,
                     const std::string& name = "SportClient");
~SportClient();
```

| Parameter | Type | Description |
| :--- | :--- | :--- |
| `client` | `std::shared_ptr<hermesmm::CServiceClient>` | RPC client shared with `RobotStateClient` |
| `core` | `hermesmm::core::HermesMMCore&` | Initialized `HermesMMCore` instance (must outlive `SportClient`) |
| `name` | `const std::string&` | Optional client name (default `"SportClient"`) |

## Motion & Posture Control

| Method | Description | Return Value |
| :--- | :--- | :--- |
| `int32_t StandUp()` | Stand up (dispatched via `SetRobotAction("joint_default")`, server ≥ 1.2.0) | `0` on success; negative [error code](/en/api/policies-and-errors#error-code-reference) |
| `int32_t StandDown()` | Lie down / crouch (via `SetRobotAction("joint_down")`, server ≥ 1.2.0) | `0` on success; negative error code |
| `int32_t RealtimeMotionControl()` | Enter real-time locomotion mode (via `SetRobotAction("rl_control")`) | `0` on success; negative error code |
| `int32_t Recovery()` | Fall recovery (via `SetRobotAction("rl_control_recovery")`) | `0` on success; negative error code |
| `int32_t Passive()` | **Passive / E-Stop** (joints go slack immediately; bypasses ownership checks for safety) | `0` on success; `-1` on transport error |
| `int32_t Move(PathPoint movePoint)` | Velocity command (`x` m/s, `y` m/s, `yaw` rad/s). Stream ~10 Hz while moving; server auto-zeroes after `1 s` of silence | `0` sent |
| `int32_t StopMove()` | Immediately publish a zero-velocity command `{0, 0, 0}` | `0` sent |
| `int32_t SetRobotAction(const std::string& action)` | Action passthrough (`mc_desired_group`, independent from policies): e.g. `passive`, `joint_default`, `joint_down`, `rl_control`, `rl_control_recovery` | `0` on success; negative error code |
| `int32_t SetRobotPolicy(const std::string& policy)` | Switch locomotion policy; see [Policies Table](/en/api/policies-and-errors#policy-name-numeric-code-reference) | `0` on success; negative error code |

### `PathPoint` Struct

```cpp
struct stPathPoint {
    float x;    // Forward velocity (m/s), positive forward
    float y;    // Lateral velocity (m/s), positive left
    float yaw;  // Yaw rate (rad/s), positive counter-clockwise
};
using PathPoint = stPathPoint;
```

## Arbitration & Gamepad Lock Recovery

| Method | Description | Return Value |
| :--- | :--- | :--- |
| `int32_t ForceSetControlMode()` | Preempt another SDK client and seize `GalileoClientSdkControl` (returns `-8` if physical gamepad is active) | `0`, `-5`, `-7`, `-8`, `-1` |
| `int32_t ReleaseControl()` | Explicitly and idempotently release your own SDK ownership back to joystick mode (returns `-6` if owned by another client) | `0`, `-6`, `-7`, `-1` |
| `int32_t ReleaseGamepadOverride(const std::string& reason = "")` | Clear physical gamepad lock for remote/headless recovery (audited in server logs) | `0`, `-7`, `-1` |
| `bool IsControlMine()` | Query whether this process currently owns `GalileoClientSdkControl` | `true` / `false` |
| `uint64_t GetClientToken()` | Return the server-assigned 64-bit client token (`0` in legacy mode) | 64-bit token |

## MCU3 Peripherals, Thermal Profiles & Host Hardware E-Stop

The following APIs **do not require motion control ownership** (subject to per-model hardware capabilities — inspectable via `RobotStateClient::GetRobotCapabilities()` — and server policy configuration):

| Method | Description | Return Value |
| :--- | :--- | :--- |
| `int32_t SetLightControl(bool on)` | Headlight switch (MCU3 `0x41`, server ≥ 1.4.0) | `0` / `-9` / `-1` |
| `int32_t SetFanControlMode(const std::string& mode)` | Switch fan policy: `"default"` thermal control vs `"custom"` SDK control (server ≥ 1.4.0) | `0` / `-9` / `-1` |
| `int32_t SetFanDefaultProfile(const std::string& profile)` | Switch `"default"` thermal sub-profile: `"quiet"` / `"balanced"` / `"performance"`, persisted across reboots (server ≥ 1.5.5) | `0` / `-9` / `-1` |
| `int32_t SetFanDuty(int16_t ch1_pct, int16_t ch2_pct)` | Set dual-channel fan duty (`0~100%`, `-1` keeps unchanged; requires `"custom"`; persisted on server ≥ 1.5.5) | `0` / `-10` / `-9` / `-1` |
| `int32_t SetFanPower(bool on)` | Master fan power switch (MCU3 `0x53`; requires `"custom"`) | `0` / `-10` / `-9` / `-1` |
| `int32_t SetLedControlMode(const std::string& mode)` | Switch RGB LED policy: `"default"` system FSM lighting vs `"custom"` SDK color (server ≥ 1.4.0) | `0` / `-9` / `-1` |
| `int32_t SetLedColor(uint8_t r, uint8_t g, uint8_t b, uint16_t period_ms, uint8_t mode)` | Custom RGB lighting: brightness `0~100%`, period `≥ 100 ms`, `mode` `0` solid / `1` blink / `2` breathe (hardware E-Stop or MotorFault forces solid red; persisted on server ≥ 1.5.5) | `0` / `-10` / `-9` / `-1` |
| `int32_t SetRadarPower(bool on)` | LiDAR / radar power switch (MCU3 `0x50`, server ≥ 1.4.0) | `0` / `-9` / `-1` |
| `int32_t ResetImu()` | Trigger hardware IMU reset (MCU3 `0x40`, server ≥ 1.4.0) | `0` / `-9` / `-1` |
| `int32_t ResetMcu()` | Trigger MCU3 software reset (MCU3 `0x01`, high-risk — USB disconnects briefly) | `0` / `-9` / `-1` |
| `int32_t SetHardwareEstop(bool enable, const std::string& source = "sdk")` | Trigger/release host hardware E-Stop (MCU3 `0x45`, server ≥ 1.5.3, bypasses ownership); `source` accepts `"sdk"` / `"web"` / `"joystick"` and populates `McuBoardStatus::estop_source` | `0` / `-9` / `-1` |

## Adaptive External Sensors (RTK / UWB / 4G-GPS)

Requires server ≥ 1.5.0; **does not require motion control ownership**. Returns `-11` when the target sensor is unplugged/offline and `-9` when read-only or disabled by server policy:

| Method | Description |
| :--- | :--- |
| `int32_t SetGnssSource(const std::string& source, std::string* active_source_out = nullptr)` | Switch primary GNSS source: `"rtk"` / `"gps"` / `"auto"` (default `"rtk"`); returns `-11` and keeps active source if target is offline |
| `int32_t SetGpsPower(bool enable, const std::string& sensor_id = "gps")` | Enable/disable standalone 4G-GPS GNSS engine |
| `int32_t SetRtkDiffLink(const std::string& mode, bool save_and_reboot = false, const std::string& sensor_id = "rtk")` | Configure RTK differential link mode (`"nosr"` / `"ntrip"` / `"nosr_ex"` / `"ntrip_ex"`) |
| `int32_t SetRtkNtripConfig(server, port, mountpoint, username, password, save_and_reboot = false, sensor_id = "rtk")` | Configure RTK NTRIP caster parameters |
| `int32_t SetRtk4gEnable(bool enable, bool save_and_reboot = false, const std::string& sensor_id = "rtk")` | Enable/disable the RTK module's integrated 4G modem |
| `int32_t SetRtkMessageRate(const std::string& message, double interval_sec, const std::string& port = "com1", const std::string& sensor_id = "rtk")` | Configure RTK message output interval (max 10 Hz / `interval_sec ≥ 0.1`, `≤ 0` disables; e.g. `"gpgga"` / `"gprmc"` / `"ksxt"` / `"bestposa"`) |
| `int32_t ActivateRtkAccount(const std::string& capabilities = "nosr", const std::string& sensor_id = "rtk")` | Activate RTK differential service account |
| `int32_t SaveRtkConfig(const std::string& sensor_id = "rtk")` / `RebootRtk(...)` | Persist RTK configuration / reboot RTK module |
| `int32_t SendRtkCommand(const std::string& raw_cmd, std::string& response_out, const std::string& sensor_id = "rtk")` | Passthrough a raw `$`-prefixed RTK command (requires server `allow_raw_command=true`) |
| `int32_t SetUwbRanging(bool enable, uint32_t session_id = 0x00001111, const std::string& sensor_id = "uwb")` | Start/stop UWB ranging (requires channel `writable=true`) |
| `int32_t SetUwbSentry(uint8_t cmd, const std::string& sensor_id = "uwb")` | Control UWB living-body sentry mode (`3` reset / `4` enable / `5` disable) |
| `int32_t SetUwbStartMode(uint8_t mode, ...)` / `SetUwbPositionOutput(uint8_t mode, ...)` | Set UWB start mode (`1~4`) / position frame format (`0xC5` / `0xC8`) |
| `int32_t SwitchUwbTarget(uint8_t device_type, uint8_t priority, const std::string& ble_name, const std::string& ble_addr, ...)` | Switch UWB bound target device (`0`=Ubot, `1`=Wbot, `2`=Vbot) |
| `int32_t SetUwbOffsets(float angle_offset_deg, int32_t distance_offset_cm, ...)` | Set UWB angle (`-180~180°`, `NaN` unchanged) and distance (`cm`, negative unchanged) calibration offsets |
| `int32_t RebootUwb(const std::string& sensor_id = "uwb")` | Reboot the UWB module |
| `int32_t ControlExternalSensor(sensor_id, action, params_json, response_out)` | Generic extensible external-sensor downlink control entry |

## System Fault Clearing

| Method | Description | Return Value |
| :--- | :--- | :--- |
| `int32_t ClearSystemFault(const std::string& item_id = "", std::string* response_out = nullptr)` | Clear recoverable or latched system faults (server ≥ 1.5.2); pass `""` to clear all clearable faults | `0` success; `-12` non-clearable (physical hazard/hardware reset required); `-11` FSM not ready; `-1` failed |

## Advanced Heartbeat Controls (Optional)

| Method | Description |
| :--- | :--- |
| `int32_t Heartbeat()` | Send a single `ClientHeartbeat` RPC (auto-re-registers & retries once on `-7`); returns `0` on success |
| `void StartAutoHeartbeat(uint32_t interval_ms = 3000)` | Override or restart the built-in background heartbeat period (`500~30000` ms) |
| `void StopAutoHeartbeat()` | Stop the built-in background heartbeat thread (thread-safe & idempotent) |
| `bool IsAutoHeartbeatRunning() const` | Check whether the background heartbeat thread is running |

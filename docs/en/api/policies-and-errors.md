# Models, Policies & Error Codes

## Supported Robot Models

| Model | C++ Namespace | Header Path | Notes |
| :--- | :--- | :--- | :--- |
| **C1** | `galileo::robot::c1` | `galileo/robot/c1/...` | Alias of E1 implementation |
| **C1W** | `galileo::robot::c1w` | `galileo/robot/c1w/...` | Wheeled-legged; alias of E1 |
| **E1** | `galileo::robot::e1` | `galileo/robot/e1/...` | Base implementation |
| **E1W** | `galileo::robot::e1w` | `galileo/robot/e1w/...` | Wheeled-legged; alias of E1 |
| **X1W** | `galileo::robot::x1w` | `galileo/robot/x1w/...` | Wheeled-legged; alias of E1 |

## Policy Name / Numeric Code Reference

- Send policy: `SportClient::SetRobotPolicy("<policy_name>")`
- Query active policy code: `RobotStateClient::GetRobotPolicyStatus()`
- For fall recovery, the dedicated `SportClient::Recovery()` method is recommended.

| Action | Policy Name | C1 | C1W | E1 | E1W | X1W |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: |
| Default | `default` | | | `10000/10001` | | |
| Stand | `stand` | | `10010/10011` | | `10010/10011` | |
| High speed | `fast` | | | `10020/10021` | | |
| High platform | `high_platform` | | | `10030/10031` | | |
| Fall recovery | `recovery` | | | `10040/10041` | | |
| Jump | `jump` | | | `10050/10051/10052` | | |
| Crawl | `crawl` | | `10060/10061` | | `10060/10061` | |
| Retract legs | `retract` | `10070/10071` | | `10070/10071` | | |
| Step in place | `step` | `10080/10081` | | `10080/10081` | | |
| Baffle | `baffle` | `10090/10091` | | `10090/10091` | | |
| Greeting bow | `greeting` | | | `10100/10101/10102` | | |
| Wave | `wave` | | | `10110/10111/10112` | | |
| Finger heart | `heart` | | | `10120/10121/10122` | | |
| Side flip | `side_flip` | | | `10130/10131/10132` | | |
| Handstand | `handstand` | | `10140/10141` | | `10140/10141` | `10140/10141` |
| E1W mode | `e1w` | | | | `10150/10151` | |
| Caster wheels | `caster` | | | | | `10160/10161` |
| Continuous flip | `continuous_flip` | | | | | `10170/10171` |
| Front-back | `front_back` | | | | | `10180/10181` |
| Bicycle | `bicycle` | | | | | `10190/10191` |
| Fire wheel | `fire_wheel` | | | | | `10200/10201` |
| Quarter arc | `quarter_arc` | | | | | `10210/10211` |

## Error Code Reference

| Code | Meaning | Recommended Handling |
| :---: | :--- | :--- |
| **`0`** | Success | Continue normally |
| **`-1`** | Network / RPC timeout or unsupported by legacy server | Check network reachability, server process, or `GetServerVersion()` |
| **`-2`** | Robot is not in SDK control mode | Call `SetRobotControlMode("GalileoClientSdkControl")` first |
| **`-3`** | Empty action / policy parameter | Verify the action or policy string |
| **`-4`** | Safety protection triggered or invalid state transition | Check system error code and current robot posture |
| **`-5`** | Control ownership is held by another SDK client | Inspect current owner via `GetControlIdentity()`; call `ForceSetControlMode()` to preempt if appropriate |
| **`-6`** | Caller is not the current owner (including after a server restart back to joystick mode) | Re-acquire ownership via `SetRobotControlMode("GalileoClientSdkControl")` |
| **`-7`** | Invalid / unregistered token (e.g. server restarted) | **Automatically re-registered and retried once by the SDK**; only surfaced if the server is still booting — retry shortly |
| **`-8`** | Physical gamepad override lock active (physical priority) | Release via gamepad handover button, or call `ReleaseGamepadOverride(reason)` for headless remote recovery before taking control |
| **`-9`** | Disabled by server config, read-only channel, unsupported hardware capability, or MCU3 not ready | Query `GetRobotCapabilities()` (`supported && allowed`) before calling |
| **`-10`** | Peripheral is not in `"custom"` policy mode | Call `SetFanControlMode("custom")` or `SetLedControlMode("custom")` first |
| **`-11`** | External sensor not present / offline, or system FSM not ready | Check `device_present` / `GetExternalSensors()` before issuing control |
| **`-12`** | Fault is not clearable (active physical hazard or hardware reset required) | Resolve the physical E-Stop / hardware fault first or power-cycle the robot |

## Release Notes

| SDK Version | Release Date | Major Changes |
| :--- | :--- | :--- |
| **v1.6.5** | 2026-12-16 | Added default fan thermal sub-profiles `SetFanDefaultProfile("quiet"\|"balanced"\|"performance")` and `GetFanDefaultProfile()`; extended `McuBoardStatus` with thermal mode, SoC temperature, and per-zone dominant heat sources; supports power-cycle persistence for fan profiles, custom fan duty, and custom RGB LED on server ≥ 1.5.5 |
| **v1.6.4** | 2026-12-15 | Added per-joint motor & driver over-temperature diagnostics `GetJointOverTempStatus()` (`JointOverTempStatus` / `OverTempJointInfo`) with exact joint index, name, temperature, and threshold (server ≥ 1.5.4 with fallback) |
| **v1.6.3** | 2026-12-15 | Added host hardware E-Stop API `SetHardwareEstop(enable, source)` (MCU3 `0x45`, bypasses motion ownership) and `McuBoardStatus` fields `host_estop_active`, `physical_estop_active`, and `estop_source` (server ≥ 1.5.3) |
| **v1.6.2** | 2026-12-15 | Added system FSM health query `GetSystemStatusJson()` and fault clearing `ClearSystemFault(item_id)`; added error code `-12` (server ≥ 1.5.2) |
| **v1.6.1** | 2026-12-14 | Added dynamic capability discovery `GetRobotCapabilities()` / `GetRobotCapabilitiesJson()` and `McuBoardStatus::cap_*` hardware capability flags (server ≥ 1.5.1 with fallback) |
| **v1.6.0** | 2026-12-14 | **[Breaking Change]** Re-architected adaptive external sensors (RTK / UWB / 4G-GPS): removed legacy `GetRobotGgaData()` / `GetRobotRmcData()` / `GpsStatusData` and Android `RobotGgaData` / `RobotRmcData`; added `GetRobotGnssData()` / `GetRobotRtkData()` / `GetRobotGpsData()` / `GetRobotGnssSystemData()` / `GetRobotUwbData()` / `GetExternalSensors()` and full downlink controls; added Android `getRobotGnssData()` (`RobotGnssData`); added error code `-11`; cleaned up 11 unused legacy LCM headers (server ≥ 1.5.0) |
| **v1.5.0** | 2026-12-12 | Added MCU3 board status query `GetMcuBoardStatus(refresh)` and peripheral controls (headlight, dual-channel fan policy/duty/power, RGB LED policy/color, radar power, IMU/MCU reset); added error codes `-9` and `-10` (server ≥ 1.4.0) |
| **v1.4.6** | 2026-12-10 | Initial public release: C1 / C1W / E1 / E1W / X1W across C++, ROS 2, and Android; motion control, multi-client token arbitration, role isolation, built-in 3s auto-heartbeat & `-7` reconnect, 100 Hz / 1 kHz telemetry, and bilingual online API docs |

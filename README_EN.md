# Galileo Motion SDK

[简体中文](README.md) | [📖 Online API Docs (EN)](https://galileoroboticshq.github.io/galileo-motion-sdk/en/) | [📖 在线 API 文档 (中文)](https://galileoroboticshq.github.io/galileo-motion-sdk/)

## 1. Repository Overview
Official high-level motion control and state telemetry SDK (**C++ / ROS 2 / Android**) for Galileo quadruped and wheeled-legged robots.

## 2. Features
- Real-time robot motion control (velocity streaming, posture actions, and policy switching)
- Multi-client token arbitration, physical gamepad priority lock, role isolation, and built-in 3s auto-heartbeat recovery
- 100 Hz / 1 kHz telemetry subscriptions (battery, joint temperatures & per-joint over-temp diagnostics, joint states, IMU, joystick)
- Adaptive external positioning/sensing (RTK / UWB / standalone 4G-GPS plug-and-play detection, source switching, and downlink configuration)
- MCU3 peripheral control (headlight, quiet/balanced/performance & custom fan control, RGB LED, radar power, host hardware E-Stop) plus dynamic capability & system FSM health queries
- Cross-platform native support for Linux (`x86_64` / `aarch64`) C++, ROS 2 Humble, and Android (`arm64-v8a` / `x86_64`)

## 3. Directory Structure
```
.
├── include/           # Public C++ headers and LCM telemetry types
├── lib/               # Prebuilt shared libraries (x86_64 / aarch64 / Android)
├── thirdparty/        # Bundled communication libraries & headers (HermesMM / ZMQ / LCM)
├── examples/          # Native C++ and ROS 2 bridge examples
├── android/           # Android JNI bridge, Java SDK, and Demo App
├── docs/              # Bilingual VitePress API documentation site
├── script/build/      # Linux & Android build scripts
├── CMakeLists.txt     # CMake build configuration
├── LICENSE            # MIT License
├── README.md          # Chinese README
└── README_EN.md       # English README
```

## 4. Requirements
- OS: Linux (Ubuntu 22.04), supports aarch64 / x86_64
- Compiler: GCC 13.1
- Build tool: CMake 3.31.7

## 5. Installation
```bash
# Build from source
./script/build/release.build.sh

# A tarball will appear in the output directory
tar -zxvf galileo_sdk_x.x.x.tar.gz

# Run the program (E1 as an example)
./galileo_sdk/launch/galileo_e1_sdk.launch.sh

# Run the program (C1 as an example)
./galileo_sdk/launch/galileo_c1_sdk.launch.sh
```

### Android Build & Demo App Installation

Prerequisites: Android NDK r27+ (`ANDROID_NDK`), Gradle 7.6+ (`GRADLE_BIN`), Android SDK (API 33), and `adb`. Enable **Developer options → USB debugging** on the Android device and ensure it is on the same subnet as the robot.

```bash
# 1. Build JNI bridge, AAR, and Demo APK (arm64-v8a for real devices, x86_64 for emulators)
./script/build/build_android.sh arm64-v8a
# Outputs:
#   android/galileo-robot-sdk/build/outputs/aar/
#   android/demo-app/build/outputs/apk/debug/demo-app-debug.apk

# 2. Install and launch the Demo App (-r keeps existing app data)
adb install -r android/demo-app/build/outputs/apk/debug/demo-app-debug.apk
adb shell am start -n com.galileo.robot.sdk.demo/.MainActivity

# (Optional) Uninstall
adb uninstall com.galileo.robot.sdk.demo
```

Notes:
- The phone must be on the same network segment as the robot; enter the robot's IP in the app to connect (the YAML config is generated automatically by the SDK).
- Use `adb logcat` to inspect Java-layer and JNI logs.

## 6. API Documentation
- 📖 **Interactive API Documentation Site (English / Chinese, full-text search)**: https://galileoroboticshq.github.io/galileo-motion-sdk/en/
- Source headers: [sport_client.hpp](include/galileo/robot/e1/sport/sport_client.hpp), [robot_state_client.hpp](include/galileo/robot/e1/robot_state/robot_state_client.hpp), [client_token.hpp](include/galileo/robot/client/client_token.hpp), [android/galileo-robot-sdk](android/galileo-robot-sdk/src/main/java/com/galileo/robot/sdk/).

### 6.1 Supported Models
| Model | C++ Namespace | Header Path | Notes |
| :--- | :--- | :--- | :--- |
| C1  | `galileo::robot::c1`  | `galileo/robot/c1/sport/sport_client.hpp` etc.  | Reuses the e1 implementation |
| C1W | `galileo::robot::c1w` | `galileo/robot/c1w/sport/sport_client.hpp` etc. | Reuses the e1 implementation |
| E1  | `galileo::robot::e1`  | `galileo/robot/e1/sport/sport_client.hpp` etc.  | Base implementation |
| E1W | `galileo::robot::e1w` | `galileo/robot/e1w/sport/sport_client.hpp` etc. | Reuses the e1 implementation |
| X1W | `galileo::robot::x1w` | `galileo/robot/x1w/sport/sport_client.hpp` etc. | Reuses the e1 implementation |

`c1`/`c1w`/`e1w`/`x1w` are all aliases of the `e1` interfaces; the five model families expose exactly the same interfaces and share the same examples (in example source code, simply replace `galileo/robot/c1/...` with the corresponding model's path). `SportClient` (motion control) is used together with `RobotStateClient` (state query).

### 6.2 Motion Control Interfaces (SportClient)
| Interface | Description |
| :--- | :--- |
| `int32_t StandUp();` | Stand up |
| `int32_t StandDown();` | Lie down (crouch) |
| `int32_t StopMove();` | Stop moving (sends a zero-velocity command) |
| `int32_t Move(PathPoint movePoint);` | Velocity control (x: forward, y: lateral, yaw: rotation); recommended to send continuously at about 10 Hz |
| `int32_t Passive();` | Passive / emergency stop (joints go slack) |
| `int32_t RealtimeMotionControl();` | Enter real-time motion control |
| `int32_t Recovery();` | **Fall recovery** (same level as `Passive()`/`StandUp()`) |
| `int32_t SetRobotPolicy(const std::string& policy);` | Send down a motion policy; see the table in 6.3 for valid `policy` values |
| `int32_t SetRobotAction(const std::string& action);` | Action passthrough (via the `mc_desired_group` channel, fully independent of `SetRobotPolicy`); e.g. `passive` / `joint_default` / `joint_down` / `rl_control` / `rl_control_recovery` |

Return codes: `0` success; `-2` control ownership does not belong to the SDK user; `-3` control action is empty; `-4` safety protection triggered; other negative values on failure.

### 6.3 Policy Name / Numeric Code Reference Table
- Policy names are sent via `SportClient::SetRobotPolicy(<policy name>)`;
- Numeric codes are queried via `RobotStateClient::GetRobotPolicyStatus()`, which returns the numeric code corresponding to the current policy;
- Policies not listed for a given model in the table are rejected by the robot side;
- For fall recovery, besides `SetRobotPolicy("recovery")`, a dedicated interface `SportClient::Recovery()` is also provided (recommended).

```cpp
sport.SetRobotPolicy("fast");             // Send the "fast" policy; see the table below for values
int code = state.GetRobotPolicyStatus();  // Query the numeric code of the current policy
```

| Action | Policy Name | C1 | C1W | E1 | E1W | X1W |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: |
| Default | `default` | | | 10000/10001 | | |
| Stand | `stand` | | 10010/10011 | | 10010/10011 | |
| High speed | `fast` | | | 10020/10021 | | |
| High platform | `high_platform` | | | 10030/10031 | | |
| Fall recovery | `recovery` | | | 10040/10041 | | |
| Jump | `jump` | | | 10050/10051/10052 | | |
| Crawl | `crawl` | | 10060/10061 | | 10060/10061 | |
| Retract legs | `retract` | 10070/10071 | | 10070/10071 | | |
| Step in place | `step` | 10080/10081 | | 10080/10081 | | |
| Baffle (fender) | `baffle` | 10090/10091 | | 10090/10091 | | |
| New Year greeting bow | `greeting` | | | 10100/10101/10102 | | |
| Wave | `wave` | | | 10110/10111/10112 | | |
| Finger heart | `heart` | | | 10120/10121/10122 | | |
| Side flip | `side_flip` | | 10130/10131/10132 | | | |
| Handstand upright | `handstand` | | 10140/10141 | | 10140/10141 | 10140/10141 |
| E1W mode | `e1w` | | | | 10150/10151 | |
| Caster wheels | `caster` | | | | | 10160/10161 |
| Continuous flip | `continuous_flip` | | | | | 10170/10171 |
| Front-back | `front_back` | | | | | 10180/10181 |
| Bicycle | `bicycle` | | | | | 10190/10191 |
| Fire wheel | `fire_wheel` | | | | | 10200/10201 |
| Quarter arc | `quarter_arc` | | | | | 10210/10211 |

> The numeric codes are the values `GetRobotPolicyStatus()` may return for that policy; the exact semantics of each state are defined by the motion-control side documentation.

### 6.4 State Query Interfaces (RobotStateClient)
| Interface | Description |
| :--- | :--- |
| `std::string GetSdkVersion();` | The SDK's own version (e.g. `"1.6.5"`) |
| `std::string GetServerVersion();` | Robot server-side version, used for version compatibility checks |
| `lcm_types::UserCommandScaleData GetUserCommandScale();` | Motion-control velocity scaling factor (1 kHz passthrough from the server) |
| `lcm_types::JointStateData GetJointState();` | Joint state: position/velocity/torque (1 kHz passthrough from the server) |
| `lcm_types::ImuData GetImuData();` | IMU: acceleration/angular velocity/quaternion (1 kHz passthrough from the server) |
| `lcm_types::UserCommandData GetJoystickValue();` | Post-processed joystick velocity: x/y/yaw (broadcast by the server at 100 Hz) |
| `RobotGnssData GetRobotGnssData();` | Primary GNSS fix (RTK-first by default, switchable, with adaptive plug-and-play detection; server ≥ 1.5.0) |
| `RobotGnssData GetRobotRtkData();` / `GetRobotGpsData();` | Dedicated RTK channel / standalone 4G-GPS channel data (server ≥ 1.5.0) |
| `RobotGnssSystemData GetRobotGnssSystemData();` | Full GNSS system snapshot (`active_source` / `preferred_source` / `active` / `rtk` / `gps`) |
| `RobotUwbData GetRobotUwbData();` | UWB ranging / AOA positioning and living-body radar status (server ≥ 1.5.0) |
| `ExternalSensorInventory GetExternalSensors();` | RPC inventory of configured external sensors (presence state, vendor, model, firmware, writability; server ≥ 1.5.0) |
| `McuBoardStatus GetMcuBoardStatus(bool refresh = false);` | MCU3 board status, dual-channel fan duty & thermal profile, RGB LED, hardware E-Stop source, and capability flags (server ≥ 1.4.0) |
| `std::string GetFanDefaultProfile();` | Active default fan thermal profile: `"quiet"` / `"balanced"` / `"performance"` (server ≥ 1.5.5) |
| `RobotCapabilities GetRobotCapabilities();` / `GetRobotCapabilitiesJson();` | Dynamic per-model hardware capabilities, policy permissions, and external sensor inventory (server ≥ 1.5.1 with fallback) |
| `std::string GetSystemStatusJson();` | Full system FSM lifecycle stage, safety flags, subsystem online status, and active faults JSON (server ≥ 1.5.2) |
| `JointOverTempStatus GetJointOverTempStatus();` | Per-joint motor & driver over-temperature diagnostics (index, name, temp, threshold; server ≥ 1.5.4) |

Data for the three 1 kHz interfaces above is subscribed by the robot server from the motion-control side and passed through as-is (topics `sdk_status_user_command_scale` / `sdk_status_joint_state` / `sdk_status_imu`); the getters return a **snapshot of the latest frame**, or a default-constructed value when the server has not started broadcasting yet (non-blocking).

`GetJoystickValue()` returns the **post-processed joystick velocity** (after scaling/dead zone/low-pass/clipping — the same value that is sent to motion control); it is broadcast by the server's joystick node at 100 Hz on `sdk_status_joystick`. Broadcasting stops when the joystick goes offline, and the getter keeps the last-frame snapshot. The Java counterpart is `RobotStateClient.getJoystickValue()` (returns a `JoystickValue` model).

**Performance note (mobile / Wi-Fi)**: the three 1 kHz topics `sdk_status_joint_state` / `sdk_status_imu` / `sdk_status_user_command_scale` together produce roughly **2 MB/s of downstream traffic**. Keep them disabled on Wi-Fi/mobile devices unless required to prevent downstream traffic from queuing uplink commands and RPCs:

- **Java**: `GalileoRobotConfig.builder().subscribeHighRateData(false)` (**false by default**) — keep it off when `getJointState()/getImuData()/getUserCommandScale()` are not used, and enable it explicitly when needed
- **C++**: `RobotStateClient::Init()` subscribes by default (example behavior unchanged); on mobile, use `Init(false)` to disable it. Once disabled, the corresponding getters always return default values (all zeros) and never block

`GetServerVersion()` issues one RPC query to the server; **it returns an empty string if the query fails or the connected server is an older version that does not provide this interface** (old servers reply with a "has no method named" error packet, which the SDK recognizes internally). Callers can use this for compatibility fallback:

```cpp
std::string server_version = state.GetServerVersion();
if (server_version.empty()) {
    // Legacy server, or query failed; treat the supported interface set accordingly
} else {
    // Branch on server_version to decide available interfaces/policies
}
```

### 6.5 Multi-Client Control Arbitration

When multiple `galileo-motion-sdk` client instances connect to the same robot simultaneously, **exclusive arbitration with server-assigned tokens** ensures commands never collide:

- **Identity**: when a process calls a control interface for the first time, the SDK automatically requests a unique token from the server via `RegisterClient` (assigned by the server, unique by construction; old tokens become invalid after a server restart). Transparent to users; all Clients within the same process share one identity.
- **Exclusivity**: `SetRobotControlMode("GalileoClientSdkControl")` requests control ownership — binds when free, renews when already yours, returns `false` when held by another client (server error code **-5**).
- **Filtering**: velocity commands/control RPCs from anyone other than the owner are dropped/rejected by the server (error code **-6**); velocity commands use the token-carrying `sdk_control_user_command_v2` topic.
- **Release**: if the owner has no control activity for 10 s, a watchdog releases ownership automatically; you can also explicitly release ownership at any time via `ReleaseControl()`.
- **E-stop exception**: `Passive()` remains callable by any client (safety first).
- **Forced takeover**: `ForceSetControlMode()` bypasses `-5` and seizes control directly (audited in server logs), intended for explicit preemption between multiple clients.
- **Ownership check**: `IsControlMine()` queries in real time whether this process currently owns control.
- **Compatibility**: automatically falls back to legacy mode when connected to older tokenless servers.

```cpp
// Typical usage (matches the C++ examples):
auto& state = ...;  // RobotStateClient
auto& sport = ...;  // SportClient
if (!state.SetRobotControlMode("GalileoClientSdkControl")) {
    // -5: control is held by another client; optionally call ForceSetControlMode() to take over
}
if (state.IsControlMine()) {
    sport.Move({0.2, 0, 0});   // only the owner's commands take effect
}
```

| New server RPC | Semantics | request / response |
|---|---|---|
| `RegisterClient` | Assigns a client token | client description (`galileo-sdk\|<role>`) → decimal token string |
| `ForceSetControlMode` | Forcefully seizes SDK control | `token\|mode` → `0`/`-7`/`-8` |
| `IsControlOwner` | Queries the owner identity | `token` → `0`/`-1`/`-7` |
| `ClientHeartbeat` | Refreshes active window & owner 10s watchdog | `token\|` → `0`/`-7` |
| `ReleaseControl` | Explicitly & safely releases SDK control ownership | `token\|` → `0`/`-6`/`-7` |
| `ReleaseGamepadOverride` | Explicitly clears physical gamepad lock | `token\|reason` → `0`/`-7` |

> See **Section 6.7** below for the complete error-code table and integration examples.

### 6.6 Client Roles and Gamepad-Directed Handover

In the latest architecture both SLAM and APP are SDK clients. The SDK can report a client role at registration, and the gamepad can hand control directly to the matching client:

> **⚠️ Important Notice for Third-Party Integrations**
>
> - **`galileo-app`** and **`galileo-slam`** are **reserved exclusively for Galileo official App and SLAM**. The server binds these roles to physical gamepad handover (`UP+Y` / `RB+A`) and same-role arbitration.
> - **Third-party applications MUST NOT use `galileo-app` or `galileo-slam`.** Always assign your own unique custom role name (e.g. `"thirdparty-nav"`, `"partner-app"`) before calling `Init()` so you never interfere with or accidentally trigger handover against Galileo's official App/SLAM.

- **Setting a role**: must be called before `Init()` / the first control call (process-wide; shared by all Clients in the process):

```cpp
// Official Galileo internal clients only:
// RobotStateClient::SetClientRole(RobotStateClient::kRoleSlam);  // Galileo official SLAM only
// RobotStateClient::SetClientRole(RobotStateClient::kRoleApp);   // Galileo official App only

// Third-party integrations MUST use a distinct custom role:
RobotStateClient::SetClientRole("thirdparty-nav");
```

```java
// Third-party Android apps MUST use a custom role (do NOT reuse ROLE_APP / ROLE_SLAM)
GalileoRobotConfig.builder().clientRole("thirdparty-app")...
```

- **Server-restart auto-reconnection & built-in keepalive**:
  - When `GalileoMonitorManager` restarts, old tokens return `-7`. The SDK automatically re-registers with the original role via `RegisterClient` and retries the RPC transparently without restarting the client process (re-acquire control via `SetRobotControlMode` / `ForceSetControlMode` if needed after restart).
  - **Built-in 3s auto-heartbeat across all platforms (zero user calls)**: constructing `SportClient` (C++ / ROS2) or calling `GalileoRobot.create()` (Android) automatically starts the 3s background heartbeat thread (automatically stopped on destruction / `close()`). No manual heartbeat timer or 100ms zero-velocity loop is needed (`StartAutoHeartbeat(ms)` / `StopAutoHeartbeat()` remain available for advanced overrides). Call `ReleaseControl()` to release control ownership explicitly.

- **Registration**: `RegisterClient` reports `galileo-sdk|<role>`. Without a role the legacy `galileo-sdk` string is sent, so behavior is identical to older SDKs. Clients that declare a role register eagerly in `Init()`.
- **Gamepad**: `RB+A` hands control to the `galileo-slam` client; `UP+Y` (G20 `H+R2`, formerly the network-app key) now triggers `GalileoApp` and hands control to the `galileo-app` client; `RB+B` takes over for the gamepad. The legacy `GalileoNetworkAppControl` action is removed (no longer compatible with the old network-app button).
- **Physical priority**: while the gamepad is driving (`GalileoJoystickControl`), client `SetRobotControlMode` / `ForceSetControlMode` return **`-8`**. It is released by:
  - gamepad `RB+A` (`TopLeft+R1` on G20) handing control to `galileo-slam`, or `UP+Y` (`H+R2`) handing to `galileo-app`;
  - the gamepad staying offline for more than 2 s (automatic release, prevents a permanent lockout without a gamepad);
  - `SportClient::ReleaseGamepadOverride(reason)` for remote/no-gamepad recovery (requires server ≥ 1.3.1; releases the lock only, then call `ForceSetControlMode()`);
  - pressing the takeover combo again while already in joystick mode does **not** re-arm the lock; it only prints a handback hint.
- **Multiple clients with the same role**: the current owner is kept if its role matches; otherwise the most recently registered/active client of that role is selected; other clients get `-5`. `ForceSetControlMode` is allowed after handover.
- **Identity query**: `GetControlIdentity()` returns `"mode|role"`, e.g. `"GalileoClientSdkControl|galileo-slam"`; older servers return an empty string.

### 6.7 Heartbeat Keepalive, Auto-Reconnection & Error Code Reference

#### Core Mechanisms
1. **10s Watchdog Keepalive While Idle (no more 100ms `move(0,0,0)` loop)**: The server decouples the **10s communication watchdog** from the **1s velocity safety timeout**. Stopping velocity commands automatically zeroes chassis velocity after `1s` without releasing ownership or raising an offline fault; periodic `3s` heartbeats keep ownership alive indefinitely.
2. **120s Active Window While Idle/Non-Controlling**: Background `3s` heartbeats keep `last_seen` fresh even when not driving, allowing gamepad handover (`UP+Y` / `RB+A`) to target live clients.
3. **Automatic Re-Registration on Server Restart (`-7`)**: If `GalileoMonitorManager` restarts, old tokens return `-7`. The SDK automatically calls `RegisterClient` with the original role and retries the RPC without restarting the client process (re-acquire control mode after restart if needed).
4. **Thread-Safe ZMQ RPC Serialization**: All SDK RPCs are serialized internally via `ClientToken::CallRpc()`, making concurrent calls from the auto-heartbeat thread and application threads safe.

#### Android / App Integration (3s auto-heartbeat enabled by default)

```java
GalileoRobotConfig config = GalileoRobotConfig.builder()
        .robotIp("192.168.144.130")
        // Official App uses RobotStateClient.ROLE_APP;
        // Third-party apps MUST use a custom role (e.g. "partner-app"), NOT ROLE_APP / ROLE_SLAM
        .clientRole("partner-app")
        .build(); // autoHeartbeat=true, heartbeatIntervalMs=3000 by default

GalileoRobot robot = GalileoRobot.create(context, config);

if (robot.getStateClient().enterSdkControl()) {
    robot.getSportClient().standUp();
}

// Explicitly release control when finished (idempotent, never disturbs other owners)
robot.getSportClient().releaseControl();
// Automatically stops background heartbeat thread and cleans up
robot.close();
```

#### C++ / ROS2 Integration

```cpp
// Set a unique custom role before Init() (third-party clients MUST NOT reuse kRoleApp / kRoleSlam)
galileo::robot::e1::RobotStateClient::SetClientRole("thirdparty-ctrl");

galileo::robot::e1::RobotStateClient robot_state(service_client, core);
galileo::robot::e1::SportClient robot_control(service_client, core);
robot_state.Init();

// Note: SportClient automatically runs a built-in 3s background heartbeat (stopped on destruction)
// — no manual StartAutoHeartbeat() or Heartbeat() call is required!

if (robot_state.SetRobotControlMode("GalileoClientSdkControl")) {
    robot_control.StandUp();
    robot_control.RealtimeMotionControl();
}

robot_control.ReleaseControl();
```

#### Error Code Reference

| Code | Meaning | Recommended Handling |
|---|---|---|
| `0` | Success | Proceed normally |
| `-5` | Control held by another SDK client | Show current owner via `GetControlIdentity()`; call `ForceSetControlMode()` to take over if needed |
| `-6` | Caller is not the current owner (including after server restart back to joystick mode) | Re-acquire via `SetRobotControlMode("GalileoClientSdkControl")` |
| `-7` | Invalid / unregistered token (e.g. server restarted) | **Auto re-registered & retried once by SDK**; only surfaced if server is still booting—retry shortly |
| `-8` | Physical gamepad override active (physical priority) | Hand back via gamepad button, or call `ReleaseGamepadOverride(reason)` for remote recovery before taking control |
| `-1` | Network/RPC timeout or unsupported by older server | Check network connectivity, server status, or server version |
| `-2` / `-3` / `-4` | Invalid parameter or unsupported state | Original server action/mode error semantics; verify requested action or policy |
| `-9` | Disabled by server config, read-only channel, unsupported hardware capability, or MCU3 not ready | Query `GetRobotCapabilities()` (`supported && allowed`) before calling |
| `-10` | Peripheral is not in `"custom"` policy mode | Call `SetFanControlMode("custom")` or `SetLedControlMode("custom")` first |
| `-11` | External sensor not present / offline, or system FSM not ready | Check `device_present` / `GetExternalSensors()` before issuing control |
| `-12` | Fault is not clearable (active physical hazard or hardware reset required) | Resolve the physical E-Stop / hardware fault first or power-cycle the robot |

### 6.8 MCU3 Peripherals, Thermal Profiles & Host Hardware E-Stop

The following `SportClient` APIs **do not require motion control ownership** (subject to per-model hardware capabilities and server policy configuration):

| Method (`SportClient`) | Description | Server |
| :--- | :--- | :---: |
| `SetLightControl(bool on)` | Headlight switch (MCU3 `0x41`) | ≥ 1.4.0 |
| `SetFanControlMode("default" \| "custom")` | Switch fan policy between `"default"` thermal controller and `"custom"` SDK control | ≥ 1.4.0 |
| `SetFanDefaultProfile("quiet" \| "balanced" \| "performance")` | Switch `"default"` thermal sub-profile (persisted across reboots) | ≥ 1.5.5 |
| `SetFanDuty(int16_t ch1_pct, int16_t ch2_pct)` | Set dual-channel fan duty (`0~100%`, `-1` keeps unchanged; requires `"custom"`; persisted on server ≥ 1.5.5) | ≥ 1.4.0 |
| `SetFanPower(bool on)` | Master fan power switch (requires `"custom"`) | ≥ 1.4.0 |
| `SetLedControlMode("default" \| "custom")` | Switch RGB LED policy between `"default"` FSM lighting and `"custom"` SDK color | ≥ 1.4.0 |
| `SetLedColor(r, g, b, period_ms, mode)` | Set RGB brightness (`0~100`), period (`≥ 100 ms`), and mode (`0` solid / `1` blink / `2` breathe; persisted on server ≥ 1.5.5) | ≥ 1.4.0 |
| `SetRadarPower(bool on)` | LiDAR / radar power switch (MCU3 `0x50`) | ≥ 1.4.0 |
| `ResetImu()` / `ResetMcu()` | Hardware IMU reset / MCU3 software reset (high-risk; USB disconnects briefly) | ≥ 1.4.0 |
| `SetHardwareEstop(bool enable, const std::string& source = "sdk")` | Trigger/release host hardware E-Stop (MCU3 `0x45`); `source` accepts `"sdk"` / `"web"` / `"joystick"` and updates `McuBoardStatus::estop_source` | ≥ 1.5.3 |

### 6.9 Adaptive External Sensors (RTK / UWB / 4G-GPS)

> **v1.6.0 Migration Note**: Legacy `GetRobotGgaData()` / `GetRobotRmcData()` (and Android `RobotGgaData` / `RobotRmcData`) have been removed and replaced by unified `RobotGnssData` / `RobotUwbData` with adaptive plug-and-play detection. When a sensor is unplugged or times out, `device_present == 0` and `device_state == 0 (NOT_PRESENT)`.

- **Telemetry (`RobotStateClient`)**: `GetRobotGnssData()` (active primary GNSS, RTK-first by default), `GetRobotRtkData()`, `GetRobotGpsData()`, `GetRobotGnssSystemData()`, `GetRobotUwbData()`, `GetExternalSensors()`; Android provides `RobotStateClient.getRobotGnssData()`.
- **Downlink Controls (`SportClient`, no motion ownership required)**:
  - GNSS source & standalone GPS: `SetGnssSource("rtk"|"gps"|"auto")` (returns `-11` and keeps active source if target is offline), `SetGpsPower(enable)`;
  - RTK configuration: `SetRtkDiffLink(mode, save_and_reboot)`, `SetRtkNtripConfig(...)`, `SetRtk4gEnable(...)`, `SetRtkMessageRate(msg, interval_sec, port)` (max 10 Hz / `≥ 0.1 s`), `ActivateRtkAccount(...)`, `SaveRtkConfig()`, `RebootRtk()`, `SendRtkCommand(raw_cmd, resp)`;
  - UWB configuration: `SetUwbRanging(enable, session_id)`, `SetUwbSentry(cmd)`, `SetUwbStartMode(mode)`, `SetUwbPositionOutput(mode)`, `SwitchUwbTarget(...)`, `SetUwbOffsets(angle_deg, dist_cm)`, `RebootUwb()`;
  - Generic extensible entry: `ControlExternalSensor(sensor_id, action, params_json, response_out)`.

### 6.10 Dynamic Capabilities, System FSM Health & Joint Over-Temp Diagnostics

- **Dynamic Capabilities (≥ 1.5.1)**: Call `GetRobotCapabilities()` or `GetRobotCapabilitiesJson()` to query the robot model, per-peripheral `supported`/`allowed` flags, and configured external sensor inventory for adaptive upper-layer UIs and applications.
- **System FSM & Fault Clearing (≥ 1.5.2)**: Call `GetSystemStatusJson()` to inspect lifecycle state (`booting`/`ready`/`degraded`/`fault`/`estop`), hardware safety flags, subsystem connectivity, and active faults; clear recoverable/latched faults via `SportClient::ClearSystemFault(item_id)` (`""` clears all clearable faults).
- **Per-Joint Over-Temperature Diagnostics (≥ 1.5.4)**: Call `GetJointOverTempStatus()` to retrieve joint names, peak temperatures, and exact lists of over-temperature motors (`overtemp_motors`) and driver boards (`overtemp_drivers`).

## 7. Examples
See the [examples/](examples/) directory for more usage examples.
Note: before use, check the target IP in the configuration file (yaml) and modify it accordingly.

### E1 Example Variants
- `examples/e1/normal`: native SDK control example; queries state and performs motion control directly via the SDK.
- `examples/e1/ros2`: ROS2 bridge example; subscribes to `geometry_msgs/msg/Twist` messages and forwards them to the chassis control interface.

### C1 Example Variants
- `examples/c1/normal`: native SDK control example; interfaces are identical to `e1`, directly queries state and performs motion control.
- `examples/c1/ros2`: ROS2 bridge example; bridging capability is identical to `e1`, subscribes to `geometry_msgs/msg/Twist` messages and forwards them to the chassis control interface.

### Running the E1 Examples
```bash
# normal example
./galileo_sdk/launch/normal/galileo_e1_sdk.launch.sh -i <robot_ip> -c true -n 3

# ROS2 bridge example
./galileo_sdk/launch/ros2/galileo_e1_ros2_bridge.launch.sh \
	-i <robot_ip> \
	-c true \
	-t /cmd_vel \
	-d 0
```

### Running the C1 Examples
```bash
# normal example
./galileo_sdk/launch/normal/galileo_c1_sdk.launch.sh -i <robot_ip> -c true -n 3

# ROS2 bridge example
./galileo_sdk/launch/ros2/galileo_c1_ros2_bridge.launch.sh \
	-i <robot_ip> \
	-c true \
	-t /cmd_vel \
	-d 0
```

The ROS2 examples require ROS2 to be installed on the host, plus extra ROS2 environment parameters at launch, such as `ROS_DOMAIN_ID`, topic, node name, or an overlay setup.

In the normal examples, `-n` / `--loop-count` configures how many times the full motion command sequence runs; after it finishes, the program keeps sending stop commands until the process is terminated manually. `c1` and `e1` currently use the same robot-state and motion-control interfaces.

## 8. License
This project is licensed under the [MIT License](LICENSE).

## 9. Contact
For questions, contact the project maintainers or open an Issue.

## 10. SDK Version History
| SDK Version | Release Date | Major Changes |
|---------|------------|----------------------|
| v1.6.5  | 2026-12-16 | Added default fan thermal sub-profiles `SetFanDefaultProfile("quiet"\|"balanced"\|"performance")` and `GetFanDefaultProfile()`; extended `McuBoardStatus` with thermal mode, SoC temperature, and per-zone dominant heat sources; supports power-cycle persistence for fan profiles, custom fan duty, and custom RGB LED on server ≥ 1.5.5 |
| v1.6.4  | 2026-12-15 | Added per-joint motor & driver over-temperature diagnostics `GetJointOverTempStatus()` (`JointOverTempStatus` / `OverTempJointInfo`) with exact joint index, name, temperature, and threshold (server ≥ 1.5.4 with automatic fallback) |
| v1.6.3  | 2026-12-15 | Added host hardware E-Stop API `SetHardwareEstop(enable, source)` (MCU3 `0x45`, bypasses motion ownership) and `McuBoardStatus` fields `host_estop_active`, `physical_estop_active`, and `estop_source` to distinguish joystick / web / SDK / physical E-Stop triggers (server ≥ 1.5.3) |
| v1.6.2  | 2026-12-15 | Added system FSM health query `GetSystemStatusJson()` and fault clearing `ClearSystemFault(item_id)`; added error code `-12` (fault not clearable); requires server ≥ 1.5.2 |
| v1.6.1  | 2026-12-14 | Added dynamic capability discovery `GetRobotCapabilities()` / `GetRobotCapabilitiesJson()` and `McuBoardStatus::cap_*` hardware flags for per-model adaptive peripheral control (server ≥ 1.5.1 with automatic fallback) |
| v1.6.0  | 2026-12-14 | **[Breaking Change]** Re-architected adaptive external sensors (RTK / UWB / standalone 4G-GPS): removed legacy `GetRobotGgaData()` / `GetRobotRmcData()` / `GpsStatusData` and Android `RobotGgaData` / `RobotRmcData`; added `GetRobotGnssData()` / `GetRobotRtkData()` / `GetRobotGpsData()` / `GetRobotGnssSystemData()` / `GetRobotUwbData()` / `GetExternalSensors()` and full downlink controls; added Android `getRobotGnssData()` (`RobotGnssData`); added error code `-11`; removed 11 unused legacy LCM headers (server ≥ 1.5.0) |
| v1.5.0  | 2026-12-12 | Added MCU3 board status query `GetMcuBoardStatus(refresh)` and peripheral controls (headlight, dual-channel fan policy/duty/power, RGB LED policy/color, radar power, IMU/MCU reset); added error codes `-9` (disabled/unsupported) and `-10` (not in `"custom"` policy); requires server ≥ 1.4.0 |
| v1.4.6  | 2026-12-10 | Initial public release: supports C1 / C1W / E1 / E1W / X1W models across C++, ROS 2, and Android; includes motion control (action passthrough & policy switching), multi-client token arbitration & role isolation, built-in 3s auto-heartbeat & `-7` server-restart auto-reconnection, explicit `ReleaseControl()`, 100 Hz / 1 kHz state telemetry, and bilingual online API documentation site |

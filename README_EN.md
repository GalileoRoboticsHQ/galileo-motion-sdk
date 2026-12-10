# Robot Control SDK

## 1. Repository Overview
This repository is a software development kit (SDK) for controlling robot motion and retrieving robot state.

## 2. Features
- Real-time robot motion control (forward, backward, turning, etc.)
- Retrieves robot position, velocity, battery status, and other information
- Supports multiple communication protocols for interacting with robot hardware
- Provides friendly APIs for upper-layer applications

## 3. Directory Structure
```
.
├── include/           # Header files
├── src/               # Source code
├── examples/          # Example code
├── scripts/           # Scripts
│   ├── build/         # Build scripts
│   └── launch/        # Common scripts
├── CMakeLists.txt     # Build configuration
└── README.md          # Documentation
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

### Android Cross-Compilation (v1.2.0+)

Prerequisites: Android NDK r27+ (looked up by default at `~/Android/Sdk/ndk/android-ndk-r27c`), and
`thirdparty/lib/android/<ABI>/libHermesMM.so` in place (copied from the Android build 1.1.0+
produced by `scripts/build_android.sh` in the HermesMM repository).

```bash
./script/build/build_android.sh arm64-v8a   # or x86_64 / all
# Output: under build/android-out/<ABI>/ — libgalileo_sdk.so + libHermesMM.so +
#         e1/c1_robot_control executables (NDK cross-compiled CLI verification programs)
```

### Installing the APK on an Android Device (Demo App, v1.2.0+)

Prerequisites: adb (located at `~/Android/Sdk/platform-tools/` on this machine; adding it to PATH is
recommended); on the phone, enable Developer options → USB debugging and connect it to the computer
via USB so the device shows up in `adb devices`.

```bash
# 1. Build the APK (full pipeline: so -> JNI -> AAR/APK; incremental when artifacts already exist)
./script/build/build_android.sh arm64-v8a        # arm64-v8a for real devices, x86_64 for emulators
# APK output: android/demo-app/build/outputs/apk/debug/demo-app-debug.apk

# 2. Install to the device (-r reinstalls over the existing app and keeps app data)
adb install -r android/demo-app/build/outputs/apk/debug/demo-app-debug.apk

# 3. Launch the Demo App
adb shell am start -n com.galileo.robot.sdk.demo/.MainActivity

# (Optional) Uninstall
adb uninstall com.galileo.robot.sdk.demo
```

Notes:
- The phone must be on the same network segment as the robot; enter the robot's IP in the app to connect (the yaml config is generated automatically by the app into its app directory).
- For troubleshooting, use `adb logcat` to view Java-layer logs/crashes; HermesMM's C++ logs go to std::cout and do not appear in logcat.
- For pure command-line verification without installing the app, see the next section "On-Device Functional Verification via Direct adb Connection".

### On-Device Functional Verification via Direct adb Connection (no APK/UI needed)

```bash
# After the phone is connected to the computer (visible in adb devices) and is on the same
# network segment as the robot:
./script/build/push_android_test.sh <robot_ip> [arm64-v8a|x86_64] [e1|c1] [--push-only]
# The script automatically pushes the .so files/executables/config to /data/local/tmp/galileo/
# and runs them in adb shell, giving the same experience as running the normal example on a
# Linux host; the adb shell process can use the network directly, no app permissions needed
```

## 6. API Documentation
Core C++ headers: [sport_client.hpp](include/galileo/robot/e1/sport/sport_client.hpp), [robot_state_client.hpp](include/galileo/robot/e1/robot_state/robot_state_client.hpp), [client_token.hpp](include/galileo/robot/client/client_token.hpp); Android Java API: [android/galileo-robot-sdk](android/galileo-robot-sdk/src/main/java/com/galileo/robot/sdk/).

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
| `int32_t Recovery();` | **Fall recovery** (new in v1.3.0, same level as `Passive()`/`StandUp()`) |
| `int32_t SetRobotPolicy(const std::string& policy);` | Send down a motion policy; see the table in 6.3 for valid `policy` values |
| `int32_t SetRobotAction(const std::string& action);` | Action passthrough (via the mc_desired_group channel, fully independent of the SetRobotPolicy policy channel); `action` matches the joystick actions: passive / joint_default / joint_down / rl_control / rl_control_recovery, etc., subject to what the motion-control side supports (requires server ≥ 1.2.0) |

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
| `std::string GetSdkVersion();` | The SDK's own version |
| `std::string GetServerVersion();` | Robot server-side version (new in v1.3.0), used for version compatibility checks |
| `lcm_types::UserCommandScaleData GetUserCommandScale();` | Motion-control velocity scaling factor (new in v1.3.0, 1 kHz passthrough from the server) |
| `lcm_types::JointStateData GetJointState();` | Joint state: position/velocity/torque (new in v1.3.0, 1 kHz passthrough from the server) |
| `lcm_types::ImuData GetImuData();` | IMU: acceleration/angular velocity/quaternion (new in v1.3.0, 1 kHz passthrough from the server) |
| `lcm_types::UserCommandData GetJoystickValue();` | Post-processed joystick velocity: x/y/yaw (new in v1.4.0, broadcast by the server at the joystick frequency of 100 Hz) |

Data for the three 1 kHz interfaces above is subscribed by the robot server from the motion-control side and passed through as-is (topics `sdk_status_user_command_scale` / `sdk_status_joint_state` / `sdk_status_imu`); the getters return a **snapshot of the latest frame**, or a default-constructed value when the server has not started broadcasting yet (non-blocking).

`GetJoystickValue()` returns the **post-processed joystick velocity** (after scaling/dead zone/low-pass/clipping — the same value that is sent to motion control); it is broadcast by the server's joystick node at the joystick frequency (100 Hz) on the topic `sdk_status_joystick`. Broadcasting stops when the joystick goes offline, and the getter keeps the last-frame snapshot. The Java counterpart is `RobotStateClient.getJoystickValue()` (returns a `JoystickValue` model).

**Performance note (must-read for mobile, v1.4.1)**: the three 1 kHz topics `sdk_status_joint_state` / `sdk_status_imu` / `sdk_status_user_command_scale` together produce roughly **2 MB/s of downstream traffic**. If subscribed by default on Android, queuing on the Wi-Fi link causes **second-scale fluctuating latency for velocity commands and RPCs (measured 1–5 s)**, while LCM deserialization in the 3 kHz-worth of callbacks consumes considerable phone CPU — because zenoh shares a single TCP connection and radio link between upstream and downstream, the downstream flood pushes the small upstream commands to the back of the queue. Therefore:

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

### 6.5 Multi-Client Control Arbitration (v1.4.0, requires server ≥ 1.1.0)

When multiple galileo_robot_sdk instances (on different devices) control the same robot at the same time, commands overwrite each other and data becomes inconsistent. v1.4.0 introduces **exclusive arbitration with server-assigned tokens**:

- **Identity**: when a process calls a control interface for the first time, the SDK automatically requests a unique token from the server via `RegisterClient` (assigned by the server, unique by construction; old tokens become invalid after a server restart). Transparent to users; all Clients within the same process share one identity.
- **Exclusivity**: `SetRobotControlMode("GalileoClientSdkControl")` means "request control ownership" — binds when free, renews when already yours, returns false when held by another client (server error code **-5**).
- **Filtering**: velocity commands/control RPCs from anyone other than the owner are dropped/rejected by the server (error code **-6**); the velocity topic switches to the token-carrying `sdk_control_user_command_v2`.
- **Release**: if the owner has no control activity for 10 s, a watchdog releases ownership automatically, after which it must be requested again; switching the owner out to another mode also releases it.
- **E-stop exception**: `Passive()` remains callable by any client (safety first).
- **Forced takeover**: `ForceSetControlMode()` bypasses the -5 error and seizes control directly (the server keeps a FORCE log entry), intended for explicit preemption between multiple apps.
- **Ownership check**: `IsControlMine()` queries in real time whether this process currently owns control.
- **Compatibility**: with legacy servers (< 1.1.0) the SDK automatically degrades to legacy mode (no token, old topic), behaving exactly like v1.3.0.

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

### 6.6 Client Roles and Gamepad-Directed Handover (v1.4.3, requires server ≥ 1.3.0)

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
| v1.0.0  | 2025-12-15 | Initial SDK release           |
| v1.0.1  | 2025-12-17 | Added GPS data retrieval interface    |
| v1.0.2  | 2025-12-17 | aarch64 architecture support       |
| v1.0.3  | 2026-03-31 | ROS2 bridging support      |
| v1.0.4  | 2026-04-16 | C1 product line support      |
| v1.0.5  | 2026-06-18 | zenoh communication replaces LCM      |
| v1.1.0  | 2026-06-23 | State data switched to pub/sub transport (100 Hz); added joint temperature monitoring |
| v1.1.1  | 2026-07-21 | Fixed segfault when coexisting with rmw_zenoh |
| v1.2.0  | 2026-08-20 | Android cross-compilation (arm64-v8a/x86_64) and on-device verification via adb |
| v1.3.0  | 2026-09-07 | C1W/E1W/X1W model support; new fall-recovery interface Recovery(); new server version query GetServerVersion() (returns empty string on legacy servers for compatibility); new 1 kHz high-rate state passthrough interfaces (velocity scale/joint state/IMU); added policy name / numeric code reference table; Android JNI/Java sync |
| v1.4.0  | 2026-09-15 | Multi-client control arbitration: server-assigned tokens (automatic RegisterClient), forced takeover ForceSetControlMode(), ownership check IsControlMine(); velocity commands moved to the token-carrying sdk_control_user_command_v2 topic; new joystick value getter GetJoystickValue() (broadcast by the server at the 100 Hz joystick frequency); fixed exit segfault and Ctrl+C crash; automatic legacy fallback for old servers |
| v1.4.1  | 2026-09-23 | Fixed second-scale fluctuating motion/RPC latency on Android. Root cause: the SDK unconditionally subscribed to three 1 kHz high-rate topics (joint_state/imu/scale, ~2 MB/s downstream combined); Wi-Fi link queuing caused 1–5 s fluctuating latency for upstream velocity commands and RPCs, and deserialization consumed considerable phone CPU. Fix: high-rate subscriptions became opt-in — Java `subscribeHighRateData` (**default false**), C++ `Init(bool)` (default true, keeping example behavior unchanged) |
| v1.4.2  | 2026-10-16 | New action-passthrough interface `SetRobotAction()` (mc_desired_group channel, fully independent of the SetRobotPolicy policy channel); the server consolidated StandUp/StandDown/RealtimeMotionControl/Recovery/SetRobotAction into a single action-passthrough implementation (old RPC method names remain registered for compatibility with older SDKs; the Passive e-stop authentication-free special case is unchanged), server version bumped to 1.2.0; **on the SDK side, StandUp/StandDown/RealtimeMotionControl/Recovery now go through the SetRobotAction channel internally (requires server ≥ 1.2.0; Passive still uses the dedicated authentication-free channel)**; Android JNI/Java sync |
| v1.4.3  | 2026-11-09 | New client roles `galileo-slam`/`galileo-app` (`SetClientRole`, reported at registration); gamepad RB+A/RB+Y hand control to the matching role; new control-identity query `GetControlIdentity()`; client mode changes/Force return `-8` while the physical gamepad has taken over; requires server ≥ 1.3.0 |
| v1.4.4  | 2026-11-09 | Synced the server-side battery type change: `BatteryStatusData` temperature/cell arrays are now variable-length (`temperature_count`/`battery_cell_count`), with new `cell_balance_status` and `battery_model` fields; fixes battery-status subscription decode failure caused by the old type fingerprint mismatch (`GetChargePercentage()` fell back to RPC and errored); Android `BatteryStatus` Java model updated accordingly, arrays sized to actual data; examples synced |
| v1.4.5  | 2026-11-18 | Fixed physical-gamepad lockout risks: the physical override lock is released automatically after the gamepad stays offline for >2 s; new explicit recovery API `ReleaseGamepadOverride(reason)` (requires server ≥ 1.3.1; the server audits the caller token and reason); `ForceSetControlMode()` now passes server error codes through (distinguishing -5 held by another client / -7 invalid token / -8 physical gamepad override); the server prunes role entries together with the client registry and resets the override flag when no active role client remains; pressing the takeover combo while already in joystick mode no longer re-arms the lock (it only prints a handback hint); Android JNI/Java synced |
| v1.4.6  | 2026-11-18 | New client heartbeat `SportClient::Heartbeat()` (requires server ≥ 1.3.2; Android JNI/Java synced). Role clients heartbeat every 5 s even when not controlling; the server uses it to track liveness, and gamepad-directed handover only selects clients active within the 120 s window, preventing handover to exited processes. The ROS2 wrapper sends the heartbeat periodically |

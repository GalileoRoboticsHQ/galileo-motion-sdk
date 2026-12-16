# Android Java SDK

- **Package**: `com.galileo.robot.sdk`
- **Native ABIs**: `arm64-v8a` / `x86_64` (`libgalileo_jni.so` + `libgalileo_sdk.so` + `libHermesMM.so`)
- **Source**: `android/galileo-robot-sdk/src/main/java/com/galileo/robot/sdk/`

## 1. Configuration (`GalileoRobotConfig`)

Build a connection config with `GalileoRobotConfig.builder()`:

| Builder Method | Type | Default | Description |
| :--- | :--- | :--- | :--- |
| `robotIp(String)` | `String` | **Required** | Robot IP address (phone and robot must be on the same subnet) |
| `zenohPort(int)` | `int` | `7450` | Zenoh data-plane TCP port |
| `zmqPort(int)` | `int` | `5555` | ZMQ control-plane RPC port |
| `subscribeHighRateData(boolean)` | `boolean` | `false` | Subscribe to the three 1 kHz telemetry streams (~2 MB/s); keep `false` unless needed |
| `clientRole(String)` | `String` | `""` | Process-wide client role. ⚠️ Third-party apps **must not** reuse `RobotStateClient.ROLE_APP` or `ROLE_SLAM` |
| `autoHeartbeat(boolean)` | `boolean` | `true` | Built-in background heartbeat (enabled by default; no manual timer required) |
| `heartbeatIntervalMs(int)` | `int` | `3000` | Heartbeat interval in ms (`500~30000`) |

## 2. Entry Point (`GalileoRobot`)

Implements `AutoCloseable` and manages the native `HermesMMCore`, channel event pump, and heartbeat lifecycle:

```java
GalileoRobotConfig config = GalileoRobotConfig.builder()
        .robotIp("192.168.144.130")
        .clientRole("partner-app")  // Custom third-party role
        .build();

try (GalileoRobot robot = GalileoRobot.create(context, config)) {
    RobotStateClient state = robot.getStateClient();
    SportClient sport = robot.getSportClient();
    // ...
} // Automatically stops heartbeat, event pump, and releases native memory
```

::: warning Threading Guidelines
- Telemetry getters (`getBatteryStatus()`, `getRobotControlMode()`, etc.) read local snapshots and never block;
- Control/mode RPCs (`enterSdkControl()`, `standUp()`, `forceSetControlMode()`, `releaseControl()`, etc.) perform synchronous network I/O and should be invoked on a **background thread / coroutine**, not on Android's UI thread.
:::

## 3. `SportClient`

| Method | Description | Return Value |
| :--- | :--- | :--- |
| `int standUp()` / `int standDown()` | Stand up / lie down | `0` on success; negative error code |
| `int realtimeMotionControl()` / `int recovery()` | Enter real-time motion / fall recovery | `0` on success; negative error code |
| `int passive()` | Passive / e-stop (joints go slack; bypasses ownership check) | `0` on success; `-1` on failure |
| `int move(float vx, float vy, float vyaw)` | Velocity command (~10 Hz while moving; server auto-zeroes after `1 s`) | `0` |
| `int stopMove()` | Send a zero-velocity command | `0` |
| `int setRobotAction(String action)` | Action passthrough (`passive`, `joint_default`, `joint_down`, `rl_control`, `rl_control_recovery`) | `0` on success; negative error code |
| `int setRobotPolicy(String policy)` | Switch policy (see [Policies Table](/en/api/policies-and-errors#policy-name-numeric-code-reference)) | `0` on success; negative error code |
| `int forceSetControlMode()` | Preempt another SDK client (`-8` if physical gamepad is active) | `0`, `-5`, `-7`, `-8`, `-1` |
| `int releaseControl()` | Explicitly and idempotently release your own SDK ownership | `0`, `-6`, `-7`, `-1` |
| `int releaseGamepadOverride(String reason)` | Clear physical gamepad lock (also has 0-arg overload) | `0`, `-7`, `-1` |
| `boolean isControlMine()` | Check whether this app owns SDK control | `true` / `false` |
| `long getClientToken()` | Current server-assigned token (`0` in legacy mode) | token |
| `int heartbeat()` | Manual heartbeat RPC (optional; built-in auto-heartbeat runs by default) | `0`, `-7`, `-1` |
| `void startAutoHeartbeat([int intervalMs])` / `stopAutoHeartbeat()` / `isAutoHeartbeatRunning()` | Override or inspect the built-in background heartbeat | — |

## 4. `RobotStateClient`

| Method | Return Type | Description |
| :--- | :--- | :--- |
| `enterSdkControl()` / `restoreJoystickControl()` | `boolean` | Convenience helpers for SDK / joystick mode |
| `setRobotControlMode(String mode)` | `boolean` | Switch control mode |
| `isControlMine()` / `getControlIdentity()` | `boolean` / `String` | Ownership check / `"mode\|role"` query |
| `getSdkVersion()` / `getServerVersion()` | `String` | SDK & server version queries |
| `getChargeState()` / `getChargePercentage()` / `getBatteryStatus()` | `boolean` / `float` / `BatteryStatus` | Battery state & detailed cells/temps |
| `getRobotSystemErrorCode()` / `getRobotBatteryErrorCode()` | `int` | System & battery fault codes |
| `getRobotControlMode()` / `getRobotMotionStatus()` / `getRobotPolicyStatus()` | `String` / `String` / `int` | Mode, motion status, and policy code |
| `getRobotGnssData()` | `RobotGnssData` | GNSS / RTK fix (replaces legacy `getRobotGgaData()`/`getRobotRmcData()` since v1.6.0; includes `devicePresent`, `presenceState`, `fixValid`, `fixQuality`, `source`, `vendor`, `model`, `latitude`, `longitude`, `altitude`, `numSatellites`, `speedKnots`, `headingDeg`) |
| `getJointTemperature()` / `getJoystickValue()` | `JointTemperature` / `JoystickValue` | Joint temps & 100 Hz joystick velocity |
| `getUserCommandScale()` / `getJointState()` / `getImuData()` | Models | 1 kHz telemetry (requires `subscribeHighRateData(true)`) |

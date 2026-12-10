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

## Advanced Heartbeat Controls (Optional)

| Method | Description |
| :--- | :--- |
| `int32_t Heartbeat()` | Send a single `ClientHeartbeat` RPC (auto-re-registers & retries once on `-7`); returns `0` on success |
| `void StartAutoHeartbeat(uint32_t interval_ms = 3000)` | Override or restart the built-in background heartbeat period (`500~30000` ms) |
| `void StopAutoHeartbeat()` | Stop the built-in background heartbeat thread (thread-safe & idempotent) |
| `bool IsAutoHeartbeatRunning() const` | Check whether the background heartbeat thread is running |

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

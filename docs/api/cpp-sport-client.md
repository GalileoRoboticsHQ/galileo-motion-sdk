# C++ SportClient（运动控制）

- **头文件**：`#include "galileo/robot/e1/sport/sport_client.hpp"`（C1 / C1W / E1W / X1W 可替换为对应机型路径）
- **命名空间**：`galileo::robot::e1`（以及别名 `c1` / `c1w` / `e1w` / `x1w`）

::: tip 内置 3s 自动心跳
构造 `SportClient` 时即自动启动内置 `3s` 后台心跳线程（首拍延迟 `3s`，不与构造后立即调用的 `SetClientRole()`/`Init()` 竞态），析构 `~SportClient()` 时自动回收。业务代码**无需手动调用 `Heartbeat()` 或 `StartAutoHeartbeat()`**。
:::

## 构造与析构

```cpp
explicit SportClient(ServiceClient client,
                     hermesmm::core::HermesMMCore& core,
                     const std::string& name = "SportClient");
~SportClient();
```

| 参数 | 类型 | 说明 |
| :--- | :--- | :--- |
| `client` | `std::shared_ptr<hermesmm::CServiceClient>` | 与 `RobotStateClient` 共享的 RPC 客户端实例 |
| `core` | `hermesmm::core::HermesMMCore&` | 已初始化的 `HermesMMCore` 实例（生命周期须长于 `SportClient`） |
| `name` | `const std::string&` | 可选客户端名称，默认 `"SportClient"` |

## 运动与姿态控制

| 方法签名 | 说明 | 返回值 |
| :--- | :--- | :--- |
| `int32_t StandUp()` | 站立（经 `SetRobotAction("joint_default")` 下发，需服务端 ≥ 1.2.0） | `0` 成功，负值见[错误码](/api/policies-and-errors#错误码速查表) |
| `int32_t StandDown()` | 趴下（经 `SetRobotAction("joint_down")` 下发，需服务端 ≥ 1.2.0） | `0` 成功，负值为错误码 |
| `int32_t RealtimeMotionControl()` | 进入实时运动控制状态（经 `SetRobotAction("rl_control")` 下发） | `0` 成功，负值为错误码 |
| `int32_t Recovery()` | 摔倒恢复（经 `SetRobotAction("rl_control_recovery")` 下发） | `0` 成功，负值为错误码 |
| `int32_t Passive()` | **被动/急停**（关节立即泄力；任何客户端均可调用，免 owner 校验） | `0` 成功，`-1` 通信失败 |
| `int32_t Move(PathPoint movePoint)` | 下发速度指令（`x` 前进 m/s、`y` 横移 m/s、`yaw` 旋转 rad/s），建议运动期间约 10Hz 发送；停发 `1s` 后服务端自动归零 | `0` 发送成功 |
| `int32_t StopMove()` | 立即下发一次零速指令 `{0, 0, 0}` | `0` 发送成功 |
| `int32_t SetRobotAction(const std::string& action)` | 动作透传通道（`mc_desired_group`，与策略通道相互独立），如 `passive` / `joint_default` / `joint_down` / `rl_control` / `rl_control_recovery` | `0` 成功，负值为错误码 |
| `int32_t SetRobotPolicy(const std::string& policy)` | 切换运动策略，合法策略名见[策略对照表](/api/policies-and-errors#策略名称与数字码对照表) | `0` 成功，负值为错误码 |

### `PathPoint` 结构体

```cpp
struct stPathPoint {
    float x;    // 前进速度 (m/s)，前正后负
    float y;    // 横移速度 (m/s)，左正右负
    float yaw;  // 偏航角速度 (rad/s)，逆时针为正
};
using PathPoint = stPathPoint;
```

## 控制权仲裁与物理锁恢复

| 方法签名 | 说明 | 返回值 |
| :--- | :--- | :--- |
| `int32_t ForceSetControlMode()` | 强制切入 `GalileoClientSdkControl` 并夺取其他 SDK 客户端的控制权（物理手柄接管中返回 `-8`） | `0` 成功；`-5` / `-7` / `-8` / `-1` |
| `int32_t ReleaseControl()` | 显式安全释放本客户端持有的 SDK 控制权并切回手柄模式（幂等；若由其他客户端持有则返回 `-6` 不干扰对方） | `0` 成功；`-6` 非 owner；`-7` / `-1` |
| `int32_t ReleaseGamepadOverride(const std::string& reason = "")` | 显式解除物理手柄锁（远程/无手柄恢复通道，服务端记录审计日志；清锁后仍需切控） | `0` 成功；`-7` / `-1` |
| `bool IsControlMine()` | 实时查询当前进程是否为 `GalileoClientSdkControl` 的持有者 | `true` 持有 / `false` 未持有 |
| `uint64_t GetClientToken()` | 获取当前进程的服务端分配令牌（legacy 模式返回 `0`），便于与服务端日志对照 | 64 位无符号令牌 |

## 高级心跳接口（一般无需手动调用）

| 方法签名 | 说明 |
| :--- | :--- |
| `int32_t Heartbeat()` | 手动发送一次 `ClientHeartbeat` RPC（收到 `-7` 自动重注册并重试一次）；返回 `0` 成功 |
| `void StartAutoHeartbeat(uint32_t interval_ms = 3000)` | 调整或重启内置后台自动心跳周期（合法范围 `500~30000` ms） |
| `void StopAutoHeartbeat()` | 停止内置后台自动心跳线程（线程安全、幂等） |
| `bool IsAutoHeartbeatRunning() const` | 查询后台自动心跳线程是否正在运行 |

## 完整示例

```cpp
galileo::robot::e1::RobotStateClient::SetClientRole("thirdparty-nav");
galileo::robot::e1::RobotStateClient state(service_client, core);
galileo::robot::e1::SportClient sport(service_client, core);
state.Init();

if (state.SetRobotControlMode("GalileoClientSdkControl")) {
    sport.StandUp();
    sport.RealtimeMotionControl();
    sport.SetRobotPolicy("default");
    sport.Move({0.4f, 0.0f, 0.0f});
    // ...
    sport.StopMove();
    sport.StandDown();
    sport.ReleaseControl();
}
```

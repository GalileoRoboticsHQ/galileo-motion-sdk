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

## MCU3 外设控制、温控挡位与上位机硬急停

以下接口均**不校验运动控制权**，具体是否支持受当前机型硬件能力（可通过 `RobotStateClient::GetRobotCapabilities()` 查询）与服务端策略配置约束：

| 方法签名 | 说明 | 返回值 |
| :--- | :--- | :--- |
| `int32_t SetLightControl(bool on)` | 补光灯开关（MCU3 `0x41`，服务端 ≥ 1.4.0） | `0` / `-9` / `-1` |
| `int32_t SetFanControlMode(const std::string& mode)` | 切换风扇策略：`"default"` 温控接管 / `"custom"` SDK 自定义（服务端 ≥ 1.4.0） | `0` / `-9` / `-1` |
| `int32_t SetFanDefaultProfile(const std::string& profile)` | 切换 `default` 温控策略子挡位：`"quiet"`（静音）/ `"balanced"`（均衡）/ `"performance"`（强冷），支持掉电持久化（服务端 ≥ 1.5.5） | `0` / `-9` / `-1` |
| `int32_t SetFanDuty(int16_t ch1_pct, int16_t ch2_pct)` | 设置两路风扇占空比（`0~100%`，传 `-1` 保持不变；需先切 `"custom"`，≥ 1.5.5 支持掉电持久化） | `0` / `-10` / `-9` / `-1` |
| `int32_t SetFanPower(bool on)` | 风扇总电源开关（MCU3 `0x53`；需先切 `"custom"`） | `0` / `-10` / `-9` / `-1` |
| `int32_t SetLedControlMode(const std::string& mode)` | 切换 RGB 指示灯策略：`"default"` 系统状态机控灯 / `"custom"` 自定义（服务端 ≥ 1.4.0） | `0` / `-9` / `-1` |
| `int32_t SetLedColor(uint8_t r, uint8_t g, uint8_t b, uint16_t period_ms, uint8_t mode)` | 自定义 RGB 灯效：亮度 `0~100%`，周期 `≥ 100ms`，`mode` 为 `0` 常亮 / `1` 闪烁 / `2` 呼吸（硬件急停或 MotorFault 时固件强制红灯覆盖；≥ 1.5.5 支持掉电持久化） | `0` / `-10` / `-9` / `-1` |
| `int32_t SetRadarPower(bool on)` | 雷达电源开关（MCU3 `0x50`，服务端 ≥ 1.4.0） | `0` / `-9` / `-1` |
| `int32_t ResetImu()` | 触发 IMU 硬件复位（MCU3 `0x40`，服务端 ≥ 1.4.0） | `0` / `-9` / `-1` |
| `int32_t ResetMcu()` | 触发 MCU3 软件复位（MCU3 `0x01`，高危操作，USB 将短暂断连） | `0` / `-9` / `-1` |
| `int32_t SetHardwareEstop(bool enable, const std::string& source = "sdk")` | 上位机硬急停触发/解除（MCU3 `0x45`，服务端 ≥ 1.5.3，免运动控制权）；`source` 支持 `"sdk"` / `"web"` / `"joystick"`，同步写入 `McuBoardStatus::estop_source` | `0` / `-9` / `-1` |

## 外部定位与感知外设控制（RTK / UWB / 4G-GPS）

以下接口均需服务端 ≥ 1.5.0 且**免运动控制权**；当设备未物理接入或离线时统一返回 `-11`，只读链路或配置禁用时返回 `-9`：

| 方法签名 | 说明 |
| :--- | :--- |
| `int32_t SetGnssSource(const std::string& source, std::string* active_source_out = nullptr)` | 切换主 GNSS 源：`"rtk"` / `"gps"` / `"auto"`（默认 `"rtk"`）；目标源离线时返回 `-11` 并保持当前源不变 |
| `int32_t SetGpsPower(bool enable, const std::string& sensor_id = "gps")` | 控制独立 4G-GPS 模块 GNSS 引擎开关 |
| `int32_t SetRtkDiffLink(const std::string& mode, bool save_and_reboot = false, const std::string& sensor_id = "rtk")` | 设置 RTK 差分链路模式（`"nosr"` / `"ntrip"` / `"nosr_ex"` / `"ntrip_ex"`） |
| `int32_t SetRtkNtripConfig(server, port, mountpoint, username, password, save_and_reboot = false, sensor_id = "rtk")` | 配置 RTK NTRIP 差分服务器参数 |
| `int32_t SetRtk4gEnable(bool enable, bool save_and_reboot = false, const std::string& sensor_id = "rtk")` | 开启或关闭 RTK 内置 4G 模块 |
| `int32_t SetRtkMessageRate(const std::string& message, double interval_sec, const std::string& port = "com1", const std::string& sensor_id = "rtk")` | 配置 RTK 语句输出周期（最高 10Hz / `interval_sec ≥ 0.1`，`≤ 0` 关闭；如 `"gpgga"` / `"gprmc"` / `"ksxt"` / `"bestposa"`） |
| `int32_t ActivateRtkAccount(const std::string& capabilities = "nosr", const std::string& sensor_id = "rtk")` | 激活 RTK 差分服务账号 |
| `int32_t SaveRtkConfig(const std::string& sensor_id = "rtk")` / `RebootRtk(...)` | 保存 RTK 配置到掉电存储 / 复位重启 RTK 模块 |
| `int32_t SendRtkCommand(const std::string& raw_cmd, std::string& response_out, const std::string& sensor_id = "rtk")` | 透传以 `$` 开头的原始 RTK 指令（需服务端 `allow_raw_command=true`） |
| `int32_t SetUwbRanging(bool enable, uint32_t session_id = 0x00001111, const std::string& sensor_id = "uwb")` | 启停 UWB 测距定位（需该 UWB 通道 `writable=true`） |
| `int32_t SetUwbSentry(uint8_t cmd, const std::string& sensor_id = "uwb")` | 控制 UWB 哨兵/活体探测模式（`3` 清除复位 / `4` 开启 / `5` 关闭） |
| `int32_t SetUwbStartMode(uint8_t mode, ...)` / `SetUwbPositionOutput(uint8_t mode, ...)` | 设置 UWB 启动模式（`1~4`） / 定位上报帧格式（`0xC5` / `0xC8`） |
| `int32_t SwitchUwbTarget(uint8_t device_type, uint8_t priority, const std::string& ble_name, const std::string& ble_addr, ...)` | 切换 UWB 绑定目标设备（`0`=Ubot, `1`=Wbot, `2`=Vbot） |
| `int32_t SetUwbOffsets(float angle_offset_deg, int32_t distance_offset_cm, ...)` | 设置 UWB 角度（`-180~180°`，`NaN` 不改）/ 距离（`cm`，负数不改）校准偏移 |
| `int32_t RebootUwb(const std::string& sensor_id = "uwb")` | 复位重启 UWB 模块 |
| `int32_t ControlExternalSensor(sensor_id, action, params_json, response_out)` | 通用外部传感器下行控制入口（面向当前及未来扩展外设驱动） |

## 系统故障清除

| 方法签名 | 说明 | 返回值 |
| :--- | :--- | :--- |
| `int32_t ClearSystemFault(const std::string& item_id = "", std::string* response_out = nullptr)` | 清除可恢复或已锁存的系统故障（服务端 ≥ 1.5.2）；`item_id` 传空串 `""` 表示清除全部可清除故障 | `0` 成功；`-12` 不可清除（物理危险/需硬件复位）；`-11` 未就绪；`-1` 失败 |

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

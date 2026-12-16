# C++ RobotStateClient（状态查询与模式控制）

- **头文件**：`#include "galileo/robot/e1/robot_state/robot_state_client.hpp"`
- **命名空间**：`galileo::robot::e1`（以及别名 `c1` / `c1w` / `e1w` / `x1w`）

::: tip 非阻塞本地快照
状态遥测 getter（电池、关节、IMU、摇杆、GNSS/RTK、UWB 等）均直接读取本地 **pub/sub 缓存快照**，耗时微秒级且**永不阻塞**；尚未收到首帧广播时返回安全的默认构造值。控制模式、版本、外设清单、MCU 主板状态、能力发现、系统健康与过温明细查询（`GetServerVersion()`、`SetRobotControlMode()`、`GetControlIdentity()`、`IsControlMine()`、`GetExternalSensors()`、`GetMcuBoardStatus()`、`GetFanDefaultProfile()`、`GetRobotCapabilities()`、`GetSystemStatusJson()`、`GetJointOverTempStatus()`）走 RPC。
:::

## 初始化与性能选项

```cpp
RobotStateClient(ServiceClient client,
                 hermesmm::core::HermesMMCore& core,
                 const std::string& name = "RobotStateClient");

void Init();
void Init(bool subscribe_high_rate_data);
```

- `subscribe_high_rate_data = true`（`Init()` 默认）：订阅全部状态话题（含 GNSS/UWB 及 3 路 1kHz 高频话题）。
- `subscribe_high_rate_data = false`：关闭 3 路 1kHz 高频话题（`sdk_status_joint_state` / `sdk_status_imu` / `sdk_status_user_command_scale`，合计约 **2 MB/s** 下行流量），推荐在 **Wi-Fi / 移动端 / 低算力主机** 上使用，避免下行洪流挤占上行控制指令带宽。

## 角色管理与控制权接口

| 方法签名 | 说明 |
| :--- | :--- |
| `static void SetClientRole(const std::string& role)` | 设置进程级客户端角色（须在 `Init()` 或首次控车前调用）。⚠️ `kRoleApp` (`"galileo-app"`) 与 `kRoleSlam` (`"galileo-slam"`) 仅限 Galileo 官方使用，第三方请传自定义角色名！ |
| `bool SetRobotControlMode(const std::string& mode)` | 切换控制模式，常用值：`"GalileoClientSdkControl"` / `"GalileoJoystickControl"`；收到 `-7` 自动重注册重试 |
| `bool IsControlMine()` | 查询本进程是否持有 SDK 控制权（收到 `-7` 自动重注册重试） |
| `std::string GetControlIdentity()` | 返回当前控制身份 `"mode\|role"`，例如 `"GalileoClientSdkControl\|thirdparty-nav"` 或 `"GalileoJoystickControl\|gamepad"`；旧版服务端返回空串 |
| `std::string GetSdkVersion()` | 返回当前 SDK 版本字符串（如 `"1.6.5"`） |
| `std::string GetServerVersion()` | RPC 查询车端服务端版本（如 `"1.5.5"`）；旧版服务端不支持或失败时返回空串 |

## 状态快照 Getter 列表

### 系统与电池（10Hz / 100Hz）

| 方法签名 | 返回类型 | 说明 | 默认值（未收到数据时） |
| :--- | :--- | :--- | :--- |
| `GetChargeState()` | `bool` | 是否处于充电状态 | `false` |
| `GetChargePercentage()` | `float` | 电池剩余电量百分比（`0.0 ~ 100.0`） | `0.0f` |
| `GetBatteryStatus()` | `lcm_types::BatteryStatusData` | 完整电池详情（电压/电流/多路温度/电芯电压/均衡/型号） | 全 0 / 空数组 |
| `GetRobotSystemErrorCode()` | `int` | 整机系统错误码 | `-1` |
| `GetRobotBatteryErrorCode()` | `int` | 电池系统错误码 | `-1` |
| `GetRobotControlMode()` | `std::string` | 当前整机控制模式字符串 | `""` |
| `GetRobotMotionStatus()` | `std::string` | 当前运动状态（`joint_default` / `joint_down` / `rl_control` / `passive` 等） | `""` |
| `GetRobotPolicyStatus()` | `int` | 当前运动策略数字码（见[策略对照表](/api/policies-and-errors#策略名称与数字码对照表)） | `-1` |

### 自适应外部传感器（GNSS / RTK / UWB）与摇杆（10Hz / 100Hz）

::: warning v1.6.0 破坏性变更
旧版 `GetRobotGgaData()` / `GetRobotRmcData()` 已在 v1.6.0 移除，请迁移至统一的 `GetRobotGnssData()` 与 `GetRobotUwbData()`。当设备未物理接入或通信超时，`device_present == 0` 且 `device_state == 0 (NOT_PRESENT)`。
:::

| 方法签名 | 返回类型 | 说明 |
| :--- | :--- | :--- |
| `GetRobotGnssData()` | `RobotGnssData` | 当前主 GNSS 定位数据（默认 RTK 优先，可经 `SetGnssSource()` 切换；服务端 ≥ 1.5.0） |
| `GetRobotRtkData()` | `RobotGnssData` | 单独获取 RTK 通道数据（服务端 ≥ 1.5.0） |
| `GetRobotGpsData()` | `RobotGnssData` | 单独获取独立 4G-GPS 通道数据（未装配时 `device_present == 0`） |
| `GetRobotGnssSystemData()` | `RobotGnssSystemData` | 完整 GNSS 系统快照（`active_source` / `preferred_source` / `active` / `rtk` / `gps`） |
| `GetRobotUwbData()` | `RobotUwbData` | UWB 测距/AOA 定位与活体雷达状态（服务端 ≥ 1.5.0） |
| `GetExternalSensors()` | `ExternalSensorInventory` | RPC 实时查询所有已配置外部传感器的在线状态、型号、固件版本、写权限与当前 GNSS 源 |
| `GetJointTemperature()` | `lcm_types::JointTemperature` | 关节驱动器温度与电机温度数组 |
| `GetJoystickValue()` | `lcm_types::UserCommandData` | 遥控器处理后的目标速度（`x` / `y` / `yaw`，100Hz） |

### MCU3 主板状态、能力发现与系统健康诊断（RPC）

| 方法签名 | 返回类型 | 说明 |
| :--- | :--- | :--- |
| `GetMcuBoardStatus(bool refresh = false)` | `McuBoardStatus` | MCU3 电压/电流/板温、两路风扇占空比与默认温控子挡位、SoC 温度与主导热源、RGB 状态、硬急停来源及能力/权限标记（服务端 ≥ 1.4.0；`refresh=true` 立即向 MCU 刷新） |
| `GetFanDefaultProfile()` | `std::string` | 查询默认风扇温控策略子挡位：`"quiet"` / `"balanced"` / `"performance"`（服务端 ≥ 1.5.5，旧版默认 `"balanced"`） |
| `GetRobotCapabilities()` | `RobotCapabilities` | 动态查询当前机型硬件外设支持/权限与外部传感器清单（服务端 ≥ 1.5.1，旧版自动降级拼装） |
| `GetRobotCapabilitiesJson()` | `std::string` | 整机动态能力原始 JSON（便于 Web / 网关直接透传） |
| `GetSystemStatusJson()` | `std::string` | 系统状态机与子系统健康全量 JSON（`lifecycle_state`、`system_flags`、`connections`、`active_faults`、`clearable_fault_count`；服务端 ≥ 1.5.2） |
| `GetJointOverTempStatus()` | `JointOverTempStatus` | 查询触发过温保护或告警的具体电机与驱动板关节明细（索引、名称、温度、阈值；服务端 ≥ 1.5.4，旧版自动降级） |

### 1kHz 高频运动数据（`Init(true)` 时有效）

| 方法签名 | 返回类型 | 说明 |
| :--- | :--- | :--- |
| `GetUserCommandScale()` | `lcm_types::UserCommandScaleData` | 运控侧下发的前进/后退/横移/转向速度缩放系数 |
| `GetJointState()` | `lcm_types::JointStateData` | 全关节名称、位置、速度、力矩快照 |
| `GetImuData()` | `lcm_types::ImuData` | 机体三轴加速度、角速度与四元数姿态 |

> 上述全部结构体的字段定义与单位说明请参阅 [状态数据模型](/api/data-models)。

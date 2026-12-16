# Galileo Motion SDK

[English](README_EN.md) | [📖 在线 API 文档 (中文)](https://galileoroboticshq.github.io/galileo-motion-sdk/) | [📖 Online API Docs (EN)](https://galileoroboticshq.github.io/galileo-motion-sdk/en/)

## 1. 仓库概述
此仓库是 Galileo 四足/轮足机器人的高层运动控制与整机状态遥测开发工具包（支持 **C++ / ROS 2 / Android**）。

## 2. 功能特性
- 实时控制机器人运动（前进、后退、转向、姿态动作与策略切换）
- 多客户端令牌仲裁、物理手柄优先保护、角色隔离与内置 3s 自动心跳自愈
- 100Hz / 1kHz 状态遥测（电池、关节温度/过温明细、关节状态、IMU、摇杆）
- 自适应外部定位感知（RTK / UWB / 独立 4G-GPS 插拔检测、数据源切换与下行配置）
- MCU3 外设控制（补光灯、风扇静音/均衡/强冷及自定义转速、RGB 灯效、雷达电源、上位机硬急停）与整机动态能力/状态机健康查询
- 跨平台支持 Linux (`x86_64` / `aarch64`) C++、ROS 2 Humble 与 Android (`arm64-v8a` / `x86_64`)

## 3. 目录结构
```
.
├── include/           # C++ 公开头文件与 LCM 状态数据结构
├── lib/               # 预编译动态库（x86_64 / aarch64 / Android）
├── thirdparty/        # 预编译通信依赖库与头文件（HermesMM / ZMQ / LCM）
├── examples/          # C++ 原生控制示例与 ROS 2 桥接示例
├── android/           # Android JNI 桥接、Java SDK 与 Demo App
├── docs/              # 中英文 VitePress 在线 API 文档站源码
├── script/build/      # Linux / Android 构建脚本
├── CMakeLists.txt     # CMake 构建配置
├── LICENSE            # MIT 开源许可证
├── README.md          # 中文说明文档
└── README_EN.md       # English README
```

## 4. 环境要求
- 操作系统：Linux (Ubuntu 22.04) support aarch64 x86_64
- 编译器：GCC 13.1
- 构建工具：CMake 3.31.7

## 5. 安装说明
```bash
# 源码编译
./script/build/release.build.sh

# output路径会出现压缩包
tar -zxvf galileo_sdk_x.x.x.tar.gz

# 运行程序 以E1为例
./galileo_sdk/launch/galileo_e1_sdk.launch.sh

# 运行程序 以C1为例
./galileo_sdk/launch/galileo_c1_sdk.launch.sh
```

### Android 构建与 Demo App 安装

前置依赖：Android NDK r27+（可通过环境变量 `ANDROID_NDK` 指定）、Gradle 7.6+（`GRADLE_BIN`）、Android SDK（API 33）及 `adb`；手机开启「开发者选项 → USB 调试」并与机器人处于同一局域网网段。

```bash
# 1. 构建 JNI 库、AAR 与 Demo APK（真机使用 arm64-v8a，模拟器使用 x86_64）
./script/build/build_android.sh arm64-v8a
# 产物:
#   android/galileo-robot-sdk/build/outputs/aar/
#   android/demo-app/build/outputs/apk/debug/demo-app-debug.apk

# 2. 安装并启动 Demo App（-r 覆盖安装并保留应用数据）
adb install -r android/demo-app/build/outputs/apk/debug/demo-app-debug.apk
adb shell am start -n com.galileo.robot.sdk.demo/.MainActivity

# (可选) 卸载
adb uninstall com.galileo.robot.sdk.demo
```

说明：
- 手机需与机器人同网段，App 内填入机器人 IP 后即可连接（通信配置由 SDK 自动生成）。
- 排查问题可通过 `adb logcat` 查看 Java 层日志与原生桥日志。

## 6. API 文档
- 📖 **现代在线 API 文档站（推荐，支持中英文与全文检索）**：https://galileoroboticshq.github.io/galileo-motion-sdk/
- 源码内接口参考：[sport_client.hpp](include/galileo/robot/e1/sport/sport_client.hpp)、[robot_state_client.hpp](include/galileo/robot/e1/robot_state/robot_state_client.hpp)、[client_token.hpp](include/galileo/robot/client/client_token.hpp)、[android/galileo-robot-sdk](android/galileo-robot-sdk/src/main/java/com/galileo/robot/sdk/)。

### 6.1 支持机型
| 机型 | C++ 命名空间 | 头文件路径 | 说明 |
| :--- | :--- | :--- | :--- |
| C1  | `galileo::robot::c1`  | `galileo/robot/c1/sport/sport_client.hpp` 等  | 复用 e1 实现 |
| C1W | `galileo::robot::c1w` | `galileo/robot/c1w/sport/sport_client.hpp` 等 | 复用 e1 实现 |
| E1  | `galileo::robot::e1`  | `galileo/robot/e1/sport/sport_client.hpp` 等  | 基础实现 |
| E1W | `galileo::robot::e1w` | `galileo/robot/e1w/sport/sport_client.hpp` 等 | 复用 e1 实现 |
| X1W | `galileo::robot::x1w` | `galileo/robot/x1w/sport/sport_client.hpp` 等 | 复用 e1 实现 |

`c1`/`c1w`/`e1w`/`x1w` 均为 `e1` 接口的别名，五类机型接口完全一致，示例通用（示例源码中把 `galileo/robot/c1/...` 替换为对应机型路径即可）。`SportClient`（运动控制）与 `RobotStateClient`（状态查询）配套使用。

### 6.2 运动控制接口（SportClient）
| 接口 | 说明 |
| :--- | :--- |
| `int32_t StandUp();` | 站立 |
| `int32_t StandDown();` | 趴下 |
| `int32_t StopMove();` | 停止移动（发送零速指令） |
| `int32_t Move(PathPoint movePoint);` | 速度控制（x 前进、y 横移、yaw 旋转），建议约 10Hz 持续发送 |
| `int32_t Passive();` | 被动/急停（关节松弛） |
| `int32_t RealtimeMotionControl();` | 进入实时运动控制 |
| `int32_t Recovery();` | **摔倒恢复**（与 `Passive()`/`StandUp()` 同级） |
| `int32_t SetRobotPolicy(const std::string& policy);` | 下发运动策略，`policy` 取值见 6.3 对照表 |
| `int32_t SetRobotAction(const std::string& action);` | 动作透传（`mc_desired_group` 通道，与 `SetRobotPolicy` 策略通道相互独立），`action` 与手柄动作一致：`passive` / `joint_default` / `joint_down` / `rl_control` / `rl_control_recovery` 等 |

返回错误码：`0` 成功；`-2` 控制权不属于 SDK 用户；`-3` 控制动作为空；`-4` 安全保护触发；调用失败返回其他负值。

### 6.3 策略名称与数字码对照表
- 策略名称通过 `SportClient::SetRobotPolicy(策略名称)` 下发；
- 数字码通过 `RobotStateClient::GetRobotPolicyStatus()` 查询，返回值为当前策略对应的数字码；
- 表格中未覆盖该机型的策略由机器人侧拒绝；
- 摔倒恢复除 `SetRobotPolicy("recovery")` 外，还提供专用接口 `SportClient::Recovery()`（推荐）。

```cpp
sport.SetRobotPolicy("fast");             // 下发策略「高速」，取值见下表
int code = state.GetRobotPolicyStatus();  // 查询当前策略数字码
```

| 动作 | 策略名称 | C1 | C1W | E1 | E1W | X1W |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: |
| 默认 | `default` | | | 10000/10001 | | |
| 站立 | `stand` | | 10010/10011 | | 10010/10011 | |
| 高速 | `fast` | | | 10020/10021 | | |
| 高台 | `high_platform` | | | 10030/10031 | | |
| 摔倒恢复 | `recovery` | | | 10040/10041 | | |
| 跳跃 | `jump` | | | 10050/10051/10052 | | |
| 匍匐 | `crawl` | | 10060/10061 | | 10060/10061 | |
| 收腿 | `retract` | 10070/10071 | | 10070/10071 | | |
| 踏步 | `step` | 10080/10081 | | 10080/10081 | | |
| 挡泥板 | `baffle` | 10090/10091 | | 10090/10091 | | |
| 拜年 | `greeting` | | | 10100/10101/10102 | | |
| 招手 | `wave` | | | 10110/10111/10112 | | |
| 比心 | `heart` | | | 10120/10121/10122 | | |
| 侧空翻 | `side_flip` | | 10130/10131/10132 | | | |
| 倒立正立 | `handstand` | | 10140/10141 | | 10140/10141 | 10140/10141 |
| E1W模式 | `e1w` | | | | 10150/10151 | |
| 万向轮 | `caster` | | | | | 10160/10161 |
| 连续空翻 | `continuous_flip` | | | | | 10170/10171 |
| 正反面 | `front_back` | | | | | 10180/10181 |
| 自行车 | `bicycle` | | | | | 10190/10191 |
| 风火轮 | `fire_wheel` | | | | | 10200/10201 |
| 1/4圆弧 | `quarter_arc` | | | | | 10210/10211 |

> 数字码为该策略下 `GetRobotPolicyStatus()` 可能返回的值，具体状态语义以运动控制侧文档为准。

### 6.4 状态查询接口（RobotStateClient）
| 接口 | 说明 |
| :--- | :--- |
| `std::string GetSdkVersion();` | SDK 自身版本号（如 `"1.6.5"`） |
| `std::string GetServerVersion();` | 机器人服务端版本号，用于版本兼容判断 |
| `lcm_types::UserCommandScaleData GetUserCommandScale();` | 运动控制速度缩放系数（服务端 1kHz 透传） |
| `lcm_types::JointStateData GetJointState();` | 关节状态：位置/速度/力矩（服务端 1kHz 透传） |
| `lcm_types::ImuData GetImuData();` | IMU：加速度/角速度/四元数（服务端 1kHz 透传） |
| `lcm_types::UserCommandData GetJoystickValue();` | 摇杆处理后速度：x/y/yaw（服务端按摇杆频率 100Hz 广播） |
| `RobotGnssData GetRobotGnssData();` | 当前主 GNSS 定位数据（默认 RTK 优先，可切换，支持自适应插拔检测，服务端 ≥ 1.5.0） |
| `RobotGnssData GetRobotRtkData();` / `GetRobotGpsData();` | 单独查询 RTK 通道 / 独立 4G-GPS 通道数据（服务端 ≥ 1.5.0） |
| `RobotGnssSystemData GetRobotGnssSystemData();` | 完整 GNSS 系统快照（`active_source` / `preferred_source` / `active` / `rtk` / `gps`） |
| `RobotUwbData GetRobotUwbData();` | UWB 测距/AOA 定位与活体雷达状态（服务端 ≥ 1.5.0） |
| `ExternalSensorInventory GetExternalSensors();` | RPC 查询所有已配置外部传感器的在线状态、型号、版本与写权限（服务端 ≥ 1.5.0） |
| `McuBoardStatus GetMcuBoardStatus(bool refresh = false);` | MCU3 主板状态、两路风扇转速与温控挡位、RGB 灯效、硬急停来源与能力标记（服务端 ≥ 1.4.0） |
| `std::string GetFanDefaultProfile();` | 查询默认风扇温控子挡位：`"quiet"` / `"balanced"` / `"performance"`（服务端 ≥ 1.5.5） |
| `RobotCapabilities GetRobotCapabilities();` / `GetRobotCapabilitiesJson();` | 动态查询当前机型硬件能力、策略权限与扩展传感器清单（服务端 ≥ 1.5.1，旧版自动降级） |
| `std::string GetSystemStatusJson();` | 查询整机系统状态机阶段、安全标志、子系统在线状态与活跃故障 JSON（服务端 ≥ 1.5.2） |
| `JointOverTempStatus GetJointOverTempStatus();` | 查询关节电机与驱动板过温明细（过温关节索引、名称、当前温度与阈值，服务端 ≥ 1.5.4） |

以上三个 1kHz 接口的数据由机器人服务端从运动控制侧订阅后原样透传（话题 `sdk_status_user_command_scale` / `sdk_status_joint_state` / `sdk_status_imu`），getter 返回**最新一帧快照**；服务端尚未开始广播时返回默认构造值（不阻塞）。

`GetJoystickValue()` 返回**摇杆处理后速度**（缩放/死区/低通/限幅之后、与下发运控一致的值），由服务端摇杆节点按摇杆频率（100Hz）在话题 `sdk_status_joystick` 广播；摇杆离线时停止广播，getter 保留最后一帧快照。Java 侧对应 `RobotStateClient.getJoystickValue()`（返回 `JoystickValue` model）。

**性能提示（移动端必读）**：`sdk_status_joint_state` / `sdk_status_imu` / `sdk_status_user_command_scale` 三路 1kHz 话题合计约 **2MB/s 下行流量**。在 Wi-Fi 移动端链路下，如无高频状态读取需求建议保持关闭，避免下行大流量导致上行速度指令与 RPC 产生排队延迟：

- **Java**：`GalileoRobotConfig.builder().subscribeHighRateData(false)`（**默认即 false**）——不使用 `getJointState()/getImuData()/getUserCommandScale()` 时保持关闭，需要时显式开启
- **C++**：`RobotStateClient::Init()` 默认订阅（示例行为不变），移动场景可用 `Init(false)` 关闭；关闭后对应 getter 恒返回默认值（全 0），不阻塞

`GetServerVersion()` 向服务端发起一次 RPC 查询；**查询失败、或所连服务端为未提供此接口的旧版本时返回空串**（旧版服务端会回 "has no method named" 错误包，SDK 内部已识别），调用方可据此做兼容降级：

```cpp
std::string server_version = state.GetServerVersion();
if (server_version.empty()) {
    // 旧版服务端或查询失败, 按不支持的接口集处理
} else {
    // 按 server_version 判断可用接口/策略
}
```

### 6.5 多客户端控制权仲裁

多个 `galileo-motion-sdk` 客户端实例同时连接同一台机器人时，通过**服务端分配令牌的独占仲裁**保证指令互不覆盖：

- **身份**：进程首次调用控制类接口时，SDK 自动向服务端 `RegisterClient` 申请唯一令牌（服务端分配，构造上唯一；服务端重启后旧令牌作废）。对用户透明，同进程所有 Client 共享一个身份。
- **独占**：`SetRobotControlMode("GalileoClientSdkControl")` 即"申请控制权"——空闲则绑定、自己则续约、被其他客户端持有时返回 false（服务端错误码 **-5**）。
- **过滤**：持有者之外的速度指令/控制 RPC 一律被服务端丢弃/拒绝（错误码 **-6**）；速度话题使用带令牌的 `sdk_control_user_command_v2`。
- **释放**：持有者 10s 无控制活动（看门狗）自动释放，此后需重新申请；也可主动调用 `ReleaseControl()` 显式安全释放。
- **急停例外**：`Passive()` 保持任何客户端可调用（安全优先）。
- **强制接管**：`ForceSetControlMode()` 越过 `-5` 直接夺权（服务端 FORCE 日志留痕），用于多客户端间的显式抢占。
- **权限判断**：`IsControlMine()` 实时查询本进程是否持有控制权。
- **兼容**：面对早期无令牌机制的服务端时自动降级为 legacy 模式。

```cpp
// 典型用法（与 C++ 示例一致）:
auto& state = ...;  // RobotStateClient
auto& sport = ...;  // SportClient
if (!state.SetRobotControlMode("GalileoClientSdkControl")) {
    // -5: 控制权被其他客户端持有, 可选择 ForceSetControlMode() 强制接管
}
if (state.IsControlMine()) {
    sport.Move({0.2, 0, 0});   // 只有持有者的指令会生效
}
```

| 新增服务端 RPC | 语义 | request / response |
|---|---|---|
| `RegisterClient` | 分配客户端令牌 | 客户端描述（`galileo-sdk\|<role>`）→ 十进制令牌串 |
| `ForceSetControlMode` | 强制夺取 SDK 控制权 | `token\|mode` → `0`/`-7`/`-8` |
| `IsControlOwner` | 查询持有者身份 | `token` → `0`/`-1`/`-7` |
| `ClientHeartbeat` | 刷新活跃窗口与 owner 10s 看门狗 | `token\|` → `0`/`-7` |
| `ReleaseControl` | 显式安全释放当前持有的 SDK 控制权 | `token\|` → `0`/`-6`/`-7` |
| `ReleaseGamepadOverride` | 显式解除物理手柄锁（远程恢复） | `token\|reason` → `0`/`-7` |

> 完整错误码与业务层处理建议见下文 **6.7 节**。

### 6.6 客户端身份与手柄定向交权

最新结构下 SLAM 和 APP 都是 SDK 客户端。SDK 支持在注册时上报角色，手柄按键可按角色把控制权定向交给对应客户端：

> **⚠️ 第三方接入重要提示（务必阅读）**
>
> - **`galileo-app`** 和 **`galileo-slam`** 为 **Galileo 官方 APP 与官方 SLAM 专用保留角色**，服务端会将其绑定到物理手柄定向交权（`UP+Y` / `RB+A`）及同角色活跃仲裁逻辑。
> - **第三方开发者 / 外部业务系统接入时严禁复用 `galileo-app` 或 `galileo-slam`！** 请务必在 `Init()` 之前设置自己独立的自定义角色名（例如 `"partner-nav"`、`"thirdparty-app"` 等），避免与官方 APP / SLAM 产生手柄误交权、控制权抢占或互相响应。

- **角色设置**：必须在 `Init()` / 第一次控制调用之前设置（进程级，同进程所有 Client 共享）：

```cpp
// 官方内部端使用保留角色:
// RobotStateClient::SetClientRole(RobotStateClient::kRoleSlam);  // 仅 Galileo 官方 SLAM
// RobotStateClient::SetClientRole(RobotStateClient::kRoleApp);   // 仅 Galileo 官方 APP

// 第三方接入请务必使用独立自定义角色:
RobotStateClient::SetClientRole("thirdparty-nav");
```

```java
// 第三方 Android 接入请使用独立自定义角色，切勿使用 RobotStateClient.ROLE_APP / ROLE_SLAM
GalileoRobotConfig.builder().clientRole("thirdparty-app")...
```

- **服务端重启自动重连与自动保活（增强）**：
  - 服务端（`GalileoMonitorManager`）重启后，旧令牌会返回 `-7`。SDK 收到 `-7` 后会**自动以原角色重新调用 `RegisterClient` 获取新令牌并重试当前 RPC**，客户端进程无需重启（服务端重启后控制模式会回到默认模式，客户端需按需重新 `SetRobotControlMode` / `ForceSetControlMode` 获取控制权）。
  - **全端默认内置 3s 自动心跳（用户零调用）**：无论是 C++ / ROS2（构造 `SportClient` 即自动开启，析构自动回收）还是 Android / APP（`GalileoRobot.create()` 自动开启，`robot.close()` 自动回收），业务层均**无需主动调用心跳接口或定时发送零速指令**；如需定制周期或关闭，仍可使用高级接口 `StartAutoHeartbeat(ms)` / `StopAutoHeartbeat()`。不再需要控制时可调用 `ReleaseControl()` 显式安全释放控制权。

- **注册**：`RegisterClient` 上报 `galileo-sdk|<role>`；不设置角色时保持旧格式 `galileo-sdk`，行为与旧版 SDK 完全一致。声明角色的客户端在 `Init()` 时即注册，无需等到首次控制调用。
- **手柄按键**：`RB+A` 交权给 `galileo-slam` 客户端；`UP+Y`（G20 `H+R2`，原网络 App 键）已改为 `GalileoApp`，交权给 `galileo-app` 客户端；`RB+B` 手柄接管。老 `GalileoNetworkAppControl` 动作不再保留，不再兼容老网络 App 按键控制。
- **物理优先**：手柄接管期间（`GalileoJoystickControl`），客户端的 `SetRobotControlMode` / `ForceSetControlMode` 返回 **`-8`**；解除方式：
  - 手柄按 `RB+A`（G20 `TopLeft+R1`）交权给 `galileo-slam`，或 `UP+Y`（G20 `H+R2`）交权给 `galileo-app`；
  - 手柄离线超过 2s 自动解除（避免无手柄时永久锁死）；
  - 远程/无手柄场景调用 `SportClient::ReleaseGamepadOverride(reason)`（需服务端 ≥ 1.3.1，只清锁，随后仍需 `ForceSetControlMode()` 进入 SDK）；
  - 已处于遥控模式时再次按接管组合键**不会**重复上锁，只提示交权键。
- **同角色多客户端**：当前 owner 角色匹配则保持；否则取最近注册/活动的一个；其余客户端返回 `-5`。交权后允许 `ForceSetControlMode` 抢占。
- **身份查询**：`GetControlIdentity()` 返回 `"mode|role"`，例如 `"GalileoClientSdkControl|galileo-slam"`、`"GalileoJoystickControl|gamepad"`；旧服务端返回空串。

```cpp
std::string identity = state.GetControlIdentity();
if (identity == "GalileoClientSdkControl|galileo-slam") {
    // 本角色正在控制
}
```

### 6.7 心跳保活、重启自愈接入方式与错误码速查

#### 核心机制
1. **控车静止期 10s 看门狗保活（无需再定时发 `move(0,0,0)`）**：服务端已将**在线看门狗（10s）**与**速度安全急停（1s）**解耦——停发速度 `1s` 后服务端自动将底盘速度归零，但**不会释放控制权、不会报 Offline 告警**；只要每 `3s` 维持心跳，控制权即可持续保持，老代码中 100ms 定时发零速指令的保活循环可直接删除。
2. **非控车期 120s 活跃窗口维持**：即使未切入 SDK 控车模式，后台 `3s` 心跳也会持续刷新 `last_seen`，保证物理手柄按 `UP+Y` / `RB+A` 定向交权时能正确识别在线客户端。
3. **服务端重启 `-7` 自动重注册**：车端 `GalileoMonitorManager` 重启后旧令牌返回 `-7`，SDK 收到 `-7` 后会**自动以原角色重新调用 `RegisterClient` 换取新令牌并重试当前 RPC**（客户端进程无需重启；服务端重启后会回到默认手柄模式，业务侧按需重新切入 SDK 控制即可）。
4. **并发线程安全**：SDK 底层已通过 `ClientToken::CallRpc()` 对非线程安全的 ZMQ `REQ` 套接字做统一串行保护，后台自动心跳线程与业务控制线程可安全并发调用各类 RPC。

#### Android / APP 端接入模板（默认已开启 3s 自动心跳）

```java
// 1. 建立连接（默认 autoHeartbeat=true, heartbeatIntervalMs=3000，无需业务层自建心跳线程）
GalileoRobotConfig config = GalileoRobotConfig.builder()
        .robotIp("192.168.144.130")
        // 官方 APP 使用 RobotStateClient.ROLE_APP；
        // ⚠️ 第三方 Android 二开严禁复用 ROLE_APP / ROLE_SLAM，请改为自定义角色如 "partner-app"
        .clientRole(RobotStateClient.ROLE_APP)
        .build();

GalileoRobot robot = GalileoRobot.create(context, config);

// 2. 需要控车时申请控制权（冲突时可调 forceSetControlMode() 抢占）
if (robot.getStateClient().enterSdkControl()) {
    robot.getSportClient().standUp();
    // 移动时发送 move(vx, vy, vyaw)；静止时调一次 stopMove() 或直接停发即可
}

// 3. 检测服务端是否重启或被抢权：若 isControlMine() 为 false，直接重新 enterSdkControl() 即可
//    （底层令牌已由自动心跳自动重注册完成，无需重启 App）

// 4. 不再控车时显式释放控制权（幂等，不干扰其他客户端）
robot.getSportClient().releaseControl();

// 5. 断开连接时自动停止后台心跳线程并释放资源
robot.close();
```

#### C++ / ROS2 二开接入模板

```cpp
// 1. 初始化前设置独立自定义角色（⚠️ 第三方严禁使用 kRoleApp / kRoleSlam）
galileo::robot::e1::RobotStateClient::SetClientRole("thirdparty-ctrl");

galileo::robot::e1::RobotStateClient robot_state(service_client, core);
galileo::robot::e1::SportClient robot_control(service_client, core);
robot_state.Init();

// 注: SportClient 构造时已自动开启内置 3s 后台心跳（保活 + 120s 活跃维持 + 服务端重启 -7 自动重注册），
//     析构 ~SportClient() 自动安全停止，用户无需主动调用 StartAutoHeartbeat() 或 Heartbeat()！

// 2. 申请控制权并控车（静止期无需持续发 StopMove()）
if (robot_state.SetRobotControlMode("GalileoClientSdkControl")) {
    robot_control.StandUp();
    robot_control.RealtimeMotionControl();
}

// 3. 退出控车时显式释放控制权
robot_control.ReleaseControl();
```

#### 常用错误码与业务层处理建议

| 返回码 | 含义 | 业务层建议处理 |
|---|---|---|
| `0` | 成功 | 正常继续 |
| `-5` | 控制权被其他 SDK 客户端占用 | 提示当前被占用（可调 `GetControlIdentity()` 查看谁在控），如需强夺调用 `ForceSetControlMode()` |
| `-6` | 非 owner 请求（含服务端重启后回到默认手柄模式，或无令牌 legacy 请求在 owner 存在时） | 重新调用 `SetRobotControlMode("GalileoClientSdkControl")` 申请控制权 |
| `-7` | 令牌非法/未注册（如服务端刚重启） | **SDK 内部已自动重注册并重试一次**；仅当服务端仍在启动中才会透出，稍后重试即可 |
| `-8` | 物理手柄接管锁激活（物理优先，拒绝所有客户端切控/Force） | 提示手柄正在接管；需手柄按交权键，或远程运维先调 `ReleaseGamepadOverride(reason)` 解锁后再接管 |
| `-1` | 网络/RPC 超时或旧版服务端不支持该接口 | 检查网络连接、服务端进程状态或服务端版本 |
| `-2` / `-3` / `-4` | 参数非法/状态不支持等底层控制错误 | 沿用原服务端动作/模式切换错误语义，检查目标动作或策略名 |
| `-9` | 服务端配置禁用、只读链路、机型无此硬件能力或 MCU3 未就绪 | 先通过 `GetRobotCapabilities()` 判断 `supported && allowed` 再下发控制 |
| `-10` | 外设尚未切换至 `"custom"` 自定义策略 | 先调用 `SetFanControlMode("custom")` 或 `SetLedControlMode("custom")` |
| `-11` | 外部传感器未接入/离线，或系统状态机未就绪 | 检查 `device_present` / `GetExternalSensors()`，确认硬件在线后再下发 |
| `-12` | 目标故障不可清除（活跃物理危险或需硬件复位） | 先排除物理急停/硬件故障源，必要时执行整机断电复位 |

### 6.8 MCU3 外设控制、温控挡位与上位机硬急停

以下接口均**不校验运动控制权**（任意已连接客户端均可按服务端策略调用，具体受机型硬件能力与服务端配置约束）：

| 接口（`SportClient`） | 说明 | 服务端要求 |
| :--- | :--- | :---: |
| `SetLightControl(bool on)` | 补光灯开关（MCU3 `0x41`） | ≥ 1.4.0 |
| `SetFanControlMode("default" \| "custom")` | 切换风扇策略：`"default"` 温控接管 / `"custom"` SDK 自定义 | ≥ 1.4.0 |
| `SetFanDefaultProfile("quiet" \| "balanced" \| "performance")` | 切换 `default` 温控策略子挡位（静音 / 均衡 / 强冷），掉电持久化 | ≥ 1.5.5 |
| `SetFanDuty(int16_t ch1_pct, int16_t ch2_pct)` | 设置两路风扇占空比（`0~100%`，`-1` 保持不变，需先切 `custom`；≥ 1.5.5 支持掉电持久化） | ≥ 1.4.0 |
| `SetFanPower(bool on)` | 风扇总电源开关（需先切 `custom`） | ≥ 1.4.0 |
| `SetLedControlMode("default" \| "custom")` | 切换 RGB 指示灯策略：`"default"` 系统状态机控灯 / `"custom"` 自定义 | ≥ 1.4.0 |
| `SetLedColor(r, g, b, period_ms, mode)` | 设置 RGB 亮度（`0~100`）、周期（`≥ 100ms`）与模式（`0` 常亮 / `1` 闪烁 / `2` 呼吸；≥ 1.5.5 掉电持久化） | ≥ 1.4.0 |
| `SetRadarPower(bool on)` | 雷达电源开关（MCU3 `0x50`） | ≥ 1.4.0 |
| `ResetImu()` / `ResetMcu()` | IMU 硬件复位 / MCU3 软件复位（高危操作，USB 将短暂断连） | ≥ 1.4.0 |
| `SetHardwareEstop(bool enable, const std::string& source = "sdk")` | 上位机硬急停触发/解除（MCU3 `0x45`），`source` 支持 `"sdk"` / `"web"` / `"joystick"`，同步联动 `McuBoardStatus::estop_source` | ≥ 1.5.3 |

### 6.9 自适应外部传感器（RTK / UWB / 4G-GPS）

> **v1.6.0 升级说明**：旧版 `GetRobotGgaData()` / `GetRobotRmcData()`（含 Android `RobotGgaData` / `RobotRmcData`）已移除，统一升级为支持插拔自适应检测与多源切换的 `RobotGnssData` / `RobotUwbData`。当外设未接入或通信超时，`device_present == 0` 且 `device_state == 0 (NOT_PRESENT)`。

- **读取接口（`RobotStateClient`）**：`GetRobotGnssData()`（当前主源，默认 RTK 优先）、`GetRobotRtkData()`、`GetRobotGpsData()`、`GetRobotGnssSystemData()`、`GetRobotUwbData()`、`GetExternalSensors()`；Android 对应 `RobotStateClient.getRobotGnssData()`。
- **下行控制（`SportClient`，免运动控制权）**：
  - GNSS 源与独立 GPS：`SetGnssSource("rtk"|"gps"|"auto")`（目标源离线返回 `-11` 并保持当前源不变）、`SetGpsPower(enable)`；
  - RTK 配置：`SetRtkDiffLink(mode, save_and_reboot)`、`SetRtkNtripConfig(...)`、`SetRtk4gEnable(...)`、`SetRtkMessageRate(msg, interval_sec, port)`（最高 10Hz / `≥ 0.1s`）、`ActivateRtkAccount(...)`、`SaveRtkConfig()`、`RebootRtk()`、`SendRtkCommand(raw_cmd, resp)`；
  - UWB 配置：`SetUwbRanging(enable, session_id)`、`SetUwbSentry(cmd)`、`SetUwbStartMode(mode)`、`SetUwbPositionOutput(mode)`、`SwitchUwbTarget(...)`、`SetUwbOffsets(angle_deg, dist_cm)`、`RebootUwb()`；
  - 通用扩展入口：`ControlExternalSensor(sensor_id, action, params_json, response_out)`。

### 6.10 动态能力发现、系统健康与过温诊断

- **动态能力发现（≥ 1.5.1）**：调用 `GetRobotCapabilities()` 或 `GetRobotCapabilitiesJson()` 获取机型标识、各 MCU 外设 `supported`/`allowed` 权限及已配置的扩展传感器清单，便于上层业务按机型自适应展示与控制。
- **系统状态机与清错（≥ 1.5.2）**：调用 `GetSystemStatusJson()` 获取生命周期阶段（`booting`/`ready`/`degraded`/`fault`/`estop`）、安全标志、子系统在线状态及活跃故障明细；对可恢复/已锁存故障调用 `SportClient::ClearSystemFault(item_id)`（传空串清除全部可清除故障）。
- **关节过温明细（≥ 1.5.4）**：调用 `GetJointOverTempStatus()` 获取全量关节名称、最高温及触发过温保护的电机与驱动板明细列表（`overtemp_motors` / `overtemp_drivers`）。

## 7. 示例程序
查看 [examples/](examples/) 目录了解更多的使用示例
注意：使用前请确认配置文件（yaml）的目标IP并进行修改后使用

### E1 示例划分
- `examples/e1/normal`：原生 SDK 控制示例，直接使用 SDK 查询状态并执行运动控制。
- `examples/e1/ros2`：ROS2 桥接示例，订阅 `geometry_msgs/msg/Twist` 消息并转发到底盘控制接口。

### C1 示例划分
- `examples/c1/normal`：原生 SDK 控制示例，接口与 `e1` 保持一致，可直接查询状态并执行运动控制。
- `examples/c1/ros2`：ROS2 桥接示例，桥接能力与 `e1` 保持一致，订阅 `geometry_msgs/msg/Twist` 消息并转发到底盘控制接口。

### E1 运行方式
```bash
# normal 示例
./galileo_sdk/launch/normal/galileo_e1_sdk.launch.sh -i <robot_ip> -c true -n 3

# ROS2 桥接示例
./galileo_sdk/launch/ros2/galileo_e1_ros2_bridge.launch.sh \
	-i <robot_ip> \
	-c true \
	-t /cmd_vel \
	-d 0
```

### C1 运行方式
```bash
# normal 示例
./galileo_sdk/launch/normal/galileo_c1_sdk.launch.sh -i <robot_ip> -c true -n 3

# ROS2 桥接示例
./galileo_sdk/launch/ros2/galileo_c1_ros2_bridge.launch.sh \
	-i <robot_ip> \
	-c true \
	-t /cmd_vel \
	-d 0
```

ROS2 示例需要本机已安装 ROS2，并在启动时额外指定 ROS2 环境参数，例如 `ROS_DOMAIN_ID`、topic、node name 或 overlay setup。

normal 示例中的 `-n` / `--loop-count` 用于配置整套运动指令的执行次数；执行完成后程序会持续发送停止命令，直到手动结束进程。`c1` 与 `e1` 当前使用相同的机器人状态与运动控制接口。

## 8. 许可证
本项目采用 [MIT License](LICENSE) 授权

## 9. 联系方式
如有问题，请联系项目维护者或提交 Issue

## 10. SDK版本说明
| SDK版本 | 发布日期 | 主要更新内容 |
|---------|------------|----------------------|
| v1.6.5  | 2026-12-16 | 新增默认风扇温控子挡位控制 `SetFanDefaultProfile("quiet"\|"balanced"\|"performance")` 与查询 `GetFanDefaultProfile()`；`McuBoardStatus` 新增温控模式、SoC 温度及前后区主导热源遥测；配合服务端 ≥ 1.5.5 支持默认挡位、自定义风扇转速与自定义 RGB 灯效掉电持久化 |
| v1.6.4  | 2026-12-15 | 新增关节电机与驱动板过温明细查询 `GetJointOverTempStatus()`（`JointOverTempStatus` / `OverTempJointInfo`），支持定位具体过温关节名称、温度与阈值（服务端 ≥ 1.5.4，旧版自动降级） |
| v1.6.3  | 2026-12-15 | 新增上位机硬急停接口 `SetHardwareEstop(enable, source)`（MCU3 `0x45`，免运动控制权）；`McuBoardStatus` 新增 `host_estop_active`、`physical_estop_active` 与 `estop_source`（区分手柄/网页/SDK/硬件急停来源，服务端 ≥ 1.5.3） |
| v1.6.2  | 2026-12-15 | 新增系统状态机健康查询 `GetSystemStatusJson()` 与可恢复故障清除接口 `ClearSystemFault(item_id)`；新增错误码 `-12`（故障不可清除）；服务端 ≥ 1.5.2 |
| v1.6.1  | 2026-12-14 | 新增整机动态能力发现 `GetRobotCapabilities()` / `GetRobotCapabilitiesJson()`，并在 `McuBoardStatus` 中暴露 `cap_*` 硬件能力标记，支持按机型自适应外设控制（服务端 ≥ 1.5.1，旧版自动降级） |
| v1.6.0  | 2026-12-14 | **【破坏性变更】**重构自适应外部传感器（RTK / UWB / 独立 4G-GPS）：移除旧版 `GetRobotGgaData()` / `GetRobotRmcData()` / `GpsStatusData` 及 Android `RobotGgaData` / `RobotRmcData`，新增 `GetRobotGnssData()` / `GetRobotRtkData()` / `GetRobotGpsData()` / `GetRobotGnssSystemData()` / `GetRobotUwbData()` / `GetExternalSensors()` 与全套下行控制接口；Android 同步提供 `getRobotGnssData()`（`RobotGnssData`）；新增错误码 `-11`；清理 11 个未使用的历史 LCM 头文件（服务端 ≥ 1.5.0） |
| v1.5.0  | 2026-12-12 | 新增 MCU3 主板状态查询 `GetMcuBoardStatus(refresh)` 与全套外设控制接口（补光灯、两路风扇策略/占空比/电源、RGB 指示灯策略/颜色、雷达电源、IMU/MCU 复位）；新增错误码 `-9`（配置禁用/无能力）与 `-10`（未开启自定义策略）；服务端 ≥ 1.4.0 |
| v1.4.6  | 2026-12-10 | 开源首版发布：支持 C1 / C1W / E1 / E1W / X1W 机型（C++ / ROS 2 / Android）；涵盖运动控制（动作透传与策略切换）、多客户端令牌仲裁与角色隔离、内置 3s 自动心跳与服务端重启 `-7` 无感重连、显式释放控制权 `ReleaseControl()`，以及 100Hz/1kHz 状态遥测订阅与中英文现代 API 文档站 |

# Robot Control SDK

## 1. 仓库概述
此仓库是用于控制机器人运动和获取机器人状态的软件开发工具包。

## 2. 功能特性
- 实时控制机器人运动（前进、后退、转向等）
- 获取机器人当前位置、速度、电池状态等信息
- 支持多种通信协议与机器人硬件交互
- 提供友好的API接口供上层应用调用

## 3. 目录结构
```
.
├── include/           # 头文件目录
├── src/               # 源代码目录
├── examples/          # 示例代码
├── scripts/           # 脚本目录
│   ├── build/         # 构建脚本
│   └── launch/        # 公共脚本
├── CMakeLists.txt     # 构建配置文件
└── README.md          # 说明文档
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

### Android 交叉编译（v1.2.0+）

前置依赖：Android NDK r27+（默认查找 `~/Android/Sdk/ndk/android-ndk-r27c`）、
`thirdparty/lib/android/<ABI>/libHermesMM.so` 已就位（由 HermesMM 仓
`scripts/build_android.sh` 产出的安卓版 1.1.0+ 拷入）。

```bash
./script/build/build_android.sh arm64-v8a   # 或 x86_64 / all
# 产物: build/android-out/<ABI>/ 下 libgalileo_sdk.so + libHermesMM.so +
#       e1/c1_robot_control 可执行档（NDK 交叉编译的 CLI 验证程序）
```

### APK 安装到安卓设备（Demo App，v1.2.0+）

前置依赖：adb（本机位于 `~/Android/Sdk/platform-tools/`，建议加入 PATH）；
手机开启「开发者选项 → USB 调试」并用 USB 连接电脑，`adb devices` 中可见设备。

```bash
# 1. 构建 APK（全流程: so -> JNI -> AAR/APK, 已有产物时增量）
./script/build/build_android.sh arm64-v8a        # 真机用 arm64-v8a, 模拟器用 x86_64
# APK 产物: android/demo-app/build/outputs/apk/debug/demo-app-debug.apk

# 2. 安装到设备（-r 覆盖安装并保留应用数据）
adb install -r android/demo-app/build/outputs/apk/debug/demo-app-debug.apk

# 3. 启动 Demo App
adb shell am start -n com.galileo.robot.sdk.demo/.MainActivity

# (可选) 卸载
adb uninstall com.galileo.robot.sdk.demo
```

说明：
- 手机需与机器人同网段，App 内填入机器人 IP 后连接（yaml 配置由 App 自动生成到应用目录）。
- 排查问题用 `adb logcat` 看 Java 层日志/崩溃；HermesMM 的 C++ 日志走 std::cout，不会进 logcat。
- 不装 App 的纯命令行验证方式见下一节「adb 直连真机功能验证」。

### adb 直连真机功能验证（无需 APK/界面）

```bash
# 手机连接电脑（adb devices 可见）且与机器人同网段后：
./script/build/push_android_test.sh <机器人IP> [arm64-v8a|x86_64] [e1|c1] [--push-only]
# 脚本自动推送 so/可执行档/配置到 /data/local/tmp/galileo/ 并在 adb shell 中运行，
# 体验与 Linux 主机运行 normal 示例一致；adb shell 进程可直接使用网络，无需 App 权限
```

## 6. API 文档
核心 C++ 头文件参考：[sport_client.hpp](include/galileo/robot/e1/sport/sport_client.hpp)、[robot_state_client.hpp](include/galileo/robot/e1/robot_state/robot_state_client.hpp)、[client_token.hpp](include/galileo/robot/client/client_token.hpp)；Android 接口参考 [android/galileo-robot-sdk](android/galileo-robot-sdk/src/main/java/com/galileo/robot/sdk/)。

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
| `int32_t Recovery();` | **摔倒恢复**（v1.3.0 新增，与 `Passive()`/`StandUp()` 同级） |
| `int32_t SetRobotPolicy(const std::string& policy);` | 下发运动策略，`policy` 取值见 6.3 对照表 |
| `int32_t SetRobotAction(const std::string& action);` | 动作透传（mc_desired_group 通道，与 SetRobotPolicy 策略通道相互独立），`action` 与手柄动作一致：passive / joint_default / joint_down / rl_control / rl_control_recovery 等，以运控侧支持为准（需服务端 ≥ 1.2.0） |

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
| `std::string GetSdkVersion();` | SDK 自身版本号 |
| `std::string GetServerVersion();` | 机器人服务端版本号（v1.3.0 新增），用于版本兼容判断 |
| `lcm_types::UserCommandScaleData GetUserCommandScale();` | 运动控制速度缩放系数（v1.3.0 新增，服务端 1kHz 透传） |
| `lcm_types::JointStateData GetJointState();` | 关节状态：位置/速度/力矩（v1.3.0 新增，服务端 1kHz 透传） |
| `lcm_types::ImuData GetImuData();` | IMU：加速度/角速度/四元数（v1.3.0 新增，服务端 1kHz 透传） |
| `lcm_types::UserCommandData GetJoystickValue();` | 摇杆处理后速度：x/y/yaw（v1.4.0 新增，服务端按摇杆频率 100Hz 广播） |

以上三个 1kHz 接口的数据由机器人服务端从运动控制侧订阅后原样透传（话题 `sdk_status_user_command_scale` / `sdk_status_joint_state` / `sdk_status_imu`），getter 返回**最新一帧快照**；服务端尚未开始广播时返回默认构造值（不阻塞）。

`GetJoystickValue()` 返回**摇杆处理后速度**（缩放/死区/低通/限幅之后、与下发运控一致的值），由服务端摇杆节点按摇杆频率（100Hz）在话题 `sdk_status_joystick` 广播；摇杆离线时停止广播，getter 保留最后一帧快照。Java 侧对应 `RobotStateClient.getJoystickValue()`（返回 `JoystickValue` model）。

**性能提示（移动端必读，v1.4.1）**：`sdk_status_joint_state` / `sdk_status_imu` / `sdk_status_user_command_scale` 三路 1kHz 话题合计约 **2MB/s 下行流量**。安卓端若默认订阅，WiFi 链路排队会导致**速度指令与 RPC 出现秒级波动延迟（实测 1~5s）**，同时 3kHz 回调的 LCM 反序列化占用手机可观 CPU——因为 zenoh 上下行共享同一条 TCP 连接与空口，下行洪流会把上行小指令压在队列后面。因此：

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

### 6.5 多客户端控制权仲裁（v1.4.0，需服务端 ≥ 1.1.0）

多个 galileo_robot_sdk 实例（不同设备）同时控制同一台机器人时，指令会互相覆盖导致数据混乱。v1.4.0 引入**服务端分配令牌的独占仲裁**：

- **身份**：进程首次调用控制类接口时，SDK 自动向服务端 `RegisterClient` 申请唯一令牌（服务端分配，构造上唯一；服务端重启后旧令牌作废）。对用户透明，同进程所有 Client 共享一个身份。
- **独占**：`SetRobotControlMode("GalileoClientSdkControl")` 即"申请控制权"——空闲则绑定、自己则续约、被其他客户端持有时返回 false（服务端错误码 **-5**）。
- **过滤**：持有者之外的速度指令/控制 RPC 一律被服务端丢弃/拒绝（错误码 **-6**）；速度话题改用带令牌的 `sdk_control_user_command_v2`。
- **释放**：持有者 10s 无控制活动（看门狗）自动释放，此后需重新申请；持有者切出到其他模式亦释放。
- **急停例外**：`Passive()` 保持任何客户端可调用（安全优先）。
- **强制接管**：`ForceSetControlMode()` 越过 -5 直接夺权（服务端 FORCE 日志留痕），用于多 App 间的显式抢占。
- **权限判断**：`IsControlMine()` 实时查询本进程是否持有控制权。
- **兼容**：旧版服务端（< 1.1.0）自动降级 legacy 模式（无令牌、旧话题），行为与 v1.3.0 完全一致。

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

### 6.6 客户端身份与手柄定向交权（v1.4.3，需服务端 ≥ 1.3.0）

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
| v1.0.0  | 2025-12-15 | SDK初版发布           |
| v1.0.1  | 2025-12-17 | 添加GPS数据获取接口    |
| v1.0.2  | 2025-12-17 | 支持aarch64架构       |
| v1.0.3  | 2026-03-31 | 支持ROS2桥接功能      |
| v1.0.4  | 2026-04-16 | 支持C1系列产品      |
| v1.0.5  | 2026-06-18 | zenoh通讯替代lcm通讯      |
| v1.1.0  | 2026-06-23 | 状态数据pub/sub传输（100Hz）、添加关节温度监控 |
| v1.1.1  | 2026-07-21 | 修复与 rmw_zenoh 共存段错误 |
| v1.2.0  | 2026-08-20 | 支持 Android 交叉编译（arm64-v8a/x86_64）与 adb 真机功能验证 |
| v1.3.0  | 2026-09-07 | 支持 C1W/E1W/X1W 机型；新增摔倒恢复接口 Recovery()；新增服务端版本查询 GetServerVersion()（旧版服务端兼容返回空串）；新增 1kHz 高频状态透传接口（速度缩放/关节状态/IMU）；补充策略名称与数字码对照表；Android JNI/Java 同步 |
| v1.4.0  | 2026-09-15 | 多客户端控制权仲裁：服务端分配令牌（RegisterClient 自动注册）、强制切换 ForceSetControlMode()、权限判断 IsControlMine()；速度指令改用带令牌的 sdk_control_user_command_v2 话题；新增摇杆值获取 GetJoystickValue()（服务端按摇杆频率 100Hz 广播）；修复退出段错误与 Ctrl+C 崩溃；旧版服务端自动降级兼容 |
| v1.4.1  | 2026-09-23 | 修复安卓端运动/RPC 秒级波动延迟 | 根因：SDK 无条件订阅三路 1kHz 高频话题（joint_state/imu/scale，合计 ~2MB/s 下行），WiFi 链路排队导致上行速度指令与 RPC 延迟 1~5s 波动、手机 CPU 被反序列化占用。修复：高频订阅改为按需开启——Java `subscribeHighRateData`（**默认 false**），C++ `Init(bool)`（默认 true 保持示例行为不变） |
| v1.4.2  | 2026-10-16 | 新增动作透传接口 `SetRobotAction()`（mc_desired_group 通道，与 SetRobotPolicy 策略通道相互独立）；服务端将 StandUp/StandDown/RealtimeMotionControl/Recovery/SetRobotAction 收敛为同一动作透传实现（旧 RPC 方法名保留注册兼容旧版 SDK，Passive 急停免鉴权特例不变），服务端版本升至 1.2.0；**SDK 侧 StandUp/StandDown/RealtimeMotionControl/Recovery 内部改走 SetRobotAction 通道（需服务端 ≥ 1.2.0，Passive 仍走专用免鉴权通道）**；Android JNI/Java 同步 |
| v1.4.3  | 2026-11-09 | 新增客户端角色 `galileo-slam`/`galileo-app`（`SetClientRole`，注册时上报），手柄 RB+A/RB+Y 按角色定向交权；新增控制身份查询 `GetControlIdentity()`；物理手柄接管期间客户端改模式/Force 返回 `-8`；需服务端 ≥ 1.3.0 |
| v1.4.4  | 2026-11-09 | 同步服务端电池类型变更：`BatteryStatusData` 温度/电芯电压改为变长数组（`temperature_count`/`battery_cell_count`），新增 `cell_balance_status` 与 `battery_model` 字段；修复旧类型哈希不匹配导致电池状态订阅无法解码（`GetChargePercentage()` 退回 RPC 报错）；Android Java `BatteryStatus` 增加对应字段，数组长度改为按实际下发；示例同步 |
| v1.4.5  | 2026-11-18 | 修复物理手柄锁死风险：手柄离线超过 2s 自动解除物理锁；新增显式恢复接口 `ReleaseGamepadOverride(reason)`（需服务端 ≥ 1.3.1，服务端记录调用令牌与原因审计日志）；`ForceSetControlMode()` 错误码原样透传（可区分 -5 被占用 / -7 令牌非法 / -8 物理手柄接管）；服务端角色表跟随客户端注册表清理，无活跃角色客户端时自动复位物理锁；同一接管组合键在已处于遥控模式时不再重复上锁（仅提示交权键）；Android JNI/Java 同步 |
| v1.4.6  | 2026-11-18 | 新增客户端心跳 `SportClient::Heartbeat()`（需服务端 ≥ 1.3.2；Android JNI/Java 同步）。角色客户端在非控制状态每 5s 心跳一次，服务端据此维护活跃时间；手柄定向交权只选择活跃窗口（120s）内的客户端，避免把控制权交给已退出的进程。ROS2 wrapper 已内置周期心跳 |

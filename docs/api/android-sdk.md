# Android Java SDK

- **包名**：`com.galileo.robot.sdk`
- **原生库**：`arm64-v8a` / `x86_64`（`libgalileo_jni.so` + `libgalileo_sdk.so` + `libHermesMM.so`）
- **源码位置**：`android/galileo-robot-sdk/src/main/java/com/galileo/robot/sdk/`

## 1. 连接配置 `GalileoRobotConfig`

通过 `GalileoRobotConfig.builder()` 构建连接配置：

| Builder 方法 | 类型 | 默认值 | 说明 |
| :--- | :--- | :--- | :--- |
| `robotIp(String)` | `String` | **必填** | 机器人 IP 地址（手机须与机器人同网段） |
| `zenohPort(int)` | `int` | `7450` | Zenoh 数据面端口 |
| `zmqPort(int)` | `int` | `5555` | ZMQ 控制面 RPC 端口 |
| `subscribeHighRateData(boolean)` | `boolean` | `false` | 是否订阅 3 路 1kHz 高频流（约 2 MB/s）；移动端非必要请保持 `false` |
| `clientRole(String)` | `String` | `""` | 客户端角色。⚠️ 第三方 App **严禁使用** `RobotStateClient.ROLE_APP` / `ROLE_SLAM`，请传入自定义角色名 |
| `autoHeartbeat(boolean)` | `boolean` | `true` | 是否启用底层内置自动心跳（默认开启，无需业务层编写心跳线程） |
| `heartbeatIntervalMs(int)` | `int` | `3000` | 自动心跳周期（毫秒，范围 `500~30000`） |

## 2. 入口类 `GalileoRobot`

实现 `AutoCloseable`，内部管理 `HermesMMCore`、事件泵线程与原生对象生命周期：

```java
GalileoRobotConfig config = GalileoRobotConfig.builder()
        .robotIp("192.168.144.130")
        .clientRole("partner-app")  // 第三方自定义角色
        .build();

try (GalileoRobot robot = GalileoRobot.create(context, config)) {
    RobotStateClient state = robot.getStateClient();
    SportClient sport = robot.getSportClient();
    // ...
} // 自动停止心跳、事件泵并释放 native 资源
```

::: warning 线程规范
- 状态 getter（如 `getBatteryStatus()`、`getRobotControlMode()`）仅读取本地缓存，非阻塞；
- 控制/模式 RPC（`enterSdkControl()`、`standUp()`、`forceSetControlMode()`、`releaseControl()` 等）涉及网络同步调用，请在**后台线程 / 协程**中执行，避免阻塞 Android 主线程（UI 线程）。
:::

## 3. `SportClient`（运动控制）

| 方法 | 说明 | 返回值 |
| :--- | :--- | :--- |
| `int standUp()` | 站立 | `0` 成功，负值为错误码 |
| `int standDown()` | 趴下 | `0` 成功，负值为错误码 |
| `int realtimeMotionControl()` | 进入实时运动控制 | `0` 成功，负值为错误码 |
| `int recovery()` | 摔倒恢复 | `0` 成功，负值为错误码 |
| `int passive()` | 被动/急停（关节泄力，免鉴权） | `0` 成功，`-1` 失败 |
| `int move(float vx, float vy, float vyaw)` | 速度控制（建议运动期间 10Hz 发送；停发 `1s` 后车端自动归零） | `0` 成功 |
| `int stopMove()` | 发送零速指令 | `0` 成功 |
| `int setRobotAction(String action)` | 动作透传（`passive` / `joint_default` / `joint_down` / `rl_control` / `rl_control_recovery` 等） | `0` 成功，负值为错误码 |
| `int setRobotPolicy(String policy)` | 切换运动策略（见[策略对照表](/api/policies-and-errors#策略名称与数字码对照表)） | `0` 成功，负值为错误码 |
| `int forceSetControlMode()` | 强制接管 SDK 控制权（`-8` 表示物理手柄接管中） | `0` / `-5` / `-7` / `-8` / `-1` |
| `int releaseControl()` | 显式安全释放控制权（幂等，不干扰其他客户端） | `0` / `-6` / `-7` / `-1` |
| `int releaseGamepadOverride(String reason)` | 显式解除物理手柄锁（支持无参重载） | `0` / `-7` / `-1` |
| `boolean isControlMine()` | 查询本 App 是否持有控制权 | `true` / `false` |
| `long getClientToken()` | 查询本进程服务端分配令牌 | 令牌值（`0` 为 legacy 模式） |
| `int heartbeat()` | 手动心跳（高级接口，默认已内置自动执行） | `0` / `-7` / `-1` |
| `void startAutoHeartbeat([int intervalMs])` | 调整自动心跳周期（默认已启动 `3000ms`） | `void` |
| `void stopAutoHeartbeat()` | 停止自动心跳 | `void` |
| `boolean isAutoHeartbeatRunning()` | 查询自动心跳运行状态 | `true` / `false` |

## 4. `RobotStateClient`（状态与模式）

| 方法 | 返回类型 | 说明 |
| :--- | :--- | :--- |
| `enterSdkControl()` | `boolean` | 便捷方法：切入 `GalileoClientSdkControl` |
| `restoreJoystickControl()` | `boolean` | 便捷方法：切回 `GalileoJoystickControl` |
| `setRobotControlMode(String mode)` | `boolean` | 设置目标控制模式 |
| `isControlMine()` | `boolean` | 查询当前是否持有 SDK 控制权 |
| `getControlIdentity()` | `String` | 查询当前控制身份 `"mode\|role"` |
| `getSdkVersion()` / `getServerVersion()` | `String` | 查询 SDK / 服务端版本号 |
| `getChargeState()` / `getChargePercentage()` | `boolean` / `float` | 充电状态 / 剩余电量百分比 |
| `getBatteryStatus()` | `BatteryStatus` | 电池完整信息（电压、电流、电芯、温度、均衡、型号） |
| `getRobotSystemErrorCode()` / `getRobotBatteryErrorCode()` | `int` | 整机错误码 / 电池错误码 |
| `getRobotControlMode()` / `getRobotMotionStatus()` | `String` | 当前控制模式 / 运动状态 |
| `getRobotPolicyStatus()` | `int` | 当前策略数字码 |
| `getRobotGnssData()` | `RobotGnssData` | GNSS / RTK 定位数据（v1.6.0 起取代旧 `getRobotGgaData()`/`getRobotRmcData()`，含 `devicePresent`、`presenceState`、`fixValid`、`fixQuality`、`source`、`vendor`、`model`、`latitude`、`longitude`、`altitude`、`numSatellites`、`speedKnots`、`headingDeg`） |
| `getJointTemperature()` | `JointTemperature` | 关节驱动器与电机温度 |
| `getJoystickValue()` | `JoystickValue` | 遥控器处理后速度 |
| `getUserCommandScale()` / `getJointState()` / `getImuData()` | 对应 Model | 1kHz 高频状态（需 `subscribeHighRateData(true)`） |

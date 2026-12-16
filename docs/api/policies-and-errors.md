# 支持机型、策略码与错误码

## 支持机型

| 机型 | C++ 命名空间 | 头文件目录 | 说明 |
| :--- | :--- | :--- | :--- |
| **C1** | `galileo::robot::c1` | `galileo/robot/c1/...` | 复用 E1 实现，接口一致 |
| **C1W** | `galileo::robot::c1w` | `galileo/robot/c1w/...` | 轮足系列，复用 E1 实现 |
| **E1** | `galileo::robot::e1` | `galileo/robot/e1/...` | 基础实现 |
| **E1W** | `galileo::robot::e1w` | `galileo/robot/e1w/...` | 轮足系列，复用 E1 实现 |
| **X1W** | `galileo::robot::x1w` | `galileo/robot/x1w/...` | 轮足系列，复用 E1 实现 |

## 策略名称与数字码对照表

- 下发策略：`SportClient::SetRobotPolicy("<policy_name>")`
- 查询当前策略数字码：`RobotStateClient::GetRobotPolicyStatus()`
- 摔倒恢复推荐使用专用接口 `SportClient::Recovery()`。

| 动作 | 策略名称 | C1 | C1W | E1 | E1W | X1W |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: |
| 默认 | `default` | | | `10000/10001` | | |
| 站立 | `stand` | | `10010/10011` | | `10010/10011` | |
| 高速 | `fast` | | | `10020/10021` | | |
| 高台 | `high_platform` | | | `10030/10031` | | |
| 摔倒恢复 | `recovery` | | | `10040/10041` | | |
| 跳跃 | `jump` | | | `10050/10051/10052` | | |
| 匍匐 | `crawl` | | `10060/10061` | | `10060/10061` | |
| 收腿 | `retract` | `10070/10071` | | `10070/10071` | | |
| 踏步 | `step` | `10080/10081` | | `10080/10081` | | |
| 挡泥板 | `baffle` | `10090/10091` | | `10090/10091` | | |
| 拜年 | `greeting` | | | `10100/10101/10102` | | |
| 招手 | `wave` | | | `10110/10111/10112` | | |
| 比心 | `heart` | | | `10120/10121/10122` | | |
| 侧空翻 | `side_flip` | | | `10130/10131/10132` | | |
| 倒立正立 | `handstand` | | `10140/10141` | | `10140/10141` | `10140/10141` |
| E1W 模式 | `e1w` | | | | `10150/10151` | |
| 万向轮 | `caster` | | | | | `10160/10161` |
| 连续空翻 | `continuous_flip` | | | | | `10170/10171` |
| 正反面 | `front_back` | | | | | `10180/10181` |
| 自行车 | `bicycle` | | | | | `10190/10191` |
| 风火轮 | `fire_wheel` | | | | | `10200/10201` |
| 1/4 圆弧 | `quarter_arc` | | | | | `10210/10211` |

## 错误码速查表

| 返回码 | 含义 | 推荐业务处理 |
| :---: | :--- | :--- |
| **`0`** | 成功 | 正常继续 |
| **`-1`** | 网络 / RPC 超时或旧版服务端不支持该接口 | 检查网络连接、服务端进程状态或 `GetServerVersion()` |
| **`-2`** | 当前控制模式不属于 SDK 控制 | 先调用 `SetRobotControlMode("GalileoClientSdkControl")` |
| **`-3`** | 控制动作/策略参数为空 | 检查传入的动作或策略字符串 |
| **`-4`** | 安全保护触发或当前状态不支持切换 | 检查整机状态码与运动姿态是否满足前置条件 |
| **`-5`** | 控制权已被其他 SDK 客户端占用 | 可调用 `GetControlIdentity()` 展示当前持有者；确认需要抢占时调用 `ForceSetControlMode()` |
| **`-6`** | 当前进程非控制权 owner（含服务端重启回到默认手柄模式） | 重新调用 `SetRobotControlMode("GalileoClientSdkControl")` 申请控制权 |
| **`-7`** | 令牌非法或未注册（如服务端刚重启） | **SDK 内部已自动以原角色重注册并重试一次**；仅当服务端仍在启动中才会透出，稍后重试即可 |
| **`-8`** | 物理手柄接管锁激活（物理优先，拒绝所有切控/Force） | 提示用户由手柄交权；无手柄远程运维场景可先调用 `ReleaseGamepadOverride(reason)` 再接管 |
| **`-9`** | 服务端配置禁用、只读链路、机型无此硬件能力或 MCU3 未就绪 | 先调用 `GetRobotCapabilities()` 判断 `supported && allowed` 再执行控制 |
| **`-10`** | 外设尚未切换至 `"custom"` 自定义策略 | 先调用 `SetFanControlMode("custom")` 或 `SetLedControlMode("custom")` |
| **`-11`** | 外部传感器未接入/离线，或系统状态机未就绪 | 检查 `device_present` / `GetExternalSensors()`，确认硬件在线后再操作 |
| **`-12`** | 目标故障不可清除（活跃物理危险或需硬件复位） | 先排除物理急停或硬件故障源，必要时执行整机断电复位 |

## 版本说明

| SDK 版本 | 发布日期 | 主要更新内容 |
| :--- | :--- | :--- |
| **v1.6.5** | 2026-12-16 | 新增默认风扇温控子挡位控制 `SetFanDefaultProfile("quiet"\|"balanced"\|"performance")` 与查询 `GetFanDefaultProfile()`；`McuBoardStatus` 扩展温控模式、SoC 温度及前后区主导热源遥测；配合服务端 ≥ 1.5.5 支持默认挡位、自定义风扇转速与自定义 RGB 灯效掉电持久化 |
| **v1.6.4** | 2026-12-15 | 新增关节电机与驱动板过温明细查询 `GetJointOverTempStatus()`（`JointOverTempStatus` / `OverTempJointInfo`），支持定位具体过温关节索引、名称、温度与阈值（服务端 ≥ 1.5.4，旧版自动降级） |
| **v1.6.3** | 2026-12-15 | 新增上位机硬急停接口 `SetHardwareEstop(enable, source)`（MCU3 `0x45`，免运动控制权）；`McuBoardStatus` 新增 `host_estop_active`、`physical_estop_active` 与 `estop_source`（服务端 ≥ 1.5.3） |
| **v1.6.2** | 2026-12-15 | 新增系统状态机健康查询 `GetSystemStatusJson()` 与可恢复故障清除接口 `ClearSystemFault(item_id)`；新增错误码 `-12`（服务端 ≥ 1.5.2） |
| **v1.6.1** | 2026-12-14 | 新增整机动态能力发现 `GetRobotCapabilities()` / `GetRobotCapabilitiesJson()` 及 `McuBoardStatus::cap_*` 硬件能力标记（服务端 ≥ 1.5.1，旧版自动降级） |
| **v1.6.0** | 2026-12-14 | **【破坏性变更】**重构自适应外部传感器（RTK / UWB / 4G-GPS）：移除旧版 `GetRobotGgaData()` / `GetRobotRmcData()` / `GpsStatusData` 及 Android `RobotGgaData` / `RobotRmcData`，新增 `GetRobotGnssData()` / `GetRobotRtkData()` / `GetRobotGpsData()` / `GetRobotGnssSystemData()` / `GetRobotUwbData()` / `GetExternalSensors()` 与全套下行控制接口；Android 新增 `getRobotGnssData()`（`RobotGnssData`）；新增错误码 `-11`；清理 11 个未使用历史 LCM 头文件（服务端 ≥ 1.5.0） |
| **v1.5.0** | 2026-12-12 | 新增 MCU3 主板状态查询 `GetMcuBoardStatus(refresh)` 与全套外设控制接口（补光灯、风扇策略/占空比/电源、RGB 灯效、雷达电源、IMU/MCU 复位）；新增错误码 `-9` 与 `-10`（服务端 ≥ 1.4.0） |
| **v1.4.6** | 2026-12-10 | 开源首版发布：支持 C1 / C1W / E1 / E1W / X1W 机型（C++ / ROS 2 / Android）；运动控制、多客户端令牌仲裁、角色隔离、内置 3s 自动心跳与 `-7` 无感重连、100Hz/1kHz 状态遥测订阅与双语文档站 |

/**
 * @file sport_client.hpp
 * @author Galileo Robotics Team
 * @brief motion control client
 * @version 1.0
 * @date 2025-12-16
 * 
 * @copyright Copyright (c) 2025 Galileo Software Co.,Ltd. All rights reserved.
 * 
 */
#ifndef GLL_ROBOT_E1_SPORT_CLIENT_HPP_
#define GLL_ROBOT_E1_SPORT_CLIENT_HPP_

#include <galileo/robot/client/client.hpp>
#include <galileo/robot/client/client_token.hpp>
#include "HermesMM/hermesmm_core.h"
#include "HermesMM/rpc/client.h"
#include "HermesMM/serialization/lcm/publisher.h"
#include "lcm_types/UserCommandData.hpp"
#include "lcm_types/SdkVelocityCommand.hpp"

namespace galileo
{
namespace robot
{
namespace e1
{
/**
 * @brief path point:control motion
 * 
 */
struct stPathPoint
{
    float x;
    float y;
    float yaw;
};

typedef struct stPathPoint PathPoint;

using ServiceClient = std::shared_ptr<hermesmm::CServiceClient>;

/**
 * @brief SportClient class
 * 
 */
class SportClient : public Client
{
public:
    explicit SportClient(ServiceClient client, hermesmm::core::HermesMMCore& core, const std::string& name = "SportClient");
    ~SportClient();

    void Init();

    /**
     * @brief control robot stand up
     *
     * 需服务端 >= 1.2.0 (v1.4.2 起内部经 SetRobotAction 动作透传通道下发)
     * @return int32_t error code 0:success, others:fail
     */
    int32_t StandUp();
    
    /**
     * @brief control robot stand down
     *
     * 需服务端 >= 1.2.0 (v1.4.2 起内部经 SetRobotAction 动作透传通道下发)
     * @return int32_t error code 0:success, others:fail
     */
    int32_t StandDown();
    
    /**
     * @brief stop robot motion
     * 
     * @return int32_t error code 0:success, others:fail
     */
    int32_t StopMove();
    
    /**
     * @brief control robot move
     * 
     * @param movePoint real coordinate
     * @return int32_t error code 0:success, others:fail
     */
    int32_t Move(PathPoint movePoint);
    
    /**
     * @brief control robot passive mode
     * 
     * @return int32_t error code 0:success, others:fail
     */
    int32_t Passive();

    /**
     * @brief control robot realtime motion
     *
     * 需服务端 >= 1.2.0 (v1.4.2 起内部经 SetRobotAction 动作透传通道下发)
     * @return int32_t error code 0:success, others:fail
     */
    int32_t RealtimeMotionControl();

    /**
     * @brief Set the Robot Policy object
     *
     * @param  policy 策略名称见 README「策略名称与数字码对照表」(如 default stand fast high_platform recovery jump crawl retract step baffle greeting wave heart side_flip handstand e1w caster continuous_flip front_back bicycle fire_wheel quarter_arc, 旧机型仍支持 locomotion_blind 系列)
     * @return int32_t error code 0:success, others:fail
     */
    int32_t SetRobotPolicy(const std::string& policy);

    /**
     * @brief Set the Robot Action object (动作透传通道, 与 SetRobotPolicy 策略通道相互独立)
     *
     * @param  action 动作名称与手柄 mc_desired_group 动作一致 (如 passive joint_default joint_down rl_control rl_control_recovery, 以运动控制侧支持为准)
     * @return int32_t error code 0:success, others:fail
     */
    int32_t SetRobotAction(const std::string& action);

    /**
     * @brief control robot fall recovery, same level as Passive()/StandUp()
     *
     * 需服务端 >= 1.2.0 (v1.4.2 起内部经 SetRobotAction 动作透传通道下发)
     * @return int32_t error code 0:success, others:fail
     */
    int32_t Recovery();

    /**
     * @brief 强制切换到 SDK 控制并夺取控制权 (多客户端仲裁, 需服务端 >= 1.1.0)
     *
     * 即使控制权被其他客户端持有也直接夺权 (对方随后的指令会被服务端拒绝);
     * 旧版服务端自动降级为 SetRobotControlMode("GalileoClientSdkControl")。
     *
     * 注意: 物理手柄接管期间服务端拒绝 Force (物理优先), 返回 -8;
     * 需手柄交权, 或先调用 ReleaseGamepadOverride() 显式解除物理锁。
     *
     * @return int32_t 服务端错误码原样透传: 0 成功; -5 控制权被其他客户端占用;
     *         -6 非 owner; -7 令牌非法; -8 物理手柄接管中; 其它为服务端/传输错误
     */
    int32_t ForceSetControlMode();

    /**
     * @brief 显式解除物理手柄锁 (无手柄/远程运维恢复通道, 需服务端 >= 1.3.1)
     *
     * 仅解除"手柄接管"物理锁, 不改变控制模式与 owner; 成功后调用方仍需用
     * ForceSetControlMode()/SetRobotControlMode() 切换到 SDK 控制。
     * 服务端会记录调用令牌与 reason 作为审计日志。
     *
     * @param reason 可选原因描述, 写入服务端审计日志
     * @return int32_t 0 成功 (包括锁原本未激活); -7 令牌非法/未注册;
     *         -1 旧版服务端不支持该接口
     */
    int32_t ReleaseGamepadOverride(const std::string& reason = "");

    /**
     * @brief 客户端心跳 (需服务端 >= 1.3.2)
     *
     * 1. 控制态静止不发速度指令期间, 刷新服务端 10s 通信在线看门狗, 避免控制权被误释放;
     * 2. 非控制态刷新服务端 last_seen (供 120s 手柄交权活跃窗口判断);
     * 3. 服务端重启导致返回 -7 时, SDK 自动以原角色重新注册令牌并重试本次心跳。
     * 旧版服务端没有该接口, 返回 -1。
     *
     * @return int32_t 0 成功; -7 重注册后仍失败; -1 旧版服务端或传输失败
     */
    int32_t Heartbeat();

    /**
     * @brief 调整或重启内置后台自动心跳周期 (高级接口; 构造 SportClient 时已默认自动开启 3000ms 心跳)
     *
     * 普通业务无需主动调用本接口或 Heartbeat()；构造 SportClient 即自动按 3000ms 周期在后台保活：
     * - 持有控制权且机器人静止时自动维持在线, 避免 10s 看门狗误释放;
     * - 非控车期维持 120s 活跃窗口, 供物理手柄定向交权识别;
     * - 服务端重启后自动触发令牌重注册自愈;
     * - 析构 ~SportClient() 时会自动安全停止并回收线程。
     *
     * @param interval_ms 心跳周期(毫秒), 默认 3000ms (合法范围 500~30000ms)
     */
    void StartAutoHeartbeat(uint32_t interval_ms = 3000);

    /**
     * @brief 停止后台自动心跳线程 (线程安全、幂等)
     */
    void StopAutoHeartbeat();

    /**
     * @brief 查询后台自动心跳线程是否正在运行
     */
    bool IsAutoHeartbeatRunning() const;

    /**
     * @brief 显式主动释放本客户端持有的 SDK 控制权 (幂等, 需服务端 >= 1.3.3)
     *
     * 若当前进程正是 GalileoClientSdkControl 持有者, 服务端会清零速度、释放 owner 并切回
     * GalileoJoystickControl; 若当前无 owner 或已非 SDK 模式则直接返回 0;
     * 若当前由其他客户端持有则拒绝并返回 -6 (不会干扰其他客户端)。
     * 旧版服务端自动降级调用 SetRobotControlMode("GalileoJoystickControl")。
     *
     * @return int32_t 0 成功; -6 当前由其他客户端持有; -7 令牌非法; -1 传输失败
     */
    int32_t ReleaseControl();

    /**
     * @brief 当前进程是否持有 SDK 控制权 (多客户端仲裁, 需服务端 >= 1.1.0)
     *
     * token 模式下向服务端实时查询 (mode==SDK 且 owner 为本进程令牌);
     * legacy 模式 (旧版服务端无所有权概念) 恒返回 false。
     *
     * @return true 持有控制权
     * @return false 未持有控制权
     */
    bool IsControlMine();

    /**
     * @brief 本进程的客户端令牌 (legacy 模式返回 0), 用于与服务端日志对照
     */
    uint64_t GetClientToken();

    /**
     * @brief 补光灯开关控制 (MCU3 0x41, 需服务端 >= 1.4.0; 不涉及运动控制权)
     *
     * @param on true 开, false 关
     * @return int32_t 0 成功; -9 服务端配置禁用; -1 传输失败或旧版服务端不支持
     */
    int32_t SetLightControl(bool on);

    /**
     * @brief 切换风扇控制策略 (需服务端 >= 1.4.0; 不涉及运动控制权)
     *
     * - "default": 服务端默认温控策略接管 (恢复默认风扇电源与转速)
     * - "custom":  开启 SDK 自定义策略, 开启后 SetFanDuty / SetFanPower 方可生效
     *
     * @param mode "default" 或 "custom"
     * @return int32_t 0 成功; -9 服务端配置禁用自定义模式; -1 参数非法或旧服务端不支持
     */
    int32_t SetFanControlMode(const std::string& mode);

    /**
     * @brief 切换默认风扇温控策略子挡位 (需服务端 >= 1.5.5, 免控制权, 属于 default 策略子集)
     *
     * - "quiet":       静音档 (冷机 22% ~48dBA，中载压在 45% 以内，高温仍自动升至 100% 保安全)
     * - "balanced":    均衡档 (默认，冷机 25% ~49dBA，中载 50% ~55dBA 声学甜点，高温满转)
     * - "performance": 强冷档 (冷机 40% ~54dBA，更早介入主动强冷，适合夏季/重载)
     *
     * @param profile "quiet" | "balanced" | "performance"
     * @return int32_t 0 成功; -9 机型无风扇硬件能力; -1 参数非法或旧服务端不支持
     */
    int32_t SetFanDefaultProfile(const std::string& profile);

    /**
     * @brief 设置两路风扇占空比 (MCU3 0x43, 需服务端 >= 1.4.0 且已开启风扇 custom 策略)
     *
     * @param ch1_pct 第 1 路占空比 0~100%, 传 -1 保持当前值不变
     * @param ch2_pct 第 2 路占空比 0~100%, 传 -1 保持当前值不变
     * @return int32_t 0 成功; -10 未开启风扇 custom 策略; -9 配置禁用; -1 参数非法/失败
     */
    int32_t SetFanDuty(int16_t ch1_pct, int16_t ch2_pct);

    /**
     * @brief 风扇总电源开关 (MCU3 0x53, 需服务端 >= 1.4.0 且已开启风扇 custom 策略)
     *
     * @param on true 开, false 关
     * @return int32_t 0 成功; -10 未开启风扇 custom 策略; -9 配置禁用; -1 失败
     */
    int32_t SetFanPower(bool on);

    /**
     * @brief 切换 RGB 指示灯控制策略 (需服务端 >= 1.4.0; 不涉及运动控制权)
     *
     * - "default": 恢复服务端系统状态机默认控灯策略
     * - "custom":  开启 SDK 自定义策略, 开启后 SetLedColor 方可生效
     *
     * @param mode "default" 或 "custom"
     * @return int32_t 0 成功; -9 服务端配置禁用自定义模式; -1 参数非法/失败
     */
    int32_t SetLedControlMode(const std::string& mode);

    /**
     * @brief 自定义设置 RGB 指示灯 (MCU3 0x44, 需服务端 >= 1.4.0 且已开启 LED custom 策略)
     *
     * 注意: 硬件急停或 MotorFault 时固件强制红色常亮, 会覆盖本设置。
     *
     * @param red       红亮度 0~100 (%)
     * @param green     绿亮度 0~100 (%)
     * @param blue      蓝亮度 0~100 (%)
     * @param period_ms 周期 (ms, 建议 >= 100, 不可为 0)
     * @param mode      模式: 0 常亮, 1 闪烁, 2 呼吸
     * @return int32_t 0 成功; -10 未开启 LED custom 策略; -9 配置禁用; -1 参数非法/失败
     */
    int32_t SetLedColor(uint8_t red, uint8_t green, uint8_t blue, uint16_t period_ms, uint8_t mode);

    /**
     * @brief 雷达电源开关 (MCU3 0x50, 需服务端 >= 1.4.0; 不涉及运动控制权)
     *
     * @param on true 开, false 关
     * @return int32_t 0 成功; -9 服务端配置禁用; -1 失败
     */
    int32_t SetRadarPower(bool on);

    /**
     * @brief 触发 IMU 硬件复位 (MCU3 0x40, 需服务端 >= 1.4.0)
     *
     * @return int32_t 0 成功; -9 服务端配置禁用; -1 失败
     */
    int32_t ResetImu();

    /**
     * @brief 触发 MCU3 软件复位 (MCU3 0x01, 需服务端 >= 1.4.0; 高危操作, USB 将短暂断连)
     *
     * @return int32_t 0 成功; -9 服务端配置禁用; -1 失败
     */
    int32_t ResetMcu();

    /**
     * @brief 上位机硬急停触发/解除 (MCU3 0x45, 需服务端 >= 1.5.3; 安全指令，不校验运动控制权)
     *
     * @param enable true=触发硬急停(立即关闭电机主 MOS 并同步下发 passive 保护); false=解除上位机硬急停(重新预充上电)
     * @param source 触发来源标识: "sdk"(默认) | "web" | "joystick" (用于在状态查询与 Web 告警横幅区分来源)
     * @return int32_t 0 成功; -1 参数/调用失败; -9 MCU3 未就绪
     */
    int32_t SetHardwareEstop(bool enable, const std::string& source = "sdk");

    // ==================== 外部定位与感知外设控制 (需服务端 >= 1.5.0, 不涉及运动控制权) ====================

    /**
     * @brief 切换主 GNSS 数据源 ("rtk" | "gps" | "auto", 默认 "rtk")
     *
     * 若目标源设备未接入/不在线 (如无标配 4G-GPS 时切向 "gps"), 服务端拒绝并返回 -11,
     * 保持当前生效源不变 (如仍用 RTK)。
     *
     * @param source            目标源: "rtk" | "gps" | "auto"
     * @param active_source_out 可选输出: 切换后实际生效的 GNSS 源名称
     * @return int32_t 0 成功; -11 目标设备不在线(切换被拒绝); -1 参数非法或通信失败
     */
    int32_t SetGnssSource(const std::string& source, std::string* active_source_out = nullptr);

    /**
     * @brief 控制独立 4G-GPS 模块 GNSS 引擎开关 (AT+QGPS=1 / AT+QGPSEND)
     *
     * @param enable    true 开启, false 关闭
     * @param sensor_id 传感器 ID (默认 "gps")
     * @return int32_t 0 成功; -9 只读/配置禁用; -11 设备未接入; -1 失败
     */
    int32_t SetGpsPower(bool enable, const std::string& sensor_id = "gps");

    /**
     * @brief 设置 RTK 差分链路模式 (千寻 QX Arc10-4G: "nosr" | "ntrip" | "nosr_ex" | "ntrip_ex")
     *
     * @param mode            差分模式
     * @param save_and_reboot 是否立即执行 $saveconfig + $reboot 使其生效
     * @param sensor_id       传感器 ID (默认 "rtk")
     * @return int32_t 0 成功; -9 只读/禁用; -11 设备未接入; -1 参数非法或设备拒收
     */
    int32_t SetRtkDiffLink(const std::string& mode, bool save_and_reboot = false,
                           const std::string& sensor_id = "rtk");

    /**
     * @brief 配置 RTK NTRIP 差分服务器参数 ($set,dev.NtripClient,...)
     *
     * @param server          NTRIP 服务器地址或 IP
     * @param port            端口号 (1~65535)
     * @param mountpoint      挂载点
     * @param username        用户名
     * @param password        密码
     * @param save_and_reboot 是否立即保存并重启生效
     * @param sensor_id       传感器 ID (默认 "rtk")
     * @return int32_t 0 成功; -9 只读; -11 未接入; -1 参数非法或超时
     */
    int32_t SetRtkNtripConfig(const std::string& server, uint16_t port,
                              const std::string& mountpoint,
                              const std::string& username, const std::string& password,
                              bool save_and_reboot = false,
                              const std::string& sensor_id = "rtk");

    /**
     * @brief 开启或关闭 RTK 内置 4G 模块 ($set,dev.4g_enable,1|0)
     */
    int32_t SetRtk4gEnable(bool enable, bool save_and_reboot = false,
                           const std::string& sensor_id = "rtk");

    /**
     * @brief 配置 RTK 串口语句输出频率 ($set,gnss.<msg>,<port>,<interval>)
     *
     * 注意: Arc10-4G 最大定位频率 10Hz (interval_sec >= 0.1s), 传入 0 或负数表示关闭 ("off"),
     * 传入 0 < interval_sec < 0.1 将被拒绝返回 -1。
     *
     * @param message      语句名, 如 "gpgga" / "gprmc" / "ksxt" / "gpgst" / "gpgsa" / "gphdt" / "bestposa"
     * @param interval_sec 周期(秒), 如 0.1(10Hz) / 0.2(5Hz) / 1.0(1Hz), <=0 关闭
     * @param port         输出端口, 默认 "com1"
     * @param sensor_id    传感器 ID (默认 "rtk")
     */
    int32_t SetRtkMessageRate(const std::string& message, double interval_sec,
                              const std::string& port = "com1",
                              const std::string& sensor_id = "rtk");

    /**
     * @brief 激活千寻 RTK 账号 ($activate,dev.account,<capabilities>)
     */
    int32_t ActivateRtkAccount(const std::string& capabilities = "nosr",
                               const std::string& sensor_id = "rtk");

    /**
     * @brief 保存 RTK 配置到掉电存储 ($saveconfig)
     */
    int32_t SaveRtkConfig(const std::string& sensor_id = "rtk");

    /**
     * @brief 复位重启 RTK 模块 ($reboot)
     */
    int32_t RebootRtk(const std::string& sensor_id = "rtk");

    /**
     * @brief 透传原始 RTK 配置指令 (如 "$get,dev.info", 需服务端 YAML allow_raw_command=true)
     *
     * @param raw_cmd      原始指令 (须以 '$' 开头)
     * @param response_out 设备返回的原始响应串
     * @param sensor_id    传感器 ID (默认 "rtk")
     * @return int32_t 0 成功; -9 服务端禁止透传或只读; -11 未接入; -1 失败
     */
    int32_t SendRtkCommand(const std::string& raw_cmd, std::string& response_out,
                           const std::string& sensor_id = "rtk");

    /**
     * @brief 启停 UWB 测距定位 (ONE1000 Tag 0x60; 需该 UWB 通道 writable=true)
     *
     * @param enable     true 开始测距, false 停止测距
     * @param session_id 测距会话 ID (默认 0x00001111)
     * @param sensor_id  传感器 ID (默认 "uwb")
     * @return int32_t 0 成功; -9 当前硬件为只读链路; -11 未接入; -1 失败
     */
    int32_t SetUwbRanging(bool enable, uint32_t session_id = 0x00001111,
                          const std::string& sensor_id = "uwb");

    /**
     * @brief 控制 UWB 哨兵/活体探测模式 (ONE1000 Tag 0x4A)
     *
     * @param cmd       3=清除/复位, 4=开启哨兵, 5=关闭哨兵
     * @param sensor_id 传感器 ID (默认 "uwb")
     */
    int32_t SetUwbSentry(uint8_t cmd, const std::string& sensor_id = "uwb");

    /**
     * @brief 设置 UWB 启动模式 (ONE1000 Tag 0x61, mode: 1~4)
     */
    int32_t SetUwbStartMode(uint8_t mode, const std::string& sensor_id = "uwb");

    /**
     * @brief 设置 UWB 定位上报帧格式 (ONE1000 Tag 0x31, mode: 0xC5 或 0xC8)
     */
    int32_t SetUwbPositionOutput(uint8_t mode, const std::string& sensor_id = "uwb");

    /**
     * @brief 切换 UWB 绑定目标设备 (ONE1000 Tag 0xD3)
     *
     * @param device_type 目标类型: 0=Ubot, 1=Wbot, 2=Vbot
     * @param priority    优先级 (>=1)
     * @param ble_name    目标蓝牙名称
     * @param ble_addr    目标蓝牙地址
     */
    int32_t SwitchUwbTarget(uint8_t device_type, uint8_t priority,
                            const std::string& ble_name, const std::string& ble_addr,
                            const std::string& sensor_id = "uwb");

    /**
     * @brief 设置 UWB 角度/距离校准偏移 (ONE1000 Tag 0x0A / 0x0B)
     *
     * @param angle_offset_deg   角度偏移 (-180~180°); 传 NaN 表示不修改角度偏移
     * @param distance_offset_cm 距离偏移 (0~65535 cm); 传负数表示不修改距离偏移
     */
    int32_t SetUwbOffsets(float angle_offset_deg, int32_t distance_offset_cm,
                          const std::string& sensor_id = "uwb");

    /**
     * @brief 复位重启 UWB 模块 (ONE1000 Tag 0x05)
     */
    int32_t RebootUwb(const std::string& sensor_id = "uwb");

    /**
     * @brief 通用外部传感器下行控制入口 (兼容当前与未来扩展的所有外设驱动)
     *
     * @param sensor_id    传感器 ID 或分类 (如 "rtk" / "uwb" / "gps" / 自定义 ID)
     * @param action       驱动动作名 (详见各外设协议文档)
     * @param params_json  JSON 对象参数串 (如 "{}" 或 "{\"enable\":true}")
     * @param response_out 服务端/设备返回的响应串
     * @return int32_t 0 成功; -9 只读/配置禁用; -11 设备未接入; -1 参数非法或执行失败
     */
    int32_t ControlExternalSensor(const std::string& sensor_id,
                                  const std::string& action,
                                  const std::string& params_json,
                                  std::string& response_out);

    /**
     * @brief 清除可恢复或已锁存的系统故障 (服务端 >= 1.5.2)
     *
     * @param item_id      目标故障项 ID; 传空串 "" 表示尝试清除所有当前可清除故障
     * @param response_out 可选输出服务端完整 JSON 响应 (含 code/cleared/remaining/message)
     * @return int32_t 0 成功(含无故障幂等成功); -12 活跃物理危险或需硬件复位不可清除; -11 状态机未就绪; -1 通信失败或旧版服务端不支持
     */
    int32_t ClearSystemFault(const std::string& item_id = "", std::string* response_out = nullptr);

private:
    ServiceClient mServiceClient;
    std::shared_ptr<hermesmm::lcm::CPublisher<lcm_types::UserCommandData>> mServicePublisher;
    std::shared_ptr<hermesmm::lcm::CPublisher<lcm_types::SdkVelocityCommand>> mServicePublisherV2;
};
}
}
}

#endif // GLL_ROBOT_E1_SPORT_CLIENT_HPP_

/**
 * @file robot_state_client.hpp
 * @author Galileo Robotics Team
 * @brief galileo robot state client
 * @version 1.0
 * @date 2025-12-16
 *
 * @copyright Copyright (c) 2025 Galileo Software Co.,Ltd. All rights reserved.
 *
 */
#ifndef GLL_ROBOT_E1_ROBOT_STATE_CLIENT_HPP_
#define GLL_ROBOT_E1_ROBOT_STATE_CLIENT_HPP_

#include "galileo/robot/client/client.hpp"
#include "galileo/robot/client/client_token.hpp"
#include "HermesMM/hermesmm_core.h"
#include "HermesMM/rpc/client.h"
#include "HermesMM/serialization/lcm/subscriber.h"
#include "lcm_types/BatteryStatusData.hpp"
#include "lcm_types/UserCommandData.hpp"
#include "lcm_types/RobotStatusData.hpp"
#include "lcm_types/JointTemperature.hpp"
#include <vector>
#include "lcm_types/GnssSensorData.hpp"
#include "lcm_types/GnssSystemData.hpp"
#include "lcm_types/UwbStatusData.hpp"
#include "lcm_types/StateCodeData.hpp"
#include "lcm_types/TaskGroupData.hpp"
#include "lcm_types/UserCommandScaleData.hpp"
#include "lcm_types/JointStateData.hpp"
#include "lcm_types/ImuData.hpp"

namespace galileo
{
namespace robot
{
namespace e1
{

/**
 * @brief 外部传感器在线/有效状态枚举 (自适应插拔检测, 需服务端 >= 1.5.0)
 */
enum class ExternalSensorState : int32_t {
    NOT_PRESENT   = 0,  // 未插入 / 未启用 / 超过离线超时无数据
    ONLINE_NO_FIX = 1,  // 设备已物理接入通信正常, 但尚无有效定位/测距解 (如室内 0 卫星或仅 UWB 心跳)
    ONLINE_ACTIVE = 2,  // 设备在线且输出有效定位/测距数据
};

/**
 * @brief 单个外部传感器的状态与元数据 (由 GetExternalSensors() 返回)
 */
struct ExternalSensorInfo {
    std::string id;                // 传感器逻辑 ID, 如 "rtk" / "uwb" / "gps"
    std::string category;          // 分类: "rtk" / "gps" / "uwb" / 未来扩展
    std::string vendor;            // 厂商标识, 如 "qxwz" / "quectel" / "quanji"
    std::string model;             // 型号, 如 "Arc10-4G" / "ONE1000" / "4G-Module"
    std::string protocol;          // 协议驱动名, 如 "qx_arc_nmea" / "one1000_tlv" / "quectel_at_nmea"
    bool enabled = false;          // 服务端 YAML 是否启用
    bool writable = false;         // 是否允许 SDK 下行控制写指令
    ExternalSensorState state = ExternalSensorState::NOT_PRESENT;
    std::string state_name;        // "NOT_PRESENT" | "ONLINE_NO_FIX" | "ONLINE_ACTIVE"
    bool device_present = false;   // 设备是否已物理接入且通信正常
    bool data_valid = false;       // 当前定位/测距数据是否有效
    std::string port;              // 当前绑定的串口路径
    std::string firmware_version;  // 固件版本
    std::string hardware_version;  // 硬件版本
    std::string sn;                // 设备序列号
    int64_t last_rx_age_ms = -1;   // 距最近一帧有效收包的毫秒数 (-1 表示未收到)
    std::string extra_json;        // 厂商扩展状态 JSON
};

/**
 * @brief 外部传感器总览快照 (由 GetExternalSensors() 返回, 需服务端 >= 1.5.0)
 */
struct ExternalSensorInventory {
    std::string active_gnss_source;     // 当前生效 GNSS 源: "rtk" | "gps"
    std::string preferred_gnss_source;  // 偏好 GNSS 源: "rtk" | "gps" | "auto"
    int64_t timestamp_ms = 0;
    std::vector<ExternalSensorInfo> sensors;
};

using RobotGnssData       = lcm_types::GnssSensorData;
using RobotGnssSystemData = lcm_types::GnssSystemData;
using RobotUwbData        = lcm_types::UwbStatusData;


/**
 * @brief MCU3 主板状态、风扇占空比、固件版本及外设策略状态快照 (需服务端 >= 1.4.0)
 */
struct McuBoardStatus
{
    bool hw_ready = false;
    bool board_status_valid = false;
    uint16_t battery_voltage_v = 0;      // 电池电压 (V)
    uint16_t motor_bus_voltage_v = 0;    // 电机母线电压 (V)
    uint16_t motor_bus_current_a = 0;    // 电机母线电流 (A)
    float board_temperature_c = 0.0f;    // 主板温度 (℃)

    bool fan_duty_valid = false;
    uint16_t fan_ch1_pct = 0;            // 第 1 路风扇占空比 (%)
    uint16_t fan_ch2_pct = 0;            // 第 2 路风扇占空比 (%)

    std::string mcu_firmware_version;    // MCU3 固件版本字符串 (0x02)

    bool light_on = false;               // 补光灯开关状态
    bool fan_power_on = true;            // 风扇总电源状态
    bool radar_power_on = true;          // 雷达电源状态

    std::string fan_control_mode;        // "default" | "custom"
    std::string fan_default_profile = "balanced";  // "quiet"(静音) | "balanced"(均衡) | "performance"(强冷), default 策略子挡位 (服务端 >= 1.5.5)
    bool fan_auto_temp_enabled = false;            // 服务端默认多热源自动温控是否启用
    std::string fan_zone_mode = "split";           // "split"(前后分区) | "unified"(全机统一)
    float soc_temperature_c = 0.0f;                // 主控 SoC(RK3588) 最高温度 (℃)
    std::string fan_dominant_source_ch1;           // Ch1(前半机身) 当前主导热源 (如 "front_motor(68.0C)" / "idle_floor")
    std::string fan_dominant_source_ch2;           // Ch2(后半机身) 当前主导热源 (如 "battery(46.0C)" / "idle_floor")
    std::string led_control_mode;        // "default" | "custom"

    uint8_t led_red = 0;
    uint8_t led_green = 0;
    uint8_t led_blue = 0;
    uint16_t led_period = 0;
    uint8_t led_mode = 0;

    // 硬急停状态与触发来源 (需服务端 >= 1.5.3)
    bool host_estop_active = false;      // MCU3 bit1 上位机硬急停(手柄/网页/SDK 0x45)
    bool physical_estop_active = false;  // MCU3 bit2 实体急停键
    std::string estop_source = "none";   // "none" | "joystick" | "web" | "sdk" | "hardware"

    // 服务端 mcu_control_config.yaml 配置的硬件能力标记 (服务端 >= 1.5.1, 旧版默认 true)
    bool cap_light = true;
    bool cap_fan = true;
    bool cap_rgb_led = true;
    bool cap_radar_power = true;
    bool cap_imu_reset = true;
    bool cap_mcu_reset = true;
    bool cap_board_status = true;

    // 服务端 mcu_control_config.yaml 配置的权限标记 (已与硬件能力取与)
    bool allow_light_control = false;
    bool allow_fan_custom_mode = false;
    bool allow_led_custom_mode = false;
    bool allow_radar_power = false;
    bool allow_imu_reset = false;
    bool allow_mcu_reset = false;
};

/**
 * @brief 单个 MCU 外设的硬件支持与策略允许状态
 */
struct PeripheralCapability
{
    bool supported = true;   // 当前机型是否具备该硬件能力
    bool allowed = true;     // 当前策略/权限是否允许 SDK 控制 (supported && allow_*)
};

/**
 * @brief 整机动态能力与外设清单 (由 GetRobotCapabilities() 返回, 需服务端 >= 1.5.1; 旧版自动降级拼装)
 */
struct RobotCapabilities
{
    bool valid = false;
    std::string robot_model;           // 机型标识, 如 "X2w_v1d0_default" / "grq20_v2d7_default"
    std::string server_version;        // 服务端版本号, 如 "1.5.1"
    std::string robot_status_driver;   // 底层中控驱动名

    PeripheralCapability light;
    PeripheralCapability fan;
    PeripheralCapability rgb_led;
    PeripheralCapability radar_power;
    PeripheralCapability imu_reset;
    PeripheralCapability mcu_reset;
    PeripheralCapability board_status;

    ExternalSensorInventory external_sensors;
    bool gnss_has_rtk = false;
    bool gnss_has_gps = false;
    bool gnss_source_switch_supported = false;
    bool uwb_configured = false;

    std::string raw_json;              // 完整 JSON 字符串 (可直接透传 Web / 上层业务)
};

/**
 * @brief 单个过温关节明细 (电机或驱动板)
 */
struct OverTempJointInfo
{
    int32_t index = 0;          // 关节索引 (与 GetJointTemperature() 下标一致)
    std::string name;           // 关节名称 (来自 HAL joint_state, 未就绪时为 "joint_<index>")
    float temperature = 0.0f;   // 当前温度 (℃)
    float threshold = 0.0f;     // 告警/保护阈值 (℃)
};

/**
 * @brief 关节电机与驱动板过温状态快照 (由 GetJointOverTempStatus() 返回, 需服务端 >= 1.5.4)
 */
struct JointOverTempStatus
{
    bool valid = false;                       // 服务端是否返回了结构化 joint_overtemp 数据
    bool motor_overtemp = false;              // 是否存在任意电机过温
    bool driver_overtemp = false;             // 是否存在任意驱动板过温
    float motor_threshold = 0.0f;             // 电机过温阈值 (℃)
    float driver_threshold = 0.0f;            // 驱动板过温阈值 (℃)
    float max_motor_temp = 0.0f;              // 全部电机最高温度 (℃)
    float max_driver_temp = 0.0f;             // 全部驱动板最高温度 (℃)
    int32_t joint_count = 0;                  // 关节总数
    std::vector<std::string> joint_names;     // 全量关节名称表 (下标与温度数组一致)
    std::vector<OverTempJointInfo> overtemp_motors;   // 过温电机明细列表
    std::vector<OverTempJointInfo> overtemp_drivers;  // 过温驱动板明细列表
};

using ServiceClient = std::shared_ptr<hermesmm::CServiceClient>;

/**
 * @brief RobotStateClient class
 *
 */
class RobotStateClient : public Client
{
public:
    explicit RobotStateClient(ServiceClient client, const std::string& name = "RobotStateClient");
    RobotStateClient(ServiceClient client, hermesmm::core::HermesMMCore& core,
                     const std::string& name = "RobotStateClient");
    ~RobotStateClient();

    void Init() override;

    /**
     * @brief 带选项的初始化
     *
     * @param subscribe_high_rate_data false 时不订阅 1kHz 高频话题
     *        (sdk_status_joint_state / sdk_status_imu / sdk_status_user_command_scale)。
     *        该三路合计 ~2MB/s 下行流量, 移动端不使用 GetJointState/GetImuData/
     *        GetUserCommandScale 时应关闭, 否则 WiFi 链路排队会导致速度指令与
     *        RPC 出现秒级波动延迟; 关闭后对应 getter 恒返回默认值(全 0)。
     */
    void Init(bool subscribe_high_rate_data);

    /**
     * @brief Get the Sdk Version object
     *
     * @return std::string sdk version
     */
    std::string GetSdkVersion();

    /**
     * @brief Get the Server Version object
     *
     * 机器人服务端版本号, 用于 SDK 侧做版本兼容判断;
     * 查询失败或服务端为未提供此接口的旧版本时返回空串。
     *
     * @return std::string server version, e.g. "1.0.0"
     */
    std::string GetServerVersion();

    /**
     * @brief Set the Robot Control Mode object
     *
     * 切入 GalileoClientSdkControl 时带本进程令牌参与多客户端仲裁 (需服务端 >= 1.1.0):
     * 控制权被其他客户端持有时服务端拒绝 (-5), 本接口返回 false。
     *
     * @param  mode robot control mode:GalileoSlamControl GalileoJoystickControl GalileoNetworkAppControl GalileoClientSdkControl
     * @return true control mode set success
     * @return false control mode set failed
     */
    bool SetRobotControlMode(const std::string& mode);

    /**
     * Galileo 官方保留角色常量 (仅限 Galileo 官方 SLAM / APP 使用, 需服务端 >= 1.3.0)。
     *
     * 【重要提示】"galileo-slam" 与 "galileo-app" 绑定物理手柄定向交权与同角色活跃仲裁,
     * 仅供 Galileo 官方 SLAM 与 APP 使用; 第三方接入严禁复用这两个角色, 请使用自定义角色名
     * (如 "partner-nav" / "thirdparty-app") 以避免与官方端产生控制权互相响应或冲突!
     */
    static constexpr const char* kRoleSlam = "galileo-slam";
    static constexpr const char* kRoleApp = "galileo-app";

    /**
     * @brief 设置本进程的客户端角色 (进程级, 所有 Client 共享)
     *
     * 必须在 RobotStateClient::Init() / 第一次控制调用之前调用; RegisterClient 时上报
     * "galileo-sdk|<role>"。
     *
     * 【第三方接入重要提示】
     *   - kRoleSlam ("galileo-slam") 与 kRoleApp ("galileo-app") 为 Galileo 内部专用保留角色,
     *     分别对应手柄 RB+A 与 UP+Y 的定向交权对象。
     *   - 第三方业务/二次开发接入时请务必使用别的角色名 (如 "my-company-nav"), 切勿复用
     *     "galileo-app" 或 "galileo-slam", 避免与官方 App/SLAM 互相影响或触发手柄误交权!
     *   - 不设置时角色为空, 行为与旧版 SDK 一致。
     *
     * @param role 第三方请传入自定义唯一角色名; 官方端使用 kRoleSlam / kRoleApp
     */
    static void SetClientRole(const std::string& role);

    /**
     * @brief 查询当前控制身份 (需服务端 >= 1.3.0)
     *
     * 返回 "mode|role", 例如:
     *   "GalileoClientSdkControl|galileo-slam"
     *   "GalileoClientSdkControl|galileo-app"
     *   "GalileoJoystickControl|gamepad"
     *   "GalileoSlamControl|legacy"
     * 旧版服务端 / 查询失败返回空串。
     */
    std::string GetControlIdentity();

    /**
     * @brief 当前进程是否持有 SDK 控制权 (多客户端仲裁, 需服务端 >= 1.1.0)
     *
     * token 模式下向服务端实时查询 (mode==SDK 且 owner 为本进程令牌);
     * legacy 模式 (旧版服务端无所有权概念) 退化为判断当前模式是否为 SDK 控制。
     *
     * @return true 持有控制权
     * @return false 未持有控制权
     */
    bool IsControlMine();

    /**
     * @brief Get the Charge State object
     *
     * @return true battery is charging
     * @return false battery is not charging
     */
    bool GetChargeState();

    /**
     * @brief Get the Charge Percentage object
     *
     * @return float battery current charge percentage
     */
    float GetChargePercentage();

    /**
     * @brief Get the Battery Status Data object
     *
     * @return lcm_types::BatteryStatusData battery status data
     */
    lcm_types::BatteryStatusData GetBatteryStatus();

    /**
     * @brief Get the Robot System Error Code object
     *
     * @return int robot system error code
     */
    int GetRobotSystemErrorCode();

    /**
     * @brief Get the Robot Battery Error Code object
     *
     * @return int robot battery error code
     */
    int GetRobotBatteryErrorCode();

    /**
     * @brief Get the Robot Control Mode object
     *
     * @return std::string robot control mode
     */
    std::string GetRobotControlMode();

    /**
     * @brief Get the Robot Motion Status object
     *
     * @return std::string joint_default joint_down rl_control passive
     */
    std::string GetRobotMotionStatus();

    /**
     * @brief Get the Robot Policy Status object
     *
     * @return int 策略数字码, 与策略名称的对应关系见 README「策略名称与数字码对照表」
     */
    int GetRobotPolicyStatus();

    /**
     * @brief 获取当前主 GNSS 定位数据 (默认 RTK 优先, 可经 SportClient::SetGnssSource 切换, 需服务端 >= 1.5.0)
     *
     * 未接入设备或离线超时时 device_present == 0, presence_state == 0 (NOT_PRESENT), 坐标清零。
     *
     * @return RobotGnssData 全量 GNSS/RTK 定位数据
     */
    RobotGnssData GetRobotGnssData();

    /**
     * @brief 单独获取 RTK 通道数据 (千寻 QX Arc10-4G 等, 需服务端 >= 1.5.0)
     */
    RobotGnssData GetRobotRtkData();

    /**
     * @brief 单独获取独立 4G-GPS 通道数据 (若未装配则 device_present == 0, 需服务端 >= 1.5.0)
     */
    RobotGnssData GetRobotGpsData();

    /**
     * @brief 获取完整 GNSS 系统快照 (同时包含 active_source / preferred_source / active / rtk / gps, 需服务端 >= 1.5.0)
     */
    RobotGnssSystemData GetRobotGnssSystemData();

    /**
     * @brief 获取 UWB 测距/定位与雷达传感数据 (全迹 ONE1000 等, 需服务端 >= 1.5.0)
     *
     * 未接入设备或离线超时时 device_present == 0, presence_state == 0 (NOT_PRESENT)。
     */
    RobotUwbData GetRobotUwbData();

    /**
     * @brief 查询所有已配置的外部传感器在线清单、型号、版本、写权限与当前 GNSS 源 (需服务端 >= 1.5.0)
     *
     * 通过 RPC 实时拉取服务端 ExternalSensorManager 清单, 未来扩展新传感器时自动呈现。
     */
    ExternalSensorInventory GetExternalSensors();

    /**
     * @brief Get the Joint Temperature Data object
     *
     * @return lcm_types::JointTemperature joint temperature data
     */
    lcm_types::JointTemperature GetJointTemperature();

    /**
     * @brief Get the User Command Scale Data object
     *
     * 运动控制下发的速度缩放系数, 服务端 1kHz 透传; 未收到数据返回默认构造值。
     *
     * @return lcm_types::UserCommandScaleData user command scale data
     */
    lcm_types::UserCommandScaleData GetUserCommandScale();

    /**
     * @brief Get the Joint State Data object
     *
     * 关节状态(位置/速度/力矩), 服务端 1kHz 透传; 未收到数据返回默认构造值。
     *
     * @return lcm_types::JointStateData joint state data
     */
    lcm_types::JointStateData GetJointState();

    /**
     * @brief Get the Imu Data object
     *
     * IMU 数据(加速度/角速度/四元数), 服务端 1kHz 透传; 未收到数据返回默认构造值。
     *
     * @return lcm_types::ImuData imu data
     */
    lcm_types::ImuData GetImuData();

    /**
     * @brief Get the Joystick Value object
     *
     * 摇杆处理后速度(缩放/死区/低通/限幅后), 服务端按摇杆频率(100Hz)广播;
     * 未收到数据返回默认构造值。
     *
     * @return lcm_types::UserCommandData joystick velocity
     */
    lcm_types::UserCommandData GetJoystickValue();

    /**
     * @brief 获取 MCU3 主板状态、风扇占空比、固件版本与外设策略快照 (需服务端 >= 1.4.0)
     *
     * @param refresh true 时触发服务端立即向 MCU 刷新一次 0x47/0x46/0x02
     * @return McuBoardStatus 旧版服务端或查询失败时返回默认零值 (hw_ready=false)
     */
    McuBoardStatus GetMcuBoardStatus(bool refresh = false);

    /**
     * @brief 查询默认风扇温控策略子挡位 ("quiet" | "balanced" | "performance")
     *        需服务端 >= 1.5.5，旧版服务端默认返回 "balanced"。
     */
    std::string GetFanDefaultProfile();

    /**
     * @brief 动态查询当前机型的硬件外设能力、权限策略与已配置的扩展传感器清单 (服务端 >= 1.5.1)
     *
     * 旧版服务端无此 RPC 时会自动降级结合 GetMcuBoardStatus() 与 GetExternalSensors() 拼装结果。
     * @return RobotCapabilities 整机能力结构体 (含 raw_json)
     */
    RobotCapabilities GetRobotCapabilities();

    /**
     * @brief 获取整机动态能力的原始 JSON 字符串 (便于 Web / 网关直接透传)
     */
    std::string GetRobotCapabilitiesJson();

    /**
     * @brief 查询系统状态机与子系统健康全量 JSON (服务端 >= 1.5.2, 旧版自动降级)
     *
     * 包含 lifecycle_state (booting/ready/degraded/fault/estop)、system_flags (硬急停/上位机急停/电机电源/欠压/过流/故障位)、
     * connections (运控/电池三态/手柄/控制链路/MCU3)、active_faults 与 clearable_fault_count。
     */
    std::string GetSystemStatusJson();

    /**
     * @brief 查询关节电机与驱动板过温明细 (需服务端 >= 1.5.4, 旧版自动降级返回最高温)
     *
     * 返回哪些具体关节电机/驱动板触发了过温保护或告警（含关节索引、名称、当前温度与阈值）。
     */
    JointOverTempStatus GetJointOverTempStatus();

private:
    /**
     * @brief 释放全部状态订阅者 (析构时调用)
     *
     * 必须在析构函数体内、任何成员析构之前执行: 否则成员逆序析构会先销毁
     * status_mutex_/缓存数据, 而 zenoh 线程仍可能向订阅回调投递(写已析构内存)。
     * 注意: 不能持 status_mutex_ 执行, 否则在途回调(持锁中)与 zenoh 实体等待
     * 形成三方死锁; 订阅者释放后不会再有回调, 成员随后安全析构。
     */
    void Deinit();

    void BatteryStatusCallback(const hermesmm::STopicId& publisher_id_,
                                const lcm_types::BatteryStatusData& data,
                                const long long time_, const long long clock_);
    void RobotStatusCallback(const hermesmm::STopicId& publisher_id_,
                             const lcm_types::RobotStatusData& data,
                             const long long time_, const long long clock_);
    void JointTemperatureCallback(const hermesmm::STopicId& publisher_id_,
                                   const lcm_types::JointTemperature& data,
                                   const long long time_, const long long clock_);
    void GnssSystemCallback(const hermesmm::STopicId& publisher_id_,
                            const lcm_types::GnssSystemData& data,
                            const long long time_, const long long clock_);
    void UwbStatusCallback(const hermesmm::STopicId& publisher_id_,
                           const lcm_types::UwbStatusData& data,
                           const long long time_, const long long clock_);
    void StateCodeCallback(const hermesmm::STopicId& publisher_id_,
                           const lcm_types::StateCodeData& data,
                           const long long time_, const long long clock_);
    void TaskGroupCallback(const hermesmm::STopicId& publisher_id_,
                          const lcm_types::TaskGroupData& data,
                          const long long time_, const long long clock_);
    void UserCommandScaleCallback(const hermesmm::STopicId& publisher_id_,
                                  const lcm_types::UserCommandScaleData& data,
                                  const long long time_, const long long clock_);
    void JointStateCallback(const hermesmm::STopicId& publisher_id_,
                            const lcm_types::JointStateData& data,
                            const long long time_, const long long clock_);
    void ImuDataCallback(const hermesmm::STopicId& publisher_id_,
                         const lcm_types::ImuData& data,
                         const long long time_, const long long clock_);
    void JoystickValueCallback(const hermesmm::STopicId& publisher_id_,
                               const lcm_types::UserCommandData& data,
                               const long long time_, const long long clock_);

private:
    std::string mCfgPath;
    ServiceClient mServiceClient;
    hermesmm::core::HermesMMCore mOwnedHermesMMCore;
    hermesmm::core::HermesMMCore* mHermesMMCore{nullptr};

    // Subscribers for status data (received from server via pub/sub)
    std::shared_ptr<hermesmm::lcm::CSubscriber<lcm_types::BatteryStatusData>> battery_status_subscriber_;
    std::shared_ptr<hermesmm::lcm::CSubscriber<lcm_types::RobotStatusData>> robot_status_subscriber_;
    std::shared_ptr<hermesmm::lcm::CSubscriber<lcm_types::JointTemperature>> joint_temperature_subscriber_;
    std::shared_ptr<hermesmm::lcm::CSubscriber<lcm_types::GnssSystemData>> gnss_system_subscriber_;
    std::shared_ptr<hermesmm::lcm::CSubscriber<lcm_types::UwbStatusData>> uwb_status_subscriber_;
    std::shared_ptr<hermesmm::lcm::CSubscriber<lcm_types::StateCodeData>> state_code_subscriber_;
    std::shared_ptr<hermesmm::lcm::CSubscriber<lcm_types::TaskGroupData>> task_group_subscriber_;
    std::shared_ptr<hermesmm::lcm::CSubscriber<lcm_types::UserCommandScaleData>> user_command_scale_subscriber_;
    std::shared_ptr<hermesmm::lcm::CSubscriber<lcm_types::JointStateData>> joint_state_subscriber_;
    std::shared_ptr<hermesmm::lcm::CSubscriber<lcm_types::ImuData>> imu_data_subscriber_;
    std::shared_ptr<hermesmm::lcm::CSubscriber<lcm_types::UserCommandData>> joystick_value_subscriber_;

    // Cached status data (updated via pub/sub)
    lcm_types::BatteryStatusData cached_battery_status_;
    lcm_types::RobotStatusData cached_robot_status_;
    lcm_types::JointTemperature cached_joint_temperature_;
    lcm_types::GnssSystemData cached_gnss_system_;
    lcm_types::UwbStatusData cached_uwb_status_;
    lcm_types::StateCodeData cached_state_code_;
    lcm_types::TaskGroupData cached_task_group_;
    lcm_types::UserCommandScaleData cached_user_command_scale_;
    lcm_types::JointStateData cached_joint_state_;
    lcm_types::ImuData cached_imu_data_;
    lcm_types::UserCommandData cached_joystick_value_;
    bool battery_status_received_{false};
    bool robot_status_received_{false};
    bool joint_temperature_received_{false};
    bool gnss_system_received_{false};
    bool uwb_status_received_{false};
    bool state_code_received_{false};
    bool task_group_received_{false};
    bool user_command_scale_received_{false};
    bool joint_state_received_{false};
    bool imu_data_received_{false};
    bool joystick_value_received_{false};

    // Mutex for thread-safe access to cached data
    std::mutex status_mutex_;
};

}
}
}

#endif // GLL_ROBOT_E1_ROBOT_STATE_CLIENT_HPP_

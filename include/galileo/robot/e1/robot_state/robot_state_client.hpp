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
#include "lcm_types/GpsStatusData.hpp"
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
 * @brief GPS gga data struct
 *
 */
struct RobotGgaData {
    double latitude;
    double longitude;
    double altitude;
    int num_satellites;
};

/**
 * @brief GPS rmc data struct
 *
 */
struct RobotRmcData {
    bool valid;
    double speed_knots;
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
     * @brief Get the Robot Gga Data object
     *
     * @return RobotGgaData gps gga data
     */
    RobotGgaData GetRobotGgaData();

    /**
     * @brief Get the Robot Rmc Data object
     *
     * @return RobotRmcData gps rmc data
     */
    RobotRmcData GetRobotRmcData();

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
    void GpsStatusCallback(const hermesmm::STopicId& publisher_id_,
                          const lcm_types::GpsStatusData& data,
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
    std::shared_ptr<hermesmm::lcm::CSubscriber<lcm_types::GpsStatusData>> gps_status_subscriber_;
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
    lcm_types::GpsStatusData cached_gps_status_;
    lcm_types::StateCodeData cached_state_code_;
    lcm_types::TaskGroupData cached_task_group_;
    lcm_types::UserCommandScaleData cached_user_command_scale_;
    lcm_types::JointStateData cached_joint_state_;
    lcm_types::ImuData cached_imu_data_;
    lcm_types::UserCommandData cached_joystick_value_;
    bool battery_status_received_{false};
    bool robot_status_received_{false};
    bool joint_temperature_received_{false};
    bool gps_status_received_{false};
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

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

private:
    ServiceClient mServiceClient;
    std::shared_ptr<hermesmm::lcm::CPublisher<lcm_types::UserCommandData>> mServicePublisher;
    std::shared_ptr<hermesmm::lcm::CPublisher<lcm_types::SdkVelocityCommand>> mServicePublisherV2;
};
}
}
}

#endif // GLL_ROBOT_E1_SPORT_CLIENT_HPP_

#ifndef GLL_ROBOT_SDK_CLIENT_TOKEN_HPP_
#define GLL_ROBOT_SDK_CLIENT_TOKEN_HPP_

#include <cstdint>
#include <string>
#include "HermesMM/rpc/client.h"

namespace galileo
{
namespace robot
{

using ServiceClient = std::shared_ptr<hermesmm::CServiceClient>;

/*
 * @brief: 进程级客户端令牌 (多客户端控制权仲裁, 需服务端 >= 1.1.0)
 *
 * 首次使用时通过服务端 RegisterClient RPC 申请唯一令牌 (服务端分配, 构造上唯一,
 * 同一服务端生命周期内绝不重复, 服务端重启后旧令牌自动作废)。
 * 服务端重启导致 RPC 返回 -7 (令牌未注册) 时, SDK 会自动调用 ReRegisterIfStale()
 * 以原角色重新申请新令牌并重试本次 RPC, 客户端进程无需重启。
 * 申请失败 (旧版服务端无此方法 / 通信异常) 自动降级 legacy 模式:
 * 请求不带令牌前缀、速度指令仍走旧话题, 与旧版服务端保持兼容。
 * 同一进程内所有 Client 共享同一令牌, 即一个进程就是一个客户端身份。
 */
class ClientToken
{
public:
    struct Session
    {
        bool token_mode{false};  ///< true: 服务端已分配令牌; false: legacy 模式
        uint64_t token{0};       ///< 服务端分配的客户端令牌
    };

    /*
     * @brief: 获取(必要时申请)本进程的客户端令牌会话
     *
     * 线程安全且幂等; 首次调用会阻塞执行一次 RegisterClient RPC (超时约 1s)。
     * legacy 降级不永久缓存: 通信失败每 2s 自动重试, 旧版服务端不支持每 10s 自动重试,
     * 成功后自动切回 token 模式。
     */
    static const Session& Resolve(const ServiceClient& client);

    /*
     * @brief: 线程安全地按值获取当前会话快照 (内部自动触发 Resolve)
     */
    static Session GetSession(const ServiceClient& client);

    /*
     * @brief: 收到服务端 -7 (令牌过期/服务端重启) 时触发去重自动重注册
     *
     * 多线程并发收到 -7 时仅第一个线程执行 RegisterClient, 其余线程直接复用新令牌。
     * @param client      RPC 客户端
     * @param stale_token 刚才被服务端拒绝的旧令牌
     * @return true 已获取新的有效令牌 (调用方可使用新令牌重试一次 RPC)
     * @return false 重注册失败 (如服务端仍在重启中)
     */
    static bool ReRegisterIfStale(const ServiceClient& client, uint64_t stale_token);

    /*
     * @brief: 主动使当前缓存令牌失效 (expected_token==0 时无条件失效)
     */
    static void Invalidate(uint64_t expected_token = 0);

    /*
     * @brief: 线程安全地串行执行一次底层 ZMQ RPC 调用
     *
     * 底层 ZMQ REQ 套接字非线程安全; 所有 SDK 侧 RPC (含后台自动心跳线程与业务线程并发调用)
     * 统一经由本接口串行化, 避免多线程同时访问 CServiceClient 导致 REQ 状态机错乱或丢包。
     */
    static bool CallRpc(const ServiceClient& client,
                        const std::string& method,
                        const std::string& request,
                        std::string& response_out);

    /*
     * @brief: 判断角色名是否为 Galileo 官方保留角色 ("galileo-app" / "galileo-slam")
     */
    static bool IsReservedRole(const std::string& role);

    /*
     * @brief: 请求串加令牌前缀: token 模式返回 "token|payload", legacy 模式原样返回
     */
    static std::string WrapRequest(const std::string& payload);

    /*
     * @brief: 按指定会话快照构造请求串 (线程安全)
     */
    static std::string WrapRequest(const Session& session, const std::string& payload);

    /*
     * @brief: 当前进程是否处于 token 模式 (尚未 Resolve 过时返回 false)
     */
    static bool IsTokenMode();

    /*
     * @brief: 当前进程的客户端令牌 (token 模式下有效, 否则返回 0)
     */
    static uint64_t GetToken();

    /*
     * @brief: 设置本进程的客户端角色
     *
     * 【重要提示】
     *   - "galileo-app" 和 "galileo-slam" 为 Galileo 官方 APP 与 SLAM 专用保留角色,
     *     绑定物理手柄定向交权 (RB+A / UP+Y) 与同角色活跃仲裁。
     *   - 第三方客户/外部业务系统接入时【严禁】使用 "galileo-app" 或 "galileo-slam",
     *     请务必设置独立的自定义角色名 (如 "thirdparty-nav" / "partner-app"),
     *     避免与官方 APP / SLAM 产生手柄误交权或控制权互相影响!
     *
     * 必须在第一次 Resolve() 之前调用。角色会随 RegisterClient 以
     * "galileo-sdk|<role>" 上报; 设置新角色后会话重置, 下次 Resolve 重新注册。
     */
    static void SetClientRole(const std::string& role);

    /*
     * @brief: 当前进程的客户端角色 (未设置返回空串)
     */
    static std::string GetClientRole();

private:
    enum class RegisterResult
    {
        kOk,
        kUnsupportedByServer,
        kTransportFailed,
    };

    ClientToken() = delete;
    static RegisterResult TryRegister(const ServiceClient& client, const std::string& role, uint64_t& token_out);
};

}
}

#endif // GLL_ROBOT_SDK_CLIENT_TOKEN_HPP_

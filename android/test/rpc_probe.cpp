// 只读 RPC 探针：验证安卓设备 → 机器人的 zmq RPC 链路（不改变任何机器人状态）
#include <atomic>
#include <chrono>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "HermesMM/hermesmm_core.h"
#include "HermesMM/rpc/client.h"

int main(int argc, char** argv) {
    if (argc < 2) { std::cerr << "usage: rpc_probe <yaml> [method]\n"; return 2; }
    std::vector<std::string> methods;
    if (argc >= 3) methods.push_back(argv[2]);
    else methods = {"GetRobotControlMode", "GetChargePercentage", "GetChargeState",
                    "GetRobotPolicyStatus", "GetGpsLatitude", "Noop"};

    hermesmm::core::HermesMMCore core;
    hermesmm::core::HermesMMCore::Options options;
    options.cfg_file_path = argv[1];
    core.Initialize(options);

    std::atomic<int> conn_events{0};
    auto client = std::make_shared<hermesmm::CServiceClient>(
        "service_client", core,
        hermesmm::ServiceMethodInformationSetT{},
        [&](const const hermesmm::SServiceId&, const hermesmm::SClientEventCallbackData& e) {
            std::cout << "[event] " << hermesmm::to_string(e.type) << std::endl;
            if (e.type == hermesmm::eClientEvent::connected) conn_events++;
        });

    // 等 zmq 连接建立（最多 8 秒）
    for (int i = 0; i < 16 && conn_events.load() == 0; ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    std::cout << "connected_events=" << conn_events.load()
              << " IsConnected=" << client->IsConnected() << std::endl;

    for (const auto& m : methods) {
        hermesmm::SServiceResponse resp;
        auto t0 = std::chrono::steady_clock::now();
        bool ok = client->CallWithCallback(m, "",
            [&](const hermesmm::SServiceResponse& r) { resp = r; }, 3000);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                      std::chrono::steady_clock::now() - t0).count();
        std::cout << m << " -> ret=" << ok << " state=" << static_cast<int>(resp.call_state)
                  << " resp=\"" << resp.response << "\" cost=" << ms << "ms" << std::endl;
    }
    std::cout << "probe done" << std::endl;
    return 0;
}

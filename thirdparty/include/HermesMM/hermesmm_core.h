#pragma once

#include <future>
#include <string>
#include <vector>
#include <memory>

#include "hermesmm_sdk_export.h"

namespace hermesmm::core {

namespace configurator {
    class ConfiguratorManager;
}

namespace rpc {
    class RpcManager;
}

namespace channel {
    class ChannelManager;
}

class HERMESMM_API HermesMMCore {
public:
    struct Options {
        std::string cfg_file_path;
    };

public:
    HermesMMCore();
    ~HermesMMCore();

    HermesMMCore(const HermesMMCore&) = delete;
    HermesMMCore& operator=(const HermesMMCore&) = delete;

    void Initialize(const Options& options);

    configurator::ConfiguratorManager* GetConfiguratorManagerPtr() const {
        return configurator_manager_.get();
    }

    rpc::RpcManager* GetRpcManagerPtr() const {
        return rpc_manager_.get();
    }

    channel::ChannelManager* GetChannelManagerPtr() const {
        return channel_manager_.get();
    }

    void ChannelEventLoop();
    

private:
    Options options_;

    std::unique_ptr<configurator::ConfiguratorManager> configurator_manager_;
    std::unique_ptr<rpc::RpcManager> rpc_manager_;
    std::unique_ptr<channel::ChannelManager> channel_manager_;
};

}  // namespace hermesmm::core

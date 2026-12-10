#pragma once

#include "HermesMM/hermesmm_sdk_export.h"

#include "HermesMM/rpc/types.h"
#include "HermesMM/hermesmm_core.h"

#include <memory>
#include <string>

namespace hermesmm
{
class CServiceServerImpl;

/**
 * @brief Service Server wrapper class.
 **/
class HERMESMM_API CServiceServer
{
public:
    /**
     * @brief Constructor.
     *
     * @param service_name_   Unique service name.
     * @param event_callback_ Callback function for server events.
    **/
    CServiceServer(const std::string& service_name_, const core::HermesMMCore& config_, const ServerEventCallbackT& event_callback_ = ServerEventCallbackT());

    /**
     * @brief Destructor.
    **/
    virtual ~CServiceServer();

    /**
     * @brief CServiceServer are non-copyable
    **/
    CServiceServer(const CServiceServer&) = delete;

    /**
     * @brief CServiceServer are non-copyable
    **/
    CServiceServer& operator=(const CServiceServer&) = delete;

    /**
     * @brief CServiceServer are move-enabled
    **/
    CServiceServer(CServiceServer&& rhs) noexcept;

    /**
     * @brief CServiceServer are move-enabled
    **/
    CServiceServer& operator=(CServiceServer&& rhs) noexcept;

    /**
     * @brief Set/overwrite a method callback, that will be invoked, when a connected client is making a service call.
     *
     * @param method_info_  Service method information (method name, request & response types).
     * @param callback_     Callback function for client request.
     *
     * @return  True if succeeded, false if not.
    **/
    bool SetMethodCallback(const SServiceMethodInformation& method_info_, const ServiceMethodCallbackT& callback_);

    /**
     * @brief Remove method callback.
     *
     * @param method_  Service method name.
     *
     * @return  True if succeeded, false if not.
    **/
    bool RemoveMethodCallback(const std::string& method_);

    /**
     * @brief Retrieve service name.
     *
     * @return  The service name.
    **/
    const std::string& GetServiceName() const;

    /**
     * @brief Check connection state.
     *
     * @return  True if succeeded, false if not.
    **/
    bool IsConnected() const;

private:
    std::unique_ptr<CServiceServerImpl> m_service_server_impl;
};
}

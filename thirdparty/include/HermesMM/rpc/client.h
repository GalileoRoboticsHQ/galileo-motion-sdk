#pragma once

#include "HermesMM/hermesmm_sdk_export.h"

#include "HermesMM/rpc/types.h"
#include "HermesMM/hermesmm_core.h"

#include <memory>
#include <string>
#include <vector>

namespace hermesmm
{
class CServiceClientImpl;

/**
 * @brief Service client wrapper class.
 **/
class HERMESMM_API CServiceClient
{
public:
    static constexpr long long DEFAULT_TIME_ARGUMENT = -1;  /*!< Use DEFAULT_TIME_ARGUMENT in the `CallWithResponse()` and `CallWithCallback()` functions for blocking calls */

    /**
     * @brief Constructor.
     *
     * @param service_name_            Unique service name.
     * @param method_information_set_  Set of method names and corresponding datatype information.
     * @param event_callback_          The client event callback funtion.
    **/
    CServiceClient(const std::string& service_name_, const core::HermesMMCore& config_, const ServiceMethodInformationSetT& method_information_set_ = ServiceMethodInformationSetT(), const ClientEventCallbackT& event_callback_ = ClientEventCallbackT());

    /**
     * @brief Destructor.
    **/
    virtual ~CServiceClient();

    /**
     * @brief CServiceClient are non-copyable
    **/
    CServiceClient(const CServiceClient&) = delete;

    /**
     * @brief CServiceClient are non-copyable
    **/
    CServiceClient& operator=(const CServiceClient&) = delete;

    /**
     * @brief CServiceClient are move-enabled
    **/
    CServiceClient(CServiceClient&& rhs) noexcept;

    /**
     * @brief CServiceClient are move-enabled
    **/
    CServiceClient& operator=(CServiceClient&& rhs) noexcept;

    /**
     * @brief Blocking call of a service method for all existing service instances, response will be returned as ServiceResponseVecT
     *
     * @param       method_name_           Method name.
     * @param       request_               Request string.
     * @param [out] service_response_vec_  Response vector containing service responses from every called service (null pointer == no response).
     * @param       timeout_ms_            Maximum time before operation returns (in milliseconds, DEFAULT_TIME_ARGUMENT means infinite).
     *
     * @return  True if all calls were successful and minimum one instance was connected, otherwise false.
    **/
    //bool CallWithResponse(const std::string& method_name_, const std::string& request_, SServiceResponse& service_response_vec_, int timeout_ms_ = DEFAULT_TIME_ARGUMENT) const;

    /**
     * @brief Blocking call (with timeout) of a service method for all existing service instances, using callback
     *
     * @param method_name_        Method name.
     * @param request_            Request string.
     * @param response_callback_  Callback function for the service method response.
     * @param timeout_ms_         Maximum time before operation returns (in milliseconds, DEFAULT_TIME_ARGUMENT means infinite).
     *
     * @return  True if all calls were successful and minimum one instance was connected, otherwise false.
    **/
    bool CallWithCallback(const std::string& method_name_, const std::string& request_, const ResponseCallbackT& response_callback_, int timeout_ms_ = DEFAULT_TIME_ARGUMENT) const;

    /**
     * @brief Asynchronous call of a service method for all existing service instances, using callback
     *
     * @param method_name_        Method name.
     * @param request_            Request string.
     * @param response_callback_  Callback function for the service method response.
     *
     * @return  True if all calls were successful and minimum one instance was connected, otherwise false.
    **/
    bool CallWithCallbackAsync(const std::string& method_name_, const std::string& request_, const ResponseCallbackT& response_callback_) const;

    /**
     * @brief Retrieve service name.
     *
     * @return  The service name.
    **/
    const std::string& GetServiceName() const;

    /**
     * @brief Check connection to at least one service.
     *
     * @return  True if at least one service client instance is connected.
    **/
    bool IsConnected() const;

private:
    std::unique_ptr<hermesmm::CServiceClientImpl> m_service_client_impl;
};
}

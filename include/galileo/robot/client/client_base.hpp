#ifndef GLL_ROBOT_SDK_CLIENT_BASE_HPP_
#define GLL_ROBOT_SDK_CLIENT_BASE_HPP_

#include <string>
#include <vector>
#include <cstdint>
#include <memory>

namespace galileo
{
namespace robot
{
/*
 * @brief
 * @default client timeout. 1s
 */
const int64_t ROBOT_CLIENT_TIMEOUT = 1000000;

/*
 * @brief
 * @class: ClientBase
 */
class ClientBase
{
public:
    explicit ClientBase(const std::string& name);
    virtual ~ClientBase();

    virtual void Init() = 0;

    void SetTimeout(int64_t timeout);

protected:
    int32_t Call(int32_t apiId, const std::string& parameter, std::string& data, int32_t priority, int64_t leaseId);
    int32_t Call(int32_t apiId, const std::string& parameter, int32_t priority, int64_t leaseId);

    int32_t Call(int32_t apiId, const std::vector<uint8_t>& parameter, std::vector<uint8_t>& bin_data, int32_t priority, int64_t leaseId);
    int32_t Call(int32_t apiId, const std::vector<uint8_t>& parameter, int32_t priority, int64_t leaseId);

    int32_t Call(int32_t apiId, const std::string& parameter, const std::vector<uint8_t>& binary, int32_t priority, int64_t leaseId);

    int32_t Call(int32_t apiId, const std::string& parameter, std::string& data, int32_t priority, int64_t leaseId, int64_t timeout);

private:
    int64_t mTimeout;
    std::string mName;
};

using ClientBasePtr = std::shared_ptr<ClientBase>;

}
}

#endif // GLL_ROBOT_SDK_CLIENT_BASE_HPP_

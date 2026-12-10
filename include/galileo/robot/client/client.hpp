#ifndef GLL_ROBOT_SDK_CLIENT_HPP_
#define GLL_ROBOT_SDK_CLIENT_HPP_

#include <galileo/robot/client/client_base.hpp>
#include <unordered_map>

namespace galileo
{
namespace robot
{

/*
 * @brief
 * @class: Client
 */
class Client: public ClientBase
{
public:
    explicit Client(const std::string& name);
    virtual ~Client();

    const std::string& GetApiVersion() const;
    std::string GetServerApiVersion();

protected:
    void SetApiVersion(const std::string& apiVersion);

    int32_t Noop();

    int32_t Call(int32_t apiId, const std::string& parameter, std::string& data);
    int32_t Call(int32_t apiId, const std::string& parameter);

    int32_t Call(int32_t apiId, const std::vector<uint8_t>& parameter, std::vector<uint8_t>& data);
    int32_t Call(int32_t apiId, const std::vector<uint8_t>& parameter);

    int32_t Call(int32_t apiId, const std::string& parameter, const std::vector<uint8_t>& binary);

    void RegistApi(int32_t apiId, int32_t priority = 0);

private:
    std::string mApiVersion;
    std::unordered_map<int32_t,int32_t> mApiMap;
};

using ClientPtr = std::shared_ptr<Client>;

}
}

#endif // GLL_ROBOT_SDK_CLIENT_HPP_

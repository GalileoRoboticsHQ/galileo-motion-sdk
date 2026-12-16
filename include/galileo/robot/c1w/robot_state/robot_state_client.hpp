#ifndef GLL_ROBOT_C1W_ROBOT_STATE_CLIENT_HPP_
#define GLL_ROBOT_C1W_ROBOT_STATE_CLIENT_HPP_

#include "galileo/robot/e1/robot_state/robot_state_client.hpp"

namespace galileo
{
namespace robot
{
namespace c1w
{

using ExternalSensorState = e1::ExternalSensorState;
using ExternalSensorInfo = e1::ExternalSensorInfo;
using ExternalSensorInventory = e1::ExternalSensorInventory;
using RobotGnssData = e1::RobotGnssData;
using RobotGnssSystemData = e1::RobotGnssSystemData;
using RobotUwbData = e1::RobotUwbData;
using ServiceClient = e1::ServiceClient;
using McuBoardStatus = e1::McuBoardStatus;
using PeripheralCapability = e1::PeripheralCapability;
using RobotCapabilities = e1::RobotCapabilities;
using OverTempJointInfo = e1::OverTempJointInfo;
using JointOverTempStatus = e1::JointOverTempStatus;
using RobotStateClient = e1::RobotStateClient;

}
}
}

#endif // GLL_ROBOT_C1W_ROBOT_STATE_CLIENT_HPP_

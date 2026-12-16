#include <chrono>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "geometry_msgs/msg/twist.hpp"
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/battery_state.hpp"
#include "sensor_msgs/msg/nav_sat_fix.hpp"
#include "std_msgs/msg/string.hpp"
#include "std_msgs/msg/float32.h"
#include "std_srvs/srv/trigger.hpp"

#include "HermesMM/hermesmm_core.h"
#include "galileo/robot/e1/robot_state/robot_state_client.hpp"
#include "galileo/robot/e1/sport/sport_client.hpp"

using namespace hermesmm::core;

namespace {

bool parse_enable_control(const std::string& value) {
    return value == "true";
}

int parse_int_arg(const std::vector<std::string>& args, std::size_t index, int default_value) {
    if (index >= args.size()) {
        return default_value;
    }
    try {
        return std::stoi(args[index]);
    } catch (const std::exception&) {
        return default_value;
    }
}

bool is_zero_command(const galileo::robot::e1::PathPoint& point) {
    constexpr float kEpsilon = 1e-4f;
    return std::fabs(point.x) < kEpsilon &&
           std::fabs(point.y) < kEpsilon &&
           std::fabs(point.yaw) < kEpsilon;
}

std::string bool_to_string(bool value) {
    return value ? "true" : "false";
}

std::string build_status_json(bool charge_state,
                              float charge_percentage,
                              int system_error_code,
                              int battery_error_code,
                              const std::string& control_mode,
                              const std::string& motion_status,
                              int policy_status,
                              const galileo::robot::e1::RobotGnssData& gnss_data,
                              const galileo::robot::e1::RobotUwbData& uwb_data,
                              const lcm_types::JointTemperature& joint_temp) {
    std::ostringstream stream;
    stream << std::boolalpha << std::fixed << std::setprecision(6)
           << "{"
           << "\"charge_state\":" << charge_state << ","
           << "\"charge_percentage\":" << charge_percentage << ","
           << "\"system_error_code\":" << system_error_code << ","
           << "\"battery_error_code\":" << battery_error_code << ","
           << "\"control_mode\":\"" << control_mode << "\","
           << "\"motion_status\":\"" << motion_status << "\","
           << "\"policy_status\":" << policy_status << ","
           << "\"joint_count\":" << joint_temp.joint_num << ","
           << "\"joint_driver_temps\":[";
    for (int i = 0; i < joint_temp.joint_num; ++i) {
        if (i > 0) stream << ",";
        stream << joint_temp.joint_driver_temp[i];
    }
    stream << "],"
           << "\"joint_motor_temps\":[";
    for (int i = 0; i < joint_temp.joint_num; ++i) {
        if (i > 0) stream << ",";
        stream << joint_temp.joint_motor_temp[i];
    }
    stream << "],"
           << "\"gnss\":{"
           << "\"device_present\":" << (gnss_data.device_present != 0) << ","
           << "\"fix_valid\":" << (gnss_data.fix_valid != 0) << ","
           << "\"fix_quality\":" << gnss_data.fix_quality << ","
           << "\"source\":\"" << gnss_data.sensor_id << "\","
           << "\"latitude\":" << gnss_data.latitude << ","
           << "\"longitude\":" << gnss_data.longitude << ","
           << "\"altitude\":" << gnss_data.altitude << ","
           << "\"num_satellites\":" << gnss_data.num_satellites << ","
           << "\"speed_knots\":" << gnss_data.speed_knots << "},"
           << "\"uwb\":{"
           << "\"device_present\":" << (uwb_data.device_present != 0) << ","
           << "\"data_valid\":" << (uwb_data.position_valid != 0) << ","
           << "\"distance_m\":" << uwb_data.distance << ","
           << "\"angle_deg\":" << uwb_data.angle << ","
           << "\"pos_x_m\":" << uwb_data.x << ","
           << "\"pos_y_m\":" << uwb_data.y << "}"
           << "}";
    return stream.str();
}

std::string build_gps_json(const galileo::robot::e1::RobotGnssData& gnss_data) {
    std::ostringstream stream;
    stream << std::boolalpha << std::fixed << std::setprecision(6)
           << "{"
           << "\"device_present\":" << (gnss_data.device_present != 0) << ","
           << "\"fix_valid\":" << (gnss_data.fix_valid != 0) << ","
           << "\"fix_quality\":" << gnss_data.fix_quality << ","
           << "\"source\":\"" << gnss_data.sensor_id << "\","
           << "\"latitude\":" << gnss_data.latitude << ","
           << "\"longitude\":" << gnss_data.longitude << ","
           << "\"altitude\":" << gnss_data.altitude << ","
           << "\"num_satellites\":" << gnss_data.num_satellites << ","
           << "\"speed_knots\":" << gnss_data.speed_knots
           << "}";
    return stream.str();
}

bool wait_for_motion_status(galileo::robot::e1::RobotStateClient& robot_state,
                            hermesmm::core::HermesMMCore& core,
                            const std::string& expected_status,
                            std::chrono::milliseconds timeout) {
    constexpr auto kPollInterval = std::chrono::milliseconds(200);
    auto elapsed = std::chrono::milliseconds(0);
    while (elapsed < timeout) {
        core.ChannelEventLoop();
        const auto current_status = robot_state.GetRobotMotionStatus();
        if (current_status == expected_status) {
            std::cout << "motion status reached: " << expected_status << std::endl;
            return true;
        }
        const auto step = std::min(kPollInterval, timeout - elapsed);
        std::this_thread::sleep_for(step);
        elapsed += step;
    }
    std::cerr << "timeout waiting for motion status: " << expected_status
              << ", current: " << robot_state.GetRobotMotionStatus() << std::endl;
    return false;
}

template <typename CommandFunc>
bool send_command_with_retry(galileo::robot::e1::RobotStateClient& robot_state,
                             hermesmm::core::HermesMMCore& core,
                             const std::string& command_name,
                             CommandFunc command_func,
                             const std::string& expected_status,
                             std::chrono::milliseconds wait_timeout,
                             int max_retries = 3) {
    for (int attempt = 1; attempt <= max_retries; ++attempt) {
        if (attempt > 1) {
            std::cout << "retrying " << command_name << " (attempt " << attempt
                      << "/" << max_retries << ")" << std::endl;
        }

        const auto result = command_func();
        if (result != 0) {
            std::cerr << command_name << " command failed, result: " << result << std::endl;
            if (attempt < max_retries) {
                std::this_thread::sleep_for(std::chrono::milliseconds(1000));
            }
            continue;
        }

        if (wait_for_motion_status(robot_state, core, expected_status, wait_timeout)) {
            std::cout << command_name << " succeeded" << std::endl;
            return true;
        }

        std::cerr << command_name << ": motion status not reached after attempt " << attempt << std::endl;
    }
    std::cerr << command_name << " failed after " << max_retries << " attempts" << std::endl;
    return false;
}

int enter_control_mode(galileo::robot::e1::RobotStateClient& robot_state,
                       galileo::robot::e1::SportClient& robot_control,
                       hermesmm::core::HermesMMCore& core) {
    if (!robot_state.SetRobotControlMode("GalileoClientSdkControl")) {
        std::cerr << "failed to set robot control mode" << std::endl;
        return 1;
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(2000));

    if (!send_command_with_retry(robot_state, core, "StandDown",
            [&robot_control]() { return robot_control.StandDown(); },
            "passive", std::chrono::milliseconds(5000))) {
        std::cerr << "StandDown failed after retries" << std::endl;
        return 1;
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(10000));

    if (!send_command_with_retry(robot_state, core, "StandUp",
            [&robot_control]() { return robot_control.StandUp(); },
            "joint_default", std::chrono::milliseconds(10000))) {
        std::cerr << "StandUp failed after retries" << std::endl;
        return 1;
    }

    if (robot_control.RealtimeMotionControl() != 0) {
        std::cerr << "RealtimeMotionControl failed" << std::endl;
        return 1;
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(2000));
    return 0;
}

class Ros2MotionBridge : public rclcpp::Node {
public:
    Ros2MotionBridge(const std::string& node_name,
                     const std::string& topic_name,
                     int cmd_timeout_ms,
                     int status_interval_ms,
                     bool control_enabled,
                     hermesmm::core::HermesMMCore& hermes_mm_core,
                     galileo::robot::e1::RobotStateClient& robot_state,
                     galileo::robot::e1::SportClient& robot_control)
        : Node(node_name),
          cmd_timeout_ms_(cmd_timeout_ms),
          control_enabled_(control_enabled),
          hermes_mm_core_(hermes_mm_core),
          robot_state_(robot_state),
          robot_control_(robot_control),
          last_command_time_(std::chrono::steady_clock::now()) {
        status_publisher_ = create_publisher<std_msgs::msg::String>("/galileo/status", 10);
        gps_publisher_ = create_publisher<sensor_msgs::msg::NavSatFix>("/galileo/gps", 10);
        battery_publisher_ = create_publisher<sensor_msgs::msg::BatteryState>("/battery_state", 10);

        subscription_ = create_subscription<geometry_msgs::msg::Twist>(
            topic_name, 10,
            [this](const geometry_msgs::msg::Twist::SharedPtr msg) {
                handle_twist(*msg);
            });

        register_services();

        watchdog_timer_ = create_wall_timer(
            std::chrono::milliseconds(100),
            [this]() {
                hermes_mm_core_.ChannelEventLoop();
                watchdog_stop_if_needed();
            });

        status_timer_ = create_wall_timer(
            std::chrono::milliseconds(status_interval_ms),
            [this]() {
                publish_status();
            });

        // 注: SportClient 构造时已内置 3s 自动心跳（保活 + 服务端重启自愈），ROS2 节点无需额外创建心跳定时器
    }

private:
    struct Snapshot {
        bool charge_state;
        float charge_percentage;
        int system_error_code;
        int battery_error_code;
        std::string control_mode;
        std::string motion_status;
        int policy_status;
        galileo::robot::e1::RobotGnssData gnss_data;
        galileo::robot::e1::RobotUwbData uwb_data;
        lcm_types::JointTemperature joint_temp;
    };

    Snapshot collect_snapshot() {
        Snapshot snapshot{};
        snapshot.charge_state = robot_state_.GetChargeState();
        snapshot.charge_percentage = robot_state_.GetChargePercentage();
        snapshot.system_error_code = robot_state_.GetRobotSystemErrorCode();
        snapshot.battery_error_code = robot_state_.GetRobotBatteryErrorCode();
        snapshot.control_mode = robot_state_.GetRobotControlMode();
        snapshot.motion_status = robot_state_.GetRobotMotionStatus();
        snapshot.policy_status = robot_state_.GetRobotPolicyStatus();
        snapshot.gnss_data = robot_state_.GetRobotGnssData();
        snapshot.uwb_data = robot_state_.GetRobotUwbData();
        snapshot.joint_temp = robot_state_.GetJointTemperature();
        return snapshot;
    }

    void respond_ok(std_srvs::srv::Trigger::Response& response, const std::string& message) {
        response.success = true;
        response.message = message;
    }

    void respond_command_result(std_srvs::srv::Trigger::Response& response,
                                int result,
                                const std::string& success_message,
                                const std::string& error_message) {
        response.success = (result == 0);
        response.message = response.success
            ? success_message
            : error_message + ", ret=" + std::to_string(result);
    }

    void register_services() {
        get_sdk_version_service_ = create_service<std_srvs::srv::Trigger>(
            "/galileo/get_sdk_version",
            [this](const std::shared_ptr<std_srvs::srv::Trigger::Request>,
                   std::shared_ptr<std_srvs::srv::Trigger::Response> response) {
                respond_ok(*response, robot_state_.GetSdkVersion());
            });

        get_charge_state_service_ = create_service<std_srvs::srv::Trigger>(
            "/galileo/get_charge_state",
            [this](const std::shared_ptr<std_srvs::srv::Trigger::Request>,
                   std::shared_ptr<std_srvs::srv::Trigger::Response> response) {
                respond_ok(*response, bool_to_string(robot_state_.GetChargeState()));
            });

        get_charge_percentage_service_ = create_service<std_srvs::srv::Trigger>(
            "/galileo/get_charge_percentage",
            [this](const std::shared_ptr<std_srvs::srv::Trigger::Request>,
                   std::shared_ptr<std_srvs::srv::Trigger::Response> response) {
                respond_ok(*response, std::to_string(robot_state_.GetChargePercentage()));
            });

        get_system_error_service_ = create_service<std_srvs::srv::Trigger>(
            "/galileo/get_robot_system_error_code",
            [this](const std::shared_ptr<std_srvs::srv::Trigger::Request>,
                   std::shared_ptr<std_srvs::srv::Trigger::Response> response) {
                respond_ok(*response, std::to_string(robot_state_.GetRobotSystemErrorCode()));
            });

        get_battery_error_service_ = create_service<std_srvs::srv::Trigger>(
            "/galileo/get_robot_battery_error_code",
            [this](const std::shared_ptr<std_srvs::srv::Trigger::Request>,
                   std::shared_ptr<std_srvs::srv::Trigger::Response> response) {
                respond_ok(*response, std::to_string(robot_state_.GetRobotBatteryErrorCode()));
            });

        get_control_mode_service_ = create_service<std_srvs::srv::Trigger>(
            "/galileo/get_robot_control_mode",
            [this](const std::shared_ptr<std_srvs::srv::Trigger::Request>,
                   std::shared_ptr<std_srvs::srv::Trigger::Response> response) {
                respond_ok(*response, robot_state_.GetRobotControlMode());
            });

        get_motion_status_service_ = create_service<std_srvs::srv::Trigger>(
            "/galileo/get_robot_motion_status",
            [this](const std::shared_ptr<std_srvs::srv::Trigger::Request>,
                   std::shared_ptr<std_srvs::srv::Trigger::Response> response) {
                respond_ok(*response, robot_state_.GetRobotMotionStatus());
            });

        get_policy_status_service_ = create_service<std_srvs::srv::Trigger>(
            "/galileo/get_robot_policy_status",
            [this](const std::shared_ptr<std_srvs::srv::Trigger::Request>,
                   std::shared_ptr<std_srvs::srv::Trigger::Response> response) {
                respond_ok(*response, std::to_string(robot_state_.GetRobotPolicyStatus()));
            });

        get_gps_service_ = create_service<std_srvs::srv::Trigger>(
            "/galileo/get_robot_gps",
            [this](const std::shared_ptr<std_srvs::srv::Trigger::Request>,
                   std::shared_ptr<std_srvs::srv::Trigger::Response> response) {
                const auto snapshot = collect_snapshot();
                respond_ok(*response, build_gps_json(snapshot.gnss_data));
            });

        get_status_service_ = create_service<std_srvs::srv::Trigger>(
            "/galileo/get_status",
            [this](const std::shared_ptr<std_srvs::srv::Trigger::Request>,
                   std::shared_ptr<std_srvs::srv::Trigger::Response> response) {
                const auto snapshot = collect_snapshot();
                respond_ok(*response, build_status_json(
                    snapshot.charge_state,
                    snapshot.charge_percentage,
                    snapshot.system_error_code,
                    snapshot.battery_error_code,
                    snapshot.control_mode,
                    snapshot.motion_status,
                    snapshot.policy_status,
                    snapshot.gnss_data,
                    snapshot.uwb_data,
                    snapshot.joint_temp));
            });

        stand_up_service_ = create_service<std_srvs::srv::Trigger>(
            "/galileo/stand_up",
            [this](const std::shared_ptr<std_srvs::srv::Trigger::Request>,
                   std::shared_ptr<std_srvs::srv::Trigger::Response> response) {
                respond_command_result(*response, robot_control_.StandUp(), "stand up ok", "stand up failed");
            });

        stand_down_service_ = create_service<std_srvs::srv::Trigger>(
            "/galileo/stand_down",
            [this](const std::shared_ptr<std_srvs::srv::Trigger::Request>,
                   std::shared_ptr<std_srvs::srv::Trigger::Response> response) {
                respond_command_result(*response, robot_control_.StandDown(), "stand down ok", "stand down failed");
            });

        passive_service_ = create_service<std_srvs::srv::Trigger>(
            "/galileo/passive",
            [this](const std::shared_ptr<std_srvs::srv::Trigger::Request>,
                   std::shared_ptr<std_srvs::srv::Trigger::Response> response) {
                respond_command_result(*response, robot_control_.Passive(), "passive mode ok", "passive mode failed");
            });

        realtime_motion_control_service_ = create_service<std_srvs::srv::Trigger>(
            "/galileo/realtime_motion_control",
            [this](const std::shared_ptr<std_srvs::srv::Trigger::Request>,
                   std::shared_ptr<std_srvs::srv::Trigger::Response> response) {
                respond_command_result(
                    *response,
                    robot_control_.RealtimeMotionControl(),
                    "realtime motion control ok",
                    "realtime motion control failed");
            });

        enter_sdk_control_service_ = create_service<std_srvs::srv::Trigger>(
            "/galileo/enter_sdk_control",
            [this](const std::shared_ptr<std_srvs::srv::Trigger::Request>,
                   std::shared_ptr<std_srvs::srv::Trigger::Response> response) {
                response->success = robot_state_.SetRobotControlMode("GalileoClientSdkControl");
                response->message = response->success ? "entered sdk control" : "failed to enter sdk control";
            });

        restore_joystick_control_service_ = create_service<std_srvs::srv::Trigger>(
            "/galileo/restore_joystick_control",
            [this](const std::shared_ptr<std_srvs::srv::Trigger::Request>,
                   std::shared_ptr<std_srvs::srv::Trigger::Response> response) {
                response->success = robot_state_.SetRobotControlMode("GalileoJoystickControl");
                response->message = response->success ? "restored joystick control" : "failed to restore joystick control";
            });

        stop_move_service_ = create_service<std_srvs::srv::Trigger>(
            "/galileo/stop_move",
            [this](const std::shared_ptr<std_srvs::srv::Trigger::Request>,
                   std::shared_ptr<std_srvs::srv::Trigger::Response> response) {
                respond_command_result(*response, robot_control_.StopMove(), "stop move ok", "stop move failed");
                has_active_command_ = false;
            });
    }

    void handle_twist(const geometry_msgs::msg::Twist& msg) {
        if (!control_enabled_) {
            RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 3000,
                                 "control is disabled, cmd_vel is ignored");
            return;
        }

        galileo::robot::e1::PathPoint point{};
        point.x = static_cast<float>(msg.linear.x);
        point.y = static_cast<float>(msg.linear.y);
        point.yaw = static_cast<float>(msg.angular.z);

        last_command_time_ = std::chrono::steady_clock::now();
        if (is_zero_command(point)) {
            robot_control_.StopMove();
            has_active_command_ = false;
            return;
        }

        robot_control_.Move(point);
        has_active_command_ = true;
    }

    void watchdog_stop_if_needed() {
        if (!control_enabled_ || !has_active_command_) {
            return;
        }

        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - last_command_time_);
        if (elapsed.count() > cmd_timeout_ms_) {
            robot_control_.StopMove();
            has_active_command_ = false;
            RCLCPP_WARN(get_logger(), "cmd_vel timeout reached, robot stopped");
        }
    }

    void publish_status() {
        const auto snapshot = collect_snapshot();

        std_msgs::msg::String status_message;
        status_message.data = build_status_json(
            snapshot.charge_state,
            snapshot.charge_percentage,
            snapshot.system_error_code,
            snapshot.battery_error_code,
            snapshot.control_mode,
            snapshot.motion_status,
            snapshot.policy_status,
            snapshot.gnss_data,
            snapshot.uwb_data,
            snapshot.joint_temp);
        status_publisher_->publish(status_message);

        sensor_msgs::msg::NavSatFix gps_message;
        gps_message.header.stamp = now();
        gps_message.header.frame_id = "galileo_gps";
        gps_message.latitude = snapshot.gnss_data.latitude;
        gps_message.longitude = snapshot.gnss_data.longitude;
        gps_message.altitude = snapshot.gnss_data.altitude;
        gps_message.status.status = (snapshot.gnss_data.fix_valid != 0)
            ? sensor_msgs::msg::NavSatStatus::STATUS_FIX
            : sensor_msgs::msg::NavSatStatus::STATUS_NO_FIX;
        gps_message.status.service = sensor_msgs::msg::NavSatStatus::SERVICE_GPS;
        gps_publisher_->publish(gps_message);

        sensor_msgs::msg::BatteryState battery_message;
        battery_message.header.stamp = now();
        battery_message.percentage = snapshot.charge_percentage / 100.0f;
        battery_message.power_supply_status = snapshot.charge_state
            ? sensor_msgs::msg::BatteryState::POWER_SUPPLY_STATUS_CHARGING
            : sensor_msgs::msg::BatteryState::POWER_SUPPLY_STATUS_DISCHARGING;
        battery_message.power_supply_health = snapshot.battery_error_code == 0
            ? sensor_msgs::msg::BatteryState::POWER_SUPPLY_HEALTH_GOOD
            : sensor_msgs::msg::BatteryState::POWER_SUPPLY_HEALTH_UNSPEC_FAILURE;
        battery_message.present = true;
        battery_publisher_->publish(battery_message);

        RCLCPP_DEBUG(
            get_logger(),
            "status published: battery=%.2f%% mode=%s motion=%s gps=(%.6f, %.6f, %.2f)",
            snapshot.charge_percentage,
            snapshot.control_mode.c_str(),
            snapshot.motion_status.c_str(),
            snapshot.gnss_data.latitude,
            snapshot.gnss_data.longitude,
            snapshot.gnss_data.altitude);
    }

    int cmd_timeout_ms_;
    bool control_enabled_;
    bool has_active_command_ = false;
    hermesmm::core::HermesMMCore& hermes_mm_core_;
    galileo::robot::e1::RobotStateClient& robot_state_;
    galileo::robot::e1::SportClient& robot_control_;
    std::chrono::steady_clock::time_point last_command_time_;
    rclcpp::Publisher<std_msgs::msg::String>::SharedPtr status_publisher_;
    rclcpp::Publisher<sensor_msgs::msg::NavSatFix>::SharedPtr gps_publisher_;
    rclcpp::Publisher<sensor_msgs::msg::BatteryState>::SharedPtr battery_publisher_;
    rclcpp::Subscription<geometry_msgs::msg::Twist>::SharedPtr subscription_;
    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr get_sdk_version_service_;
    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr get_charge_state_service_;
    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr get_charge_percentage_service_;
    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr get_system_error_service_;
    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr get_battery_error_service_;
    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr get_control_mode_service_;
    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr get_motion_status_service_;
    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr get_policy_status_service_;
    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr get_gps_service_;
    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr get_status_service_;
    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr stand_up_service_;
    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr stand_down_service_;
    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr passive_service_;
    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr realtime_motion_control_service_;
    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr enter_sdk_control_service_;
    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr restore_joystick_control_service_;
    rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr stop_move_service_;
    rclcpp::TimerBase::SharedPtr watchdog_timer_;
    rclcpp::TimerBase::SharedPtr status_timer_;
};

void print_usage(const char* program) {
    std::cerr << "Usage: " << program
              << " <config_file> <enable_control> [cmd_vel_topic] [node_name] [cmd_timeout_ms] [status_interval_ms] [--ros-args ...]"
              << std::endl;
}

}  // namespace

int main(int argc, char** argv) {
    const auto args = rclcpp::remove_ros_arguments(argc, argv);
    if (args.size() < 3) {
        print_usage(argv[0]);
        return 1;
    }

    const std::string config_file = args[1];
    const bool control_enabled = parse_enable_control(args[2]);
    const std::string topic_name = args.size() > 3 ? args[3] : "/cmd_vel";
    const std::string node_name = args.size() > 4 ? args[4] : "galileo_e1_ros2_bridge";
    const int cmd_timeout_ms = parse_int_arg(args, 5, 500);
    const int status_interval_ms = parse_int_arg(args, 6, 2000);

    HermesMMCore hermes_mm_core{};
    HermesMMCore::Options options;
    options.cfg_file_path = config_file;
    hermes_mm_core.Initialize(options);

    galileo::robot::e1::ServiceClient service_client =
        std::make_shared<hermesmm::CServiceClient>("service_client", hermes_mm_core);
    // 【第三方接入提示】"galileo-app" 与 "galileo-slam" 为 Galileo 官方 APP/SLAM 专用保留角色，
    // 第三方 ROS2 节点接入请设置独立自定义角色名 (切勿复用 galileo-app / galileo-slam)，避免互相响应。
    galileo::robot::e1::RobotStateClient::SetClientRole("thirdparty-ros2-bridge");
    galileo::robot::e1::RobotStateClient robot_state(service_client, hermes_mm_core);
    galileo::robot::e1::SportClient robot_control(service_client, hermes_mm_core);
    robot_state.Init();

    std::cout << "Galileo Sdk Version: " << robot_state.GetSdkVersion() << std::endl;

    if (control_enabled) {
        std::cout << "Robot control enabled." << std::endl;
        const int ret = enter_control_mode(robot_state, robot_control, hermes_mm_core);
        if (ret != 0) {
            return ret;
        }
    }

    rclcpp::init(argc, argv);
    auto node = std::make_shared<Ros2MotionBridge>(
        node_name,
        topic_name,
        cmd_timeout_ms,
        status_interval_ms,
        control_enabled,
        hermes_mm_core,
        robot_state,
        robot_control);

    RCLCPP_INFO(node->get_logger(), "listening topic=%s node=%s timeout_ms=%d status_interval_ms=%d",
                topic_name.c_str(), node_name.c_str(), cmd_timeout_ms, status_interval_ms);

    rclcpp::spin(node);
    rclcpp::shutdown();

    if (control_enabled) {
        robot_control.StopMove();
        robot_state.SetRobotControlMode("GalileoJoystickControl");
    }

    return 0;
}

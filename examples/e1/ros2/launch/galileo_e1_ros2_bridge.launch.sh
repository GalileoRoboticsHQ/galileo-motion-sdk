#! /bin/bash

log_info()  { echo "[INFO] $1"; }
log_warn()  { echo "[WARN] $1"; }
log_error() { echo "[ERROR] $1"; }

usage() {
    echo "Usage: $0 [OPTIONS]"
    echo "Options:"
    echo "  -i, --server-ip HOST             Robot status server IP/host, default: 127.0.0.1"
    echo "  -c, --control ENABLE              Enable robot control (true/false), default: false"
    echo "  -t, --topic TOPIC                 ROS2 cmd_vel topic, default: /cmd_vel"
    echo "  -n, --node-name NAME              ROS2 node name, default: galileo_e1_ros2_bridge"
    echo "  -d, --ros-domain-id ID            Export ROS_DOMAIN_ID before launch"
    echo "  -r, --ros-setup FILE              Source ROS2 setup file, default: /opt/ros/humble/setup.bash"
    echo "  -o, --overlay-setup FILE          Source ROS2 overlay setup file"
    echo "      --cmd-timeout-ms VALUE        Stop robot if no cmd_vel arrives in time, default: 500"
    echo "      --status-interval-ms VALUE    Robot status log period, default: 2000"
    echo "  -h, --help                        Show this help message"
}

SERVER_IP="${GALILEO_SERVER_IP:-127.0.0.1}"
ENABLE_CONTROL="false"
CMD_VEL_TOPIC="/cmd_vel"
NODE_NAME="galileo_e1_ros2_bridge"
ROS_SETUP="/opt/ros/humble/setup.bash"
CMD_TIMEOUT_MS="500"
STATUS_INTERVAL_MS="2000"

while [[ $# -gt 0 ]]; do
    case $1 in
        -i|--server-ip)
            SERVER_IP="$2"
            shift 2
            ;;
        -c|--control)
            ENABLE_CONTROL="$2"
            shift 2
            ;;
        -t|--topic)
            CMD_VEL_TOPIC="$2"
            shift 2
            ;;
        -n|--node-name)
            NODE_NAME="$2"
            shift 2
            ;;
        -d|--ros-domain-id)
            ROS_DOMAIN_ID="$2"
            shift 2
            ;;
        -r|--ros-setup)
            ROS_SETUP="$2"
            shift 2
            ;;
        -o|--overlay-setup)
            ROS_OVERLAY_SETUP="$2"
            shift 2
            ;;
        --cmd-timeout-ms)
            CMD_TIMEOUT_MS="$2"
            shift 2
            ;;
        --status-interval-ms)
            STATUS_INTERVAL_MS="$2"
            shift 2
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            log_error "Unknown parameter: $1"
            usage
            exit 1
            ;;
    esac
done

if [ -z "$SERVER_IP" ]; then
    log_error "Server IP/host must not be empty."
    exit 1
fi

if [ ! -f "$ROS_SETUP" ]; then
    log_error "ROS2 setup file not found: $ROS_SETUP"
    exit 1
fi

SCRIPT_PATH="$(readlink -f "${BASH_SOURCE[0]}")"
SCRIPT_DIR="$(dirname "$SCRIPT_PATH")"
MAIN_DIR="$(dirname "$(dirname "$SCRIPT_DIR")")"

source "$ROS_SETUP"
if [ -n "$ROS_OVERLAY_SETUP" ]; then
    if [ ! -f "$ROS_OVERLAY_SETUP" ]; then
        log_error "ROS2 overlay setup file not found: $ROS_OVERLAY_SETUP"
        exit 1
    fi
    source "$ROS_OVERLAY_SETUP"
fi

if [ -n "$ROS_DOMAIN_ID" ]; then
    export ROS_DOMAIN_ID
fi

export LD_LIBRARY_PATH="$MAIN_DIR/lib:$LD_LIBRARY_PATH"

CONFIG_TEMPLATE_PATH="$MAIN_DIR/config/ros2/e1_robot_control_ros2.yaml"
CONFIG_FILE_PATH="$(mktemp "/tmp/galileo_e1_robot_control_ros2.XXXXXX.yaml")"
trap 'rm -f "$CONFIG_FILE_PATH"' EXIT
CONFIG_CONTENT="$(<"$CONFIG_TEMPLATE_PATH")"
CONFIG_CONTENT="${CONFIG_CONTENT//\{server_ip\}/$SERVER_IP}"
printf '%s\n' "$CONFIG_CONTENT" > "$CONFIG_FILE_PATH"

log_info "启动 ROS2 控制桥接示例..."
log_info "状态服务地址: $SERVER_IP"
"$MAIN_DIR/bin/e1_robot_control_ros2_bridge" \
    "$CONFIG_FILE_PATH" \
    "$ENABLE_CONTROL" \
    "$CMD_VEL_TOPIC" \
    "$NODE_NAME" \
    "$CMD_TIMEOUT_MS" \
    "$STATUS_INTERVAL_MS"

if [ $? -eq 0 ]; then
    log_info "程序已正常退出。"
else
    log_error "程序运行失败。"
    exit 1
fi

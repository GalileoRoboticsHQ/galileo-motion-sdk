#! /bin/bash

log_info()  { echo "[INFO] $1"; }
log_warn()  { echo "[WARN] $1"; }
log_error() { echo "[ERROR] $1"; }

usage() {
    echo "Usage: $0 [OPTIONS]"
    echo "Options:"
    echo "  -i, --server-ip HOST        Robot status server IP/host, default: 127.0.0.1"
    echo "  -c, --control ENABLE         Enable robot control (true/false), default: false"
    echo "  -n, --loop-count COUNT       Motion cycle count when control is enabled, default: 1"
    echo "  -h, --help                   Show this help message"
}

SERVER_IP="${GALILEO_SERVER_IP:-127.0.0.1}"
ENABLE_CONTROL="false"
MOTION_LOOP_COUNT="1"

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
        -n|--loop-count)
            MOTION_LOOP_COUNT="$2"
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

if ! [[ "$MOTION_LOOP_COUNT" =~ ^[1-9][0-9]*$ ]]; then
    log_error "Invalid loop count: $MOTION_LOOP_COUNT"
    log_error "Loop count must be a positive integer."
    exit 1
fi

SCRIPT_PATH="$(readlink -f "${BASH_SOURCE[0]}")"
SCRIPT_DIR="$(dirname "$SCRIPT_PATH")"
MAIN_DIR="$(dirname "$(dirname "$SCRIPT_DIR")")"

export LD_LIBRARY_PATH="$MAIN_DIR/lib:$LD_LIBRARY_PATH"

CONFIG_TEMPLATE_PATH="$MAIN_DIR/config/normal/c1_robot_control.yaml"
CONFIG_FILE_PATH="$(mktemp "/tmp/galileo_c1_robot_control.XXXXXX.yaml")"
trap 'rm -f "$CONFIG_FILE_PATH"' EXIT
CONFIG_CONTENT="$(<"$CONFIG_TEMPLATE_PATH")"
CONFIG_CONTENT="${CONFIG_CONTENT//\{server_ip\}/$SERVER_IP}"
printf '%s\n' "$CONFIG_CONTENT" > "$CONFIG_FILE_PATH"

log_info "启动 normal 控制示例..."
log_info "状态服务地址: $SERVER_IP, 控制使能: $ENABLE_CONTROL, 循环次数: $MOTION_LOOP_COUNT"
"$MAIN_DIR/bin/c1_robot_control" \
    "$CONFIG_FILE_PATH" \
    "$ENABLE_CONTROL" \
    "$MOTION_LOOP_COUNT"

if [ $? -eq 0 ]; then
    log_info "程序已正常退出。"
else
    log_error "程序运行失败。"
    exit 1
fi

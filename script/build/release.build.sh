#!/bin/bash

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[0;33m'
NC='\033[0m'

# 日志函数
log_info() {
    echo -e "${GREEN}[INFO]${NC} $(date '+%Y-%m-%d %H:%M:%S') $1"
}

log_warn() {
    echo -e "${YELLOW}[WARN]${NC} $(date '+%Y-%m-%d %H:%M:%S') $1"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $(date '+%Y-%m-%d %H:%M:%S') $1"
}

build_type="Release"  # 编译选项 Release or Debug
config="release" # 文件拷贝选项

script_path="${BASH_SOURCE[0]}"
while [ -h "$script_path" ]; do
    script_path="$(readlink "$script_path")"
    [[ $script_path != /* ]] && script_path="$PWD/$script_path"
done

# 获取脚本所在目录
script_dir=$(dirname "$script_path")
script_dir=$(cd "$script_dir" && pwd)

# 获取项目主目录（向上二级）
main_dir=$(cd "$script_dir/../../" && pwd)

log_info "主项目路径: $main_dir"

# 创建构建目录
create_build_dir() {
    log_info "检查构建目录: $main_dir/build"
    
    # 如果目录已存在，删除目录下的所有内容
    if [ -d "$main_dir/build" ]; then
        log_info "构建目录已存在，清理目录内容..."
        if ! rm -rf "$main_dir/build"/*; then
            log_error "清理构建目录失败"
            exit $ERROR_BUILD_FAILED
        fi
        log_info "构建目录内容已清理"
    fi
    
    # 创建构建目录
    if ! mkdir -p "$main_dir/build"; then
        log_error "创建构建目录失败"
        exit $ERROR_BUILD_FAILED
    fi
    
    log_info "构建目录就绪"
}

# 设置安装路径
setup_install_dir() {
    # 设置安装路径
    install_dir="$main_dir/build/install/$config"
    log_info "安装路径: $install_dir"
}

# 执行CMake配置
run_cmake_config() {
    log_info "开始 CMake 配置..."
    start_time=$(date +%s)
    
    cd "$main_dir/build"
    if ! cmake -DCMAKE_BUILD_TYPE="$build_type" \
               -DCMAKE_INSTALL_PREFIX="$install_dir" \
                ..; then
        log_error "CMake 配置失败"
        exit $ERROR_CMAKE_CONFIG_FAILED
    fi
    
    end_time=$(date +%s)
    log_info "CMake 配置完成，耗时 $((end_time - start_time)) 秒"
}

# 执行构建和安装
run_build_install() {
    log_info "开始编译与安装..."
    start_time=$(date +%s)
    
    if ! make install -j; then
        log_error "构建失败"
        exit $ERROR_BUILD_FAILED
    fi
    
    end_time=$(date +%s)
    log_info "编译与安装完成，耗时 $((end_time - start_time)) 秒"
}

# 拷贝文件并打包
copy_and_package() {
    log_info "开始拷贝文件并打包..."
    start_time=$(date +%s)
    
    # 定义目标目录
    sdk_dir="$main_dir/build/galileo_sdk"
    
    # 创建目标目录
    if ! mkdir -p "$sdk_dir"; then
        log_error "创建 galileo_sdk 目录失败"
        exit $ERROR_BUILD_FAILED
    fi
    
    # 拷贝 install_dir 下的所有文件到 galileo_sdk
    if ! cp -r "$install_dir"/* "$sdk_dir"/; then
        log_error "拷贝文件到 galileo_sdk 失败"
        exit $ERROR_BUILD_FAILED
    fi
    
    # 创建 output 目录
    output_dir="$main_dir/output"
    
    # 如果输出目录已存在，清空目录内容
    if [ -d "$output_dir" ]; then
        log_info "输出目录已存在，清空目录内容..."
        if ! rm -rf "$output_dir"/*; then
            log_error "清空输出目录失败"
            exit $ERROR_BUILD_FAILED
        fi
    fi
    
    # 创建 output 目录
    if ! mkdir -p "$output_dir"; then
        log_error "创建 output 目录失败"
        exit $ERROR_BUILD_FAILED
    fi
    
    # 使用 tar 打包 galileo_sdk 目录并输出到 output 目录
    package_name="galileo_sdk_$(date +%Y%m%d_%H%M%S).tar.gz"
    cd "$main_dir/build"
    if ! tar -czf "$output_dir/$package_name" galileo_sdk; then
        log_error "打包 galileo_sdk 失败"
        exit $ERROR_BUILD_FAILED
    fi
    
    end_time=$(date +%s)
    log_info "文件拷贝和打包完成，耗时 $((end_time - start_time)) 秒"
    log_info "生成的包文件: $output_dir/$package_name"
}

# 清理临时目录
cleanup_temp_dirs() {
    log_info "开始清理临时目录..."
    
    # 删除 galileo_sdk 临时目录
    sdk_dir="$main_dir/build/galileo_sdk"
    if [ -d "$sdk_dir" ]; then
        if ! rm -rf "$sdk_dir"; then
            log_warn "删除临时目录 galileo_sdk 失败"
        else
            log_info "临时目录 galileo_sdk 已删除"
        fi
    fi
    
    log_info "临时目录清理完成"
}

# 主函数
main() {
    
    # 打印参数信息
    log_info "参数信息:"
    log_info "  build_type: $build_type"
    
    # 创建构建目录
    create_build_dir
    
    # 设置安装路径
    setup_install_dir

    # 执行CMake配置
    run_cmake_config
    
    # 执行构建和安装
    run_build_install

    # 拷贝文件并打包
    copy_and_package
    
    # 清理临时目录
    cleanup_temp_dirs
    
    log_info "===== 机器DEMO构建过程完成 ====="
    exit $SUCCESS
}

# 错误处理
trap 'log_error "脚本执行被中断"; exit 130' INT TERM

# 运行主函数
main "$@"

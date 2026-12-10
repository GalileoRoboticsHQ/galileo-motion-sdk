# 快速开始

本指南帮助你在 5 分钟内完成 **Galileo Motion SDK** 的环境准备、首次连接与运动控制。

## 环境要求

| 平台 | 支持架构 / 版本 | 工具链要求 |
| :--- | :--- | :--- |
| **Linux (C++)** | Ubuntu 22.04 (`x86_64` / `aarch64`) | GCC 13.1+、CMake 3.22+（推荐 3.31） |
| **ROS 2** | ROS 2 Humble (`x86_64` / `aarch64`) | `colcon`、`rclcpp`、`geometry_msgs` |
| **Android** | `arm64-v8a` / `x86_64` (API 24+) | Android NDK r27+、Gradle / Android Studio |

## 安装与编译示例

::: code-group

```bash [Linux C++ / ROS 2]
git clone https://github.com/GalileoRoboticsHQ/galileo-motion-sdk.git
cd galileo-motion-sdk

# 编译示例程序
./script/build/release.build.sh

# 运行 E1 原生控制示例（将 <robot_ip> 替换为机器人实际 IP）
./output/galileo_sdk/launch/normal/galileo_e1_sdk.launch.sh -i <robot_ip> -c true -n 3
```

```bash [Android Demo App]
# 构建 AAR / Demo APK（真机使用 arm64-v8a，模拟器使用 x86_64）
./script/build/build_android.sh arm64-v8a

# 安装到 USB 调试已开启的安卓设备
adb install -r android/demo-app/build/outputs/apk/debug/demo-app-debug.apk
adb shell am start -n com.galileo.robot.sdk.demo/.MainActivity
```

:::

## 最小接入示例（C++ & Android）

::: warning 第三方接入角色隔离提示
`galileo-app` 与 `galileo-slam` 为 **Galileo 官方 APP / 官方 SLAM 专用保留角色**（绑定物理手柄定向交权与同角色仲裁）。第三方接入**严禁复用**这两个角色名，请务必使用独立自定义角色名（例如 `"partner-nav"`、`"thirdparty-app"`）！
:::

::: code-group

```cpp [C++ (E1/C1/X1W 通用)]
#include "HermesMM/hermesmm_core.h"
#include "galileo/robot/e1/robot_state/robot_state_client.hpp"
#include "galileo/robot/e1/sport/sport_client.hpp"

int main() {
    hermesmm::core::HermesMMCore core{};
    hermesmm::core::HermesMMCore::Options opts;
    opts.cfg_file_path = "examples/e1/normal/config/e1_robot_control.yaml";
    core.Initialize(opts);

    auto client = std::make_shared<hermesmm::CServiceClient>("service_client", core);

    // 1. 第三方务必设置自定义角色（切勿使用 galileo-app / galileo-slam）
    galileo::robot::e1::RobotStateClient::SetClientRole("thirdparty-ctrl");

    galileo::robot::e1::RobotStateClient state(client, core);
    galileo::robot::e1::SportClient sport(client, core);
    state.Init();  // 移动端/低带宽场景可用 state.Init(false) 关闭 1kHz 高频流

    // SportClient 构造时已内置 3s 自动心跳（保活 + 服务端重启自愈），无需手动调用！

    // 2. 申请控制权并控车
    if (state.SetRobotControlMode("GalileoClientSdkControl")) {
        sport.StandUp();
        sport.RealtimeMotionControl();
        sport.Move({0.3f, 0.0f, 0.0f});  // 移动期间建议约 10Hz 发送
        sport.StopMove();
    }

    // 3. 退出控车时显式安全释放控制权
    sport.ReleaseControl();
    return 0;
}
```

```java [Android Java]
// 1. 创建连接（底层默认开启 3s 自动心跳，移动端默认关闭 1kHz 高频流）
GalileoRobotConfig config = GalileoRobotConfig.builder()
        .robotIp("192.168.144.130")
        // 第三方 Android App 请使用独立自定义角色（切勿复用 ROLE_APP / ROLE_SLAM）
        .clientRole("partner-app")
        .build();

try (GalileoRobot robot = GalileoRobot.create(context, config)) {
    // 2. 申请 SDK 控制权并执行动作
    if (robot.getStateClient().enterSdkControl()) {
        robot.getSportClient().standUp();
        robot.getSportClient().realtimeMotionControl();
        robot.getSportClient().move(0.3f, 0.0f, 0.0f);
        robot.getSportClient().stopMove();
    }

    // 3. 读取非阻塞本地状态快照
    float battery = robot.getStateClient().getChargePercentage();
    String mode = robot.getStateClient().getRobotControlMode();

    // 4. 释放控制权（close() 时自动回收后台心跳线程）
    robot.getSportClient().releaseControl();
}
```

:::

## 下一步

- 阅读 [架构、控制权仲裁与内置心跳](/guide/architecture) 了解多端协作、物理手柄优先与重启自愈原理；
- 查阅 [C++ SportClient](/api/cpp-sport-client)、[C++ RobotStateClient](/api/cpp-robot-state-client) 或 [Android Java SDK](/api/android-sdk) 完整接口；
- 查阅 [支持机型、策略码与错误码](/api/policies-and-errors) 速查表。

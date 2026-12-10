# Getting Started

Get up and running with **Galileo Motion SDK** in under 5 minutes across Linux C++, ROS 2, and Android.

## Prerequisites

| Platform | Target / OS | Toolchain |
| :--- | :--- | :--- |
| **Linux (C++)** | Ubuntu 22.04 (`x86_64` / `aarch64`) | GCC 13.1+, CMake 3.22+ (3.31 recommended) |
| **ROS 2** | ROS 2 Humble (`x86_64` / `aarch64`) | `colcon`, `rclcpp`, `geometry_msgs` |
| **Android** | `arm64-v8a` / `x86_64` (API 24+) | Android NDK r27+, Gradle / Android Studio |

## Build & Run Examples

::: code-group

```bash [Linux C++ / ROS 2]
git clone https://github.com/GalileoRoboticsHQ/galileo-motion-sdk.git
cd galileo-motion-sdk

# Build example executables
./script/build/release.build.sh

# Run the E1 native control example (replace <robot_ip>)
./output/galileo_sdk/launch/normal/galileo_e1_sdk.launch.sh -i <robot_ip> -c true -n 3
```

```bash [Android Demo App]
# Build AAR / Demo APK (use arm64-v8a for physical devices, x86_64 for emulators)
./script/build/build_android.sh arm64-v8a

# Install onto a USB-debugging-enabled Android device
adb install -r android/demo-app/build/outputs/apk/debug/demo-app-debug.apk
adb shell am start -n com.galileo.robot.sdk.demo/.MainActivity
```

:::

## Minimal Integration (C++ & Android)

::: warning Third-Party Role Isolation Notice
`galileo-app` and `galileo-slam` are **reserved exclusively for Galileo's official App and SLAM**. Third-party integrations **must not** reuse these role names — always set a distinct custom role (e.g. `"partner-nav"` or `"thirdparty-app"`) before `Init()`.
:::

::: code-group

```cpp [C++ (E1/C1/X1W)]
#include "HermesMM/hermesmm_core.h"
#include "galileo/robot/e1/robot_state/robot_state_client.hpp"
#include "galileo/robot/e1/sport/sport_client.hpp"

int main() {
    hermesmm::core::HermesMMCore core{};
    hermesmm::core::HermesMMCore::Options opts;
    opts.cfg_file_path = "examples/e1/normal/config/e1_robot_control.yaml";
    core.Initialize(opts);

    auto client = std::make_shared<hermesmm::CServiceClient>("service_client", core);

    // 1. Set a unique custom role (do NOT reuse galileo-app / galileo-slam)
    galileo::robot::e1::RobotStateClient::SetClientRole("thirdparty-ctrl");

    galileo::robot::e1::RobotStateClient state(client, core);
    galileo::robot::e1::SportClient sport(client, core);
    state.Init();  // Use state.Init(false) on Wi-Fi / mobile to disable 1 kHz streams

    // SportClient automatically runs a built-in 3s heartbeat & -7 auto-reconnect!

    // 2. Acquire SDK control ownership and command motion
    if (state.SetRobotControlMode("GalileoClientSdkControl")) {
        sport.StandUp();
        sport.RealtimeMotionControl();
        sport.Move({0.3f, 0.0f, 0.0f});  // Stream ~10 Hz while moving
        sport.StopMove();
    }

    // 3. Explicitly release control ownership when finished
    sport.ReleaseControl();
    return 0;
}
```

```java [Android Java]
// 1. Connect (3s auto-heartbeat enabled by default; 1 kHz streams off by default on mobile)
GalileoRobotConfig config = GalileoRobotConfig.builder()
        .robotIp("192.168.144.130")
        // Third-party Android apps MUST use a custom role (do NOT reuse ROLE_APP / ROLE_SLAM)
        .clientRole("partner-app")
        .build();

try (GalileoRobot robot = GalileoRobot.create(context, config)) {
    // 2. Acquire SDK control and send motion commands
    if (robot.getStateClient().enterSdkControl()) {
        robot.getSportClient().standUp();
        robot.getSportClient().realtimeMotionControl();
        robot.getSportClient().move(0.3f, 0.0f, 0.0f);
        robot.getSportClient().stopMove();
    }

    // 3. Non-blocking local state snapshot reads
    float battery = robot.getStateClient().getChargePercentage();
    String mode = robot.getStateClient().getRobotControlMode();

    // 4. Release control (close() automatically stops the background heartbeat thread)
    robot.getSportClient().releaseControl();
}
```

:::

## Next Steps

- Learn about multi-client arbitration, physical gamepad priority, and built-in reconnection in [Architecture, Arbitration & Heartbeat](/en/guide/architecture);
- Browse the [C++ SportClient](/en/api/cpp-sport-client), [C++ RobotStateClient](/en/api/cpp-robot-state-client), or [Android Java SDK](/en/api/android-sdk) references;
- Check [Models, Policies & Error Codes](/en/api/policies-and-errors).

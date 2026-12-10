# ROS 2 Bridge Guide

The SDK includes ready-to-use **ROS 2 Humble** bridge examples under `examples/e1/ros2` and `examples/c1/ros2` that subscribe to `/cmd_vel` (`geometry_msgs/msg/Twist`) and forward velocity commands to the robot chassis while publishing status JSON.

## Build & Launch

```bash
# Source ROS 2 Humble
source /opt/ros/humble/setup.bash

# Build SDK examples (ROS 2 bridge nodes are built automatically when ROS 2 is detected)
./script/build/release.build.sh

# Launch the E1 ROS 2 bridge
./output/galileo_sdk/launch/ros2/galileo_e1_ros2_bridge.launch.sh \
  -i <robot_ip> \
  -c true \
  -t /cmd_vel \
  -d 0
```

> Use `galileo_c1_ros2_bridge.launch.sh` for C1 series robots with the exact same arguments.

## Launch Arguments

| Flag | Description | Example |
| :--- | :--- | :--- |
| `-i` | Robot IP address | `-i 192.168.144.130` |
| `-c` | Enable control (`true` to drive, `false` for read-only telemetry) | `-c true` |
| `-t` | Velocity topic to subscribe to | `-t /cmd_vel` |
| `-d` | `ROS_DOMAIN_ID` | `-d 0` |

## Integration Notes

1. **Client Role**: The bridge example defaults to `"thirdparty-ros2-bridge"`. If you build a custom ROS 2 navigation node, assign your own unique custom role name — **never reuse `galileo-slam` or `galileo-app`**.
2. **Built-In Heartbeat**: `SportClient` automatically maintains the `3 s` heartbeat and `-7` server-restart recovery internally; your ROS 2 node does **not** need a custom heartbeat timer.
3. **Twist Mapping**:
   - `msg.linear.x` → `PathPoint.x` (forward velocity, m/s)
   - `msg.linear.y` → `PathPoint.y` (lateral velocity, m/s)
   - `msg.angular.z` → `PathPoint.yaw` (yaw rate, rad/s)
4. **Velocity Safety Timeout**: When `/cmd_vel` stops arriving, the bridge sends a zero-velocity frame; even if the node crashes abruptly, the on-robot server automatically zeroes chassis velocity after `1 s`.

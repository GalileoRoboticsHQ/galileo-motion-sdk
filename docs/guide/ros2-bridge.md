# ROS 2 桥接指南

SDK 在 `examples/e1/ros2` 与 `examples/c1/ros2` 中内置了完整的 **ROS 2 Humble** 桥接示例，订阅标准 `/cmd_vel`（`geometry_msgs/msg/Twist`）并转发到机器人底盘控制通道，同时发布机器人状态 JSON。

## 编译与启动

```bash
# 确保已加载 ROS 2 Humble 环境
source /opt/ros/humble/setup.bash

# 编译 SDK 示例（检测到 ROS 2 后会自动编译 ros2 桥接节点）
./script/build/release.build.sh

# 启动 E1 ROS 2 桥接节点
./output/galileo_sdk/launch/ros2/galileo_e1_ros2_bridge.launch.sh \
  -i <robot_ip> \
  -c true \
  -t /cmd_vel \
  -d 0
```

> C1 系列使用 `galileo_c1_ros2_bridge.launch.sh`，参数完全一致。

## 常用启动参数

| 参数 | 说明 | 示例 |
| :--- | :--- | :--- |
| `-i` | 机器人 IP 地址 | `-i 192.168.144.130` |
| `-c` | 是否允许控制（`true` 控车，`false` 仅观测状态） | `-c true` |
| `-t` | 订阅的速度话题名 | `-t /cmd_vel` |
| `-d` | `ROS_DOMAIN_ID` | `-d 0` |

## 节点集成要点

1. **角色设置**：示例默认使用 `"thirdparty-ros2-bridge"`；若你基于此封装自有导航节点，请使用独立自定义角色名，**切勿复用官方保留角色 `galileo-slam` / `galileo-app`**。
2. **心跳保活**：`SportClient` 构造时已内置 `3s` 自动心跳（含服务端重启 `-7` 自愈），ROS 2 节点**无需再自建心跳定时器**。
3. **速度映射**：
   - `msg.linear.x` → `PathPoint.x`（前进速度，m/s）
   - `msg.linear.y` → `PathPoint.y`（横移速度，m/s）
   - `msg.angular.z` → `PathPoint.yaw`（转向角速度，rad/s）
4. **超时保护**：当 `/cmd_vel` 停止发布后，节点会发送一次零速指令；即便进程异常中断，车端服务端也会在 `1s` 后自动将底盘速度归零。

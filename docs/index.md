---
layout: home

hero:
  name: Galileo Motion SDK
  text: 跨平台机器人运动控制与遥测 SDK
  tagline: 面向 Galileo 四足/轮足机器人的高层运动控制、多客户端仲裁与实时状态订阅工具包（C++ / ROS 2 / Android）
  actions:
    - theme: brand
      text: 快速开始
      link: /guide/getting-started
    - theme: alt
      text: C++ API 参考
      link: /api/cpp-sport-client
    - theme: alt
      text: Android SDK
      link: /api/android-sdk
    - theme: alt
      text: English Docs
      link: /en/

features:
  - icon: 🦾
    title: 统一高层运动控制
    details: 一套接口覆盖 C1 / C1W / E1 / E1W / X1W 机型，支持站立、趴下、摔倒恢复、急停、实时速度控制、动作透传与策略切换。
  - icon: 🔐
    title: 多客户端令牌仲裁与角色隔离
    details: 服务端签发唯一令牌实现独占控车、强制接管与物理手柄优先保护；支持自定义角色区分多端业务。
  - icon: 💓
    title: 内置 3s 自动心跳与断连自愈
    details: 构造 SportClient 或 GalileoRobot.create() 自动保活，业务层零调用；服务端重启返回 -7 自动以原角色重注册恢复。
  - icon: 📡
    title: 100Hz / 1kHz 遥测与自适应外设感知
    details: 非阻塞本地缓存涵盖电池、关节状态、过温明细、IMU、摇杆以及自适应插拔检测的 RTK / UWB / 4G-GPS 定位与测距数据；移动端可按需关闭 1kHz 流。
  - icon: 🎛️
    title: MCU3 外设控制与整机状态健康
    details: 支持补光灯、静音/均衡/强冷及自定义风扇转速、RGB 灯效（掉电持久化）、雷达电源、上位机硬急停，以及动态能力发现与系统状态机清错。
  - icon: 🛡️
    title: 全平台支持与安全边界
    details: 提供 Linux x86_64 / aarch64、ROS 2 Humble 与 Android arm64-v8a / x86_64 原生库；1s 速度自动归零、10s 在线看门狗解耦与 ZMQ RPC 串行锁保护。
---

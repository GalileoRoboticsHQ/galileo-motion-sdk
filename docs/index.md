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
    title: 100Hz / 1kHz 状态遥测订阅
    details: 基于 Zenoh/HermesMM 的非阻塞本地缓存读取，涵盖电池、关节温度、GPS、IMU、关节状态与摇杆值；移动端可按需关闭 1kHz 高频流。
  - icon: 📱
    title: 全平台原生支持
    details: 提供 Linux x86_64 / aarch64 动态库、ROS 2 Humble 桥接节点及 Android arm64-v8a / x86_64 JNI + Java SDK。
  - icon: 🛡️
    title: 安全边界与线程安全
    details: 1s 速度超时自动归零与 10s 在线看门狗解耦；全 SDK ZMQ RPC 内置串行锁保护，多线程并发调用零冲突。
---

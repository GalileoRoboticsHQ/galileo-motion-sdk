---
layout: home

hero:
  name: Galileo Motion SDK
  text: Multi-Platform Robot Motion & Telemetry SDK
  tagline: High-level motion control, multi-client arbitration, and real-time state telemetry for Galileo quadruped and wheeled-legged robots (C++ / ROS 2 / Android).
  actions:
    - theme: brand
      text: Get Started
      link: /en/guide/getting-started
    - theme: alt
      text: C++ API Reference
      link: /en/api/cpp-sport-client
    - theme: alt
      text: Android SDK
      link: /en/api/android-sdk
    - theme: alt
      text: 简体中文
      link: /

features:
  - icon: 🦾
    title: Unified High-Level Motion Control
    details: One consistent API across C1, C1W, E1, E1W, and X1W models — stand up/down, fall recovery, passive e-stop, velocity streaming, action passthrough, and policy switching.
  - icon: 🔐
    title: Multi-Client Token Arbitration
    details: Server-issued unique tokens enforce exclusive control ownership, forced takeover, physical gamepad priority, and role isolation across concurrent clients.
  - icon: 💓
    title: Built-In 3s Auto-Heartbeat & Reconnect
    details: Zero boilerplate keepalive out of the box on C++, ROS 2, and Android. Automatically re-registers with the original role on server restart (-7).
  - icon: 📡
    title: 100 Hz / 1 kHz State Telemetry
    details: Non-blocking pub/sub snapshot getters for battery, joint temperatures, GPS, IMU, joint states, and joystick velocity — with opt-in 1 kHz streams for Wi-Fi mobile apps.
  - icon: 📱
    title: Cross-Platform Native Libraries
    details: Prebuilt libraries for Linux x86_64 & aarch64, ROS 2 Humble bridge examples, and Android arm64-v8a / x86_64 JNI + Java SDK.
  - icon: 🛡️
    title: Safety-First & Thread-Safe
    details: Independent 1s velocity auto-zero and 10s communication watchdog; internal ZMQ RPC serialization prevents multi-thread socket races.
---

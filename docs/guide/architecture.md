# 架构、控制权仲裁与内置心跳

## 通信架构

Galileo Motion SDK 基于 **HermesMM** 混合通信层，将**强一致性控制面**与**低延迟数据面**分离：

<div style="overflow-x:auto;margin:1.25rem 0;padding:1rem;border:1px solid var(--vp-c-divider);border-radius:10px;background:var(--vp-c-bg-soft);">
<svg viewBox="0 0 760 245" width="100%" style="max-width:760px;display:block;margin:0 auto;font-family:var(--vp-font-family-base);" xmlns="http://www.w3.org/2000/svg">
  <defs>
    <marker id="arrow" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="7" markerHeight="7" orient="auto-start-reverse">
      <path d="M 0 1 L 10 5 L 0 9 z" fill="#3b82f6"/>
    </marker>
    <marker id="arrow-green" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="7" markerHeight="7" orient="auto-start-reverse">
      <path d="M 0 1 L 10 5 L 0 9 z" fill="#10b981"/>
    </marker>
  </defs>
  <!-- Client Box -->
  <rect x="16" y="20" width="215" height="205" rx="10" fill="none" stroke="#3b82f6" stroke-width="1.8"/>
  <text x="123" y="44" text-anchor="middle" fill="currentColor" font-size="13" font-weight="700">SDK 客户端 (C++ / ROS 2 / Android)</text>
  <rect x="32" y="60" width="183" height="44" rx="7" fill="#3b82f6" fill-opacity="0.12" stroke="#3b82f6"/>
  <text x="123" y="80" text-anchor="middle" fill="currentColor" font-size="12" font-weight="600">SportClient</text>
  <text x="123" y="96" text-anchor="middle" fill="currentColor" font-size="10.5" opacity="0.8">动作/策略 + 内置 3s 自动心跳</text>
  <rect x="32" y="116" width="183" height="44" rx="7" fill="#10b981" fill-opacity="0.12" stroke="#10b981"/>
  <text x="123" y="136" text-anchor="middle" fill="currentColor" font-size="12" font-weight="600">RobotStateClient</text>
  <text x="123" y="152" text-anchor="middle" fill="currentColor" font-size="10.5" opacity="0.8">100Hz / 1kHz 本地快照缓存</text>
  <rect x="32" y="172" width="183" height="38" rx="7" fill="#f59e0b" fill-opacity="0.12" stroke="#f59e0b"/>
  <text x="123" y="195" text-anchor="middle" fill="currentColor" font-size="11" font-weight="600">ClientToken (RPC 串行 + -7 重连)</text>

  <!-- Transport Arrows -->
  <line x1="231" y1="82" x2="495" y2="82" stroke="#3b82f6" stroke-width="1.8" marker-end="url(#arrow)" marker-start="url(#arrow)"/>
  <text x="363" y="66" text-anchor="middle" fill="#3b82f6" font-size="11.5" font-weight="600">控制面 ZMQ RPC (TCP :5555)</text>
  <text x="363" y="99" text-anchor="middle" fill="currentColor" font-size="10" opacity="0.8">RegisterClient / Heartbeat / SetAction / SetMode / ReleaseControl</text>

  <line x1="231" y1="145" x2="495" y2="145" stroke="#10b981" stroke-width="1.8" marker-end="url(#arrow-green)" marker-start="url(#arrow-green)"/>
  <text x="363" y="130" text-anchor="middle" fill="#10b981" font-size="11.5" font-weight="600">数据面 Zenoh Pub/Sub (TCP :7450)</text>
  <text x="363" y="162" text-anchor="middle" fill="currentColor" font-size="10" opacity="0.8">上行: sdk_control_user_command_v2 (带令牌)</text>
  <text x="363" y="177" text-anchor="middle" fill="currentColor" font-size="10" opacity="0.8">下行: 10 路状态遥测 (电池/GNSS/UWB/关节/IMU/摇杆)</text>

  <!-- Server Box -->
  <rect x="500" y="20" width="244" height="205" rx="10" fill="none" stroke="#6366f1" stroke-width="1.8"/>
  <text x="622" y="44" text-anchor="middle" fill="currentColor" font-size="13" font-weight="700">车端 GalileoMonitorManager</text>
  <rect x="516" y="60" width="212" height="50" rx="7" fill="#6366f1" fill-opacity="0.12" stroke="#6366f1"/>
  <text x="622" y="81" text-anchor="middle" fill="currentColor" font-size="12" font-weight="600">GalileoSdkServerService</text>
  <text x="622" y="98" text-anchor="middle" fill="currentColor" font-size="10.5" opacity="0.8">Token 独占仲裁 + 10s 看门狗 + 1s 归零</text>
  <rect x="516" y="122" width="212" height="40" rx="7" fill="#ef4444" fill-opacity="0.12" stroke="#ef4444"/>
  <text x="622" y="146" text-anchor="middle" fill="currentColor" font-size="11.5" font-weight="600">物理手柄最高优先级覆盖 (-8)</text>
  <rect x="516" y="172" width="212" height="38" rx="7" fill="#10b981" fill-opacity="0.12" stroke="#10b981"/>
  <text x="622" y="195" text-anchor="middle" fill="currentColor" font-size="11.5" font-weight="600">运动控制核心 (Motion Control)</text>
</svg>
</div>

## 多客户端控制权仲裁

当多个设备/进程同时连接同一台机器人时，服务端通过**唯一令牌（Token）**保证同一时刻仅有一个 SDK 客户端拥有控制权：

- **自动注册**：首次调用控制接口或带角色初始化时，SDK 自动调用 `RegisterClient` 获取服务端分配的 64 位唯一令牌（同进程所有 Client 共享）。
- **独占申请**：`SetRobotControlMode("GalileoClientSdkControl")` 成功则绑定为 `owner`；若已被其他客户端占用则返回失败（错误码 `-5`）。
- **非持有者过滤**：非 `owner` 发出的控制 RPC 返回 `-6`，速度话题 `sdk_control_user_command_v2` 会被服务端按令牌过滤丢弃。
- **显式抢占与释权**：
  - `ForceSetControlMode()` 可越过 `-5` 强制接管其他 SDK 客户端（服务端记录审计日志）；
  - `ReleaseControl()` 可幂等、安全地释放自身持有的控制权并切回手柄模式（不会干扰其他 owner）。
- **急停特例**：`Passive()`（软泄力）与 `SetHardwareEstop()`（MCU3 上位机硬急停）始终免运动控制权校验，任何已连接客户端均可触发安全保护。

## 物理手柄优先与角色隔离

::: danger 官方保留角色声明（第三方必读）
- **`galileo-app`** 与 **`galileo-slam`** 是 **Galileo 官方 APP 与官方 SLAM 的专用保留角色**，服务端将其绑定到物理手柄定向交权键（`UP+Y` / `RB+A`）和同角色活跃仲裁。
- **第三方应用或二次开发严禁复用 `galileo-app` / `galileo-slam`！** 请务必在 `Init()` 之前设置独立的自定义角色名（例如 `"partner-nav"`、`"thirdparty-app"`）。服务端检测到多个活跃客户端共享保留角色时会输出 `Role conflict warning` 告警。
:::

- **物理优先保护**：当物理遥控器接管（`GalileoJoystickControl`）时，所有客户端的切控 / `ForceSetControlMode()` 均被拒绝并返回 **`-8`**。
- **解除物理锁的方式**：
  1. 物理手柄按定向交权键（`RB+A` 交权给官方 SLAM，`UP+Y` 交权给官方 APP）；
  2. 物理手柄离线超过 `2s` 后自动解锁；
  3. 远程运维/无手柄场景调用 `SportClient::ReleaseGamepadOverride(reason)` 显式清锁（服务端留痕审计），随后再调用 `ForceSetControlMode()` 切入 SDK 控制。

## 内置 3s 自动心跳与服务端重启自愈

SDK 已将心跳与断连自愈完全内置，业务层**零代码负担**：

1. **控车静止 10s 保活 vs 1s 速度自动归零**：
   - 停止发送 `Move()` 超过 `1s`，服务端自动将底盘速度归零（确保安全），但**不会释放控制权、不会报 Offline 告警**；
   - `SportClient` 构造时自动启动内置 `3s` 后台心跳线程（首拍延迟 `3s`，不与构造后立即调用的 `SetClientRole()`/`Init()` 竞态；析构自动停止），持续刷新 10s 看门狗与 120s 活跃窗口。**老代码中 100ms 定时发零速指令的循环可直接移除。**
2. **服务端重启 `-7` 自动重注册**：
   - 当车端 `GalileoMonitorManager` 重启后，旧令牌失效并返回 `-7`；
   - SDK 收到 `-7` 后**自动以原角色重新调用 `RegisterClient` 获取新令牌并重试本次 RPC**，客户端进程无需重启（服务端重启后回到默认手柄模式，业务侧按需重新申请 SDK 控制即可）。
3. **多线程并发安全**：
   - 底层 ZMQ `REQ` 套接字非线程安全；SDK 通过 `ClientToken::CallRpc()` 对全部 RPC 调用做统一串行化保护，内置心跳线程与业务控制线程并发调用完全安全。

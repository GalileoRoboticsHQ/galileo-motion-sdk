# Architecture, Arbitration & Built-In Heartbeat

## Communication Architecture

Galileo Motion SDK uses **HermesMM** to cleanly separate a strongly consistent **control plane (ZMQ RPC)** from a low-latency **data plane (Zenoh Pub/Sub)**:

<div style="overflow-x:auto;margin:1.25rem 0;padding:1rem;border:1px solid var(--vp-c-divider);border-radius:10px;background:var(--vp-c-bg-soft);">
<svg viewBox="0 0 760 245" width="100%" style="max-width:760px;display:block;margin:0 auto;font-family:var(--vp-font-family-base);" xmlns="http://www.w3.org/2000/svg">
  <defs>
    <marker id="arrow-en" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="7" markerHeight="7" orient="auto-start-reverse">
      <path d="M 0 1 L 10 5 L 0 9 z" fill="#3b82f6"/>
    </marker>
    <marker id="arrow-green-en" viewBox="0 0 10 10" refX="8" refY="5" markerWidth="7" markerHeight="7" orient="auto-start-reverse">
      <path d="M 0 1 L 10 5 L 0 9 z" fill="#10b981"/>
    </marker>
  </defs>
  <rect x="16" y="20" width="215" height="205" rx="10" fill="none" stroke="#3b82f6" stroke-width="1.8"/>
  <text x="123" y="44" text-anchor="middle" fill="currentColor" font-size="13" font-weight="700">SDK Client (C++ / ROS 2 / Android)</text>
  <rect x="32" y="60" width="183" height="44" rx="7" fill="#3b82f6" fill-opacity="0.12" stroke="#3b82f6"/>
  <text x="123" y="80" text-anchor="middle" fill="currentColor" font-size="12" font-weight="600">SportClient</text>
  <text x="123" y="96" text-anchor="middle" fill="currentColor" font-size="10.5" opacity="0.8">Actions / Policies + 3s Auto-HB</text>
  <rect x="32" y="116" width="183" height="44" rx="7" fill="#10b981" fill-opacity="0.12" stroke="#10b981"/>
  <text x="123" y="136" text-anchor="middle" fill="currentColor" font-size="12" font-weight="600">RobotStateClient</text>
  <text x="123" y="152" text-anchor="middle" fill="currentColor" font-size="10.5" opacity="0.8">100 Hz / 1 kHz Local Snapshots</text>
  <rect x="32" y="172" width="183" height="38" rx="7" fill="#f59e0b" fill-opacity="0.12" stroke="#f59e0b"/>
  <text x="123" y="195" text-anchor="middle" fill="currentColor" font-size="11" font-weight="600">ClientToken (RPC Lock + -7 Retry)</text>

  <line x1="231" y1="82" x2="495" y2="82" stroke="#3b82f6" stroke-width="1.8" marker-end="url(#arrow-en)" marker-start="url(#arrow-en)"/>
  <text x="363" y="66" text-anchor="middle" fill="#3b82f6" font-size="11.5" font-weight="600">Control Plane: ZMQ RPC (TCP :5555)</text>
  <text x="363" y="99" text-anchor="middle" fill="currentColor" font-size="10" opacity="0.8">RegisterClient / Heartbeat / SetAction / SetMode / ReleaseControl</text>

  <line x1="231" y1="145" x2="495" y2="145" stroke="#10b981" stroke-width="1.8" marker-end="url(#arrow-green-en)" marker-start="url(#arrow-green-en)"/>
  <text x="363" y="130" text-anchor="middle" fill="#10b981" font-size="11.5" font-weight="600">Data Plane: Zenoh Pub/Sub (TCP :7450)</text>
  <text x="363" y="162" text-anchor="middle" fill="currentColor" font-size="10" opacity="0.8">Uplink: sdk_control_user_command_v2 (token-tagged)</text>
  <text x="363" y="177" text-anchor="middle" fill="currentColor" font-size="10" opacity="0.8">Downlink: 10 telemetry topics (Battery / GNSS / UWB / Joints / IMU / Joystick)</text>

  <rect x="500" y="20" width="244" height="205" rx="10" fill="none" stroke="#6366f1" stroke-width="1.8"/>
  <text x="622" y="44" text-anchor="middle" fill="currentColor" font-size="13" font-weight="700">On-Robot GalileoMonitorManager</text>
  <rect x="516" y="60" width="212" height="50" rx="7" fill="#6366f1" fill-opacity="0.12" stroke="#6366f1"/>
  <text x="622" y="81" text-anchor="middle" fill="currentColor" font-size="12" font-weight="600">GalileoSdkServerService</text>
  <text x="622" y="98" text-anchor="middle" fill="currentColor" font-size="10.5" opacity="0.8">Token Arbitration + 10s WD + 1s Zero</text>
  <rect x="516" y="122" width="212" height="40" rx="7" fill="#ef4444" fill-opacity="0.12" stroke="#ef4444"/>
  <text x="622" y="146" text-anchor="middle" fill="currentColor" font-size="11.5" font-weight="600">Physical Gamepad Priority Lock (-8)</text>
  <rect x="516" y="172" width="212" height="38" rx="7" fill="#10b981" fill-opacity="0.12" stroke="#10b981"/>
  <text x="622" y="195" text-anchor="middle" fill="currentColor" font-size="11.5" font-weight="600">Motion Control Core</text>
</svg>
</div>

## Multi-Client Control Arbitration

When multiple processes or devices connect to the same robot simultaneously, server-assigned 64-bit tokens enforce exclusive ownership:

- **Automatic Registration**: On first control call (or during `Init()` when a role is set), the SDK calls `RegisterClient` and shares the resulting token across all clients in the process.
- **Exclusive Acquisition**: `SetRobotControlMode("GalileoClientSdkControl")` claims ownership when free, renews if already owned by you, and fails with server error `-5` if held by another client.
- **Non-Owner Filtering**: Control RPCs from non-owners return `-6`, and velocity messages on `sdk_control_user_command_v2` are filtered by token on the server.
- **Preemption & Explicit Release**:
  - `ForceSetControlMode()` bypasses `-5` to preempt another SDK client (audited in server logs);
  - `ReleaseControl()` safely and idempotently releases your own ownership without disturbing other owners.
- **Safety E-Stop Exception**: Both `Passive()` (soft slack) and `SetHardwareEstop()` (MCU3 host hardware E-Stop) always bypass motion ownership checks so any connected client can trigger safety protection.

## Physical Gamepad Priority & Role Isolation

::: danger Reserved Official Roles (Must-Read for Third-Party Developers)
- **`galileo-app`** and **`galileo-slam`** are **reserved exclusively for Galileo's official App and SLAM**. The server binds these roles to physical gamepad handover (`UP+Y` / `RB+A`) and same-role arbitration.
- **Third-party applications MUST NOT reuse `galileo-app` or `galileo-slam`.** Always assign your own unique role name (e.g. `"partner-nav"`, `"thirdparty-app"`). The server logs a `Role conflict warning` if multiple active clients share a reserved role.
:::

- **Physical Priority (`-8`)**: While the physical gamepad is active (`GalileoJoystickControl`), client mode switches and `ForceSetControlMode()` return **`-8`**.
- **Releasing the Physical Lock**:
  1. Hand over via the physical gamepad (`RB+A` → official SLAM, `UP+Y` → official App);
  2. Automatic release if the physical gamepad stays offline for `> 2 s`;
  3. Remote/headless recovery via `SportClient::ReleaseGamepadOverride(reason)` (audited in server logs), followed by `ForceSetControlMode()`.

## Built-In 3s Auto-Heartbeat & Auto-Reconnection

1. **Decoupled 10s Watchdog & 1s Velocity Safety Auto-Zero**:
   - Stopping `Move()` commands causes the server to automatically zero chassis velocity after `1 s` without dropping control ownership or raising an offline fault;
   - Constructing `SportClient` (or calling `GalileoRobot.create()`) automatically starts a built-in `3 s` background heartbeat (delayed by 1 full interval so it never races with `SetClientRole()`/`Init()`, and stopped cleanly on destruction). **No manual heartbeat timer or 100 ms zero-velocity loop is needed.**
2. **Transparent Server-Restart Recovery (`-7`)**:
   - When `GalileoMonitorManager` restarts, old tokens return `-7`. The SDK automatically calls `RegisterClient` with the original role and retries the RPC without restarting your process (re-acquire SDK control mode if needed after restart).
3. **Thread-Safe RPC Serialization**:
   - Because ZMQ `REQ` sockets are not thread-safe, all SDK RPCs are serialized through `ClientToken::CallRpc()`, ensuring safe concurrent calls from the built-in heartbeat thread and application threads.

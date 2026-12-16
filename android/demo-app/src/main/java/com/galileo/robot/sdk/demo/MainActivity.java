package com.galileo.robot.sdk.demo;

import android.annotation.SuppressLint;
import android.app.Activity;
import android.content.Context;
import android.graphics.Color;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

import com.galileo.robot.sdk.GalileoRobot;
import com.galileo.robot.sdk.GalileoRobotConfig;
import com.galileo.robot.sdk.GalileoSdkException;
import com.galileo.robot.sdk.RobotStateClient;
import com.galileo.robot.sdk.model.JointTemperature;
import com.galileo.robot.sdk.model.RobotGnssData;

import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.atomic.AtomicBoolean;

/**
 * galileo robot SDK Demo（同时是 Java API 的使用示例）。
 *
 * 功能：连接/断开机器人、抢占/归还控制权、站立/趴下、急停（RPC Passive，
 * 机器人立即断力矩瘫软）、实时控制、四向按住移动（10Hz 速度指令）、
 * 空闲零速心跳（100ms，防机器人侧 watchdog 掉线）、1Hz 状态刷新
 * （电量/模式/运动状态/GPS/关节温度/服务端版本/控制权归属）、
 * 多客户端仲裁接口（v1.4.0：强制接管 ForceSetControlMode / 控制权查询 IsControlMine）。
 */
public class MainActivity extends Activity {

    private static final float MOVE_VELOCITY = 1.0f;   // m/s
    private static final float MOVE_YAW = 0.8f;        // rad/s
    private static final long MOVE_PERIOD_MS = 100;    // 10Hz

    private final Handler mMain = new Handler(Looper.getMainLooper());
    private final ExecutorService mRobotExecutor = Executors.newSingleThreadExecutor();

    private EditText mIpEdit;
    private Button mConnectButton;
    private TextView mStatusText;
    private LinearLayout mControlPanel;

    private volatile GalileoRobot mRobot;
    private volatile String mServerVersion = "";
    private volatile Thread mMoveThread;
    private final AtomicBoolean mMoving = new AtomicBoolean(false);
    private final Runnable mStatusRefresher = new Runnable() {
        @Override
        public void run() {
            if (mRobot == null) return;
            final GalileoRobot robot = mRobot;
            mRobotExecutor.execute(() -> {
                String snapshot = snapshotStatus(robot);
                mMain.post(() -> {
                    if (mRobot == robot) mStatusText.setText(snapshot);
                });
            });
            mMain.postDelayed(this, 1000);
        }
    };

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(buildUi());
    }

    @Override
    protected void onDestroy() {
        mMain.removeCallbacksAndMessages(null);
        disconnect();
        mRobotExecutor.shutdown();
        super.onDestroy();
    }

    // ------------------------------------------------------------------
    // UI（代码构建，避免额外依赖）
    // ------------------------------------------------------------------

    @SuppressLint("ClickableViewAccessibility")
    private View buildUi() {
        ScrollView scroll = new ScrollView(this);
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        int pad = dp(12);
        root.setPadding(pad, pad, pad, dp(24));
        scroll.setFillViewport(true);
        scroll.addView(root);

        TextView title = new TextView(this);
        title.setText("Galileo Robot SDK Demo");
        title.setTextSize(20);
        title.setPadding(0, 0, 0, dp(8));
        root.addView(title);

        // 连接区
        LinearLayout connectRow = new LinearLayout(this);
        connectRow.setOrientation(LinearLayout.HORIZONTAL);
        mIpEdit = new EditText(this);
        mIpEdit.setHint("机器人 IP");
        mIpEdit.setText("192.168.144.130");
        mIpEdit.setLayoutParams(new LinearLayout.LayoutParams(0,
                LinearLayout.LayoutParams.WRAP_CONTENT, 1f));
        mConnectButton = new Button(this);
        mConnectButton.setText("连接");
        mConnectButton.setOnClickListener(v -> onConnectClicked());
        connectRow.addView(mIpEdit);
        connectRow.addView(mConnectButton);
        root.addView(connectRow);

        // 状态区
        mStatusText = new TextView(this);
        mStatusText.setText("未连接");
        mStatusText.setTypeface(android.graphics.Typeface.MONOSPACE);
        mStatusText.setTextSize(13);
        mStatusText.setPadding(0, dp(8), 0, dp(8));
        root.addView(mStatusText);

        // 控制区（连接后启用）
        mControlPanel = new LinearLayout(this);
        mControlPanel.setOrientation(LinearLayout.VERTICAL);
        mControlPanel.setEnabled(false);
        root.addView(mControlPanel);

        LinearLayout actions = new LinearLayout(this);
        actions.setOrientation(LinearLayout.HORIZONTAL);
        actions.addView(makeActionButton("SDK控制", () -> {
            // SDK 已内置 3s 自动心跳（静止期保活 + 服务端重启自愈），无需再发 100ms 零速指令
            boolean ok = mRobot.getStateClient().enterSdkControl();
            return modeResult("SDK控制", ok);
        }));
        actions.addView(makeActionButton("摇杆控制", () -> {
            boolean ok = mRobot.getStateClient().restoreJoystickControl();
            return modeResult("摇杆控制", ok);
        }));
        actions.addView(makeActionButton("站立", () ->
                codeResult("站立", mRobot.getSportClient().standUp())));
        actions.addView(makeActionButton("趴下", () ->
                codeResult("趴下", mRobot.getSportClient().standDown())));
        mControlPanel.addView(actions);

        LinearLayout actions2 = new LinearLayout(this);
        actions2.setOrientation(LinearLayout.HORIZONTAL);
        // 急停：打断移动发送循环 + RPC Passive（机器人立即断力矩瘫软）
        actions2.addView(makeActionButton("急停", () -> {
            stopMoveLoop();
            int code = mRobot.getSportClient().passive();
            return code == 0 ? "急停成功（已切被动模式，关节松弛）"
                    : "急停失败, 错误码 " + code;
        }));
        actions2.addView(makeActionButton("实时控制", () ->
                codeResult("实时控制", mRobot.getSportClient().realtimeMotionControl())));
        mControlPanel.addView(actions2);

        // 多客户端仲裁（v1.4.0, 需服务端 >= 1.1.0）:
        // 强制接管 = 越过占用检查直接夺取 SDK 控制权; 控制权查询 = 当前控制权是否在本机
        LinearLayout actions3 = new LinearLayout(this);
        actions3.setOrientation(LinearLayout.HORIZONTAL);
        actions3.addView(makeActionButton("强制接管", () -> {
            int code = mRobot.getSportClient().forceSetControlMode();
            return codeResult("强制接管", code);
        }));
        actions3.addView(makeActionButton("控制权查询", () -> {
            boolean mine = mRobot.getStateClient().isControlMine();
            return mine ? "控制权在本机" : "控制权不在本机";
        }));
        mControlPanel.addView(actions3);

        // 四向移动（按住持续发送，松开停止）
        // 坐标约定与 C++ 示例 run_motion_sequence 一致：x=前进/后退，y=横移（左/右），yaw=旋转
        LinearLayout movePad = new LinearLayout(this);
        movePad.setOrientation(LinearLayout.VERTICAL);
        movePad.setGravity(Gravity.CENTER_HORIZONTAL);
        LinearLayout row1 = new LinearLayout(this);
        row1.setGravity(Gravity.CENTER_HORIZONTAL);
        row1.addView(makeMoveButton("↑ 前进", MOVE_VELOCITY, 0, 0));
        LinearLayout row2 = new LinearLayout(this);
        row2.setOrientation(LinearLayout.HORIZONTAL);
        row2.addView(makeMoveButton("← 左移", 0, MOVE_VELOCITY, 0));
        row2.addView(makeMoveButton("→ 右移", 0, -MOVE_VELOCITY, 0));
        LinearLayout row3 = new LinearLayout(this);
        row3.setGravity(Gravity.CENTER_HORIZONTAL);
        row3.addView(makeMoveButton("↓ 后退", -MOVE_VELOCITY, 0, 0));
        LinearLayout row4 = new LinearLayout(this);
        row4.setOrientation(LinearLayout.HORIZONTAL);
        row4.addView(makeMoveButton("↺ 左转", 0, 0, MOVE_YAW));
        row4.addView(makeMoveButton("↻ 右转", 0, 0, -MOVE_YAW));
        movePad.addView(row1);
        movePad.addView(row2);
        movePad.addView(row3);
        movePad.addView(row4);
        mControlPanel.addView(movePad);

        setControlEnabled(false);
        return scroll;
    }

    private Button makeActionButton(String text, RobotAction action) {
        Button b = new Button(this);
        b.setLayoutParams(new LinearLayout.LayoutParams(0,
                LinearLayout.LayoutParams.WRAP_CONTENT, 1f));
        b.setText(text);
        b.setOnClickListener(v -> runOnRobotThread(() -> {
            try {
                String feedback = action.run();
                if (feedback != null) toast(feedback);
            } catch (Exception e) {
                toast("失败: " + e.getMessage());
            }
        }));
        return b;
    }

    /** 返回反馈文案（null 则不提示） */
    private interface RobotAction {
        String run();
    }

    private static String modeResult(String name, boolean ok) {
        return name + (ok ? ": 成功" : ": 失败（机器人拒绝或 RPC 超时）");
    }

    private static String codeResult(String name, int code) {
        return name + (code == 0 ? ": 成功" : ": 失败, 错误码 " + code);
    }

    @SuppressLint("ClickableViewAccessibility")
    private Button makeMoveButton(String text, float vx, float vy, float vyaw) {
        Button b = new Button(this);
        b.setText(text);
        b.setTextColor(Color.WHITE);
        b.setBackgroundColor(Color.parseColor("#37474F"));
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(
                dp(150), dp(80));
        lp.setMargins(dp(6), dp(6), dp(6), dp(6));
        b.setLayoutParams(lp);
        b.setOnTouchListener((v, event) -> {
            switch (event.getAction()) {
                case MotionEvent.ACTION_DOWN:
                    startMove(vx, vy, vyaw);
                    return true;
                case MotionEvent.ACTION_UP:
                case MotionEvent.ACTION_CANCEL:
                    stopMove();
                    return true;
                default:
                    return false;
            }
        });
        return b;
    }

    // ------------------------------------------------------------------
    // 连接管理
    // ------------------------------------------------------------------

    private void onConnectClicked() {
        if (mRobot != null) {
            disconnect();
            return;
        }
        final String ip = mIpEdit.getText().toString().trim();
        if (ip.isEmpty()) {
            toast("请输入机器人 IP");
            return;
        }
        mConnectButton.setEnabled(false);
        mConnectButton.setText("连接中…");
        final Context appContext = getApplicationContext();
        mRobotExecutor.execute(() -> {
            try {
                GalileoRobot robot = GalileoRobot.create(appContext,
                        GalileoRobotConfig.builder()
                                .robotIp(ip)
                                // Demo 作为 Galileo 官方 APP 示例使用保留角色 ROLE_APP (手柄 UP+Y 定向交权);
                                // 【重要提示】第三方 APP 接入严禁使用 ROLE_APP / ROLE_SLAM，请改为自定义角色名！
                                .clientRole(RobotStateClient.ROLE_APP)
                                .build());
                String version = robot.getStateClient().getSdkVersion();
                mServerVersion = robot.getStateClient().getServerVersion();
                mRobot = robot;
                mMain.post(() -> {
                    mConnectButton.setText("断开");
                    mConnectButton.setEnabled(true);
                    setControlEnabled(true);
                    toast("已连接, SDK " + version + ", 服务端 "
                            + (mServerVersion.isEmpty() ? "版本未知(旧版?)" : mServerVersion));
                    mMain.postDelayed(mStatusRefresher, 1000);
                });
            } catch (GalileoSdkException e) {
                mMain.post(() -> {
                    mConnectButton.setText("连接");
                    mConnectButton.setEnabled(true);
                    toast("连接失败: " + e.getMessage());
                });
            }
        });
    }

    private void disconnect() {
        stopMoveLoop();
        final GalileoRobot robot = mRobot;
        mRobot = null;
        mServerVersion = "";
        if (robot == null) return;
        // 后台线程执行：close 会停止事件泵并析构 native 对象
        new Thread(robot::close).start();
        mMain.removeCallbacks(mStatusRefresher);
        mConnectButton.setText("连接");
        mConnectButton.setEnabled(true);
        setControlEnabled(false);
        mStatusText.setText("未连接");
    }

    private void setControlEnabled(boolean enabled) {
        for (int i = 0; i < mControlPanel.getChildCount(); i++) {
            enableRecursive(mControlPanel.getChildAt(i), enabled);
        }
    }

    private void enableRecursive(View view, boolean enabled) {
        view.setEnabled(enabled);
        if (view instanceof LinearLayout) {
            LinearLayout layout = (LinearLayout) view;
            for (int i = 0; i < layout.getChildCount(); i++) {
                enableRecursive(layout.getChildAt(i), enabled);
            }
        }
    }

    // ------------------------------------------------------------------
    // 运动控制
    // ------------------------------------------------------------------

    // ------------------------------------------------------------------
    // 运动控制
    //
    // 注意：移动循环使用独立线程而非共享 executor——若在单线程 executor 里
    // 跑 while 循环，会阻塞急停等其它指令的排队执行（按住移动键时急停失灵）。
    // ------------------------------------------------------------------

    private void startMove(float vx, float vy, float vyaw) {
        stopMoveLoop();
        final GalileoRobot robot = mRobot;
        if (robot == null) return;
        mMoving.set(true);
        Thread t = new Thread(() -> {
            while (mMoving.get() && mRobot == robot) {
                try {
                    robot.getSportClient().move(vx, vy, vyaw);
                } catch (Exception ignored) {
                }
                try {
                    Thread.sleep(MOVE_PERIOD_MS);
                } catch (InterruptedException e) {
                    break;
                }
            }
        }, "galileo-move");
        t.setDaemon(true);
        mMoveThread = t;
        t.start();
    }

    /** 立即终止移动发送循环（急停/松开按键/断开时调用） */
    private void stopMoveLoop() {
        mMoving.set(false);
        Thread t = mMoveThread;
        mMoveThread = null;
        if (t != null) t.interrupt();
    }

    /** 松开移动键：停循环并补发一次零速（心跳开启时本身也会持续发零速） */
    private void stopMove() {
        stopMoveLoop();
        final GalileoRobot robot = mRobot;
        if (robot == null) return;
        new Thread(() -> {
            try {
                int code = robot.getSportClient().stopMove();
                if (code != 0) toast("急停失败, 错误码 " + code);
            } catch (Exception e) {
                toast("急停失败: " + e.getMessage());
            }
        }, "galileo-stop").start();
    }

    // ------------------------------------------------------------------
    // 状态刷新
    // ------------------------------------------------------------------

    private String snapshotStatus(GalileoRobot robot) {
        try {
            StringBuilder sb = new StringBuilder();
            sb.append("SDK 版本 : ").append(robot.getStateClient().getSdkVersion()).append('\n');
            sb.append("服务端版本: ")
              .append(mServerVersion.isEmpty() ? "未知(旧版?)" : mServerVersion).append('\n');
            sb.append("控制权   : ").append(robot.getStateClient().isControlMine() ? "本机" : "他机/无")
              .append('\n');
            com.galileo.robot.sdk.model.JoystickValue joy = robot.getStateClient().getJoystickValue();
            sb.append("摇杆     : ").append(String.format("x=%.2f y=%.2f yaw=%.2f",
                            joy.velocityX, joy.velocityY, joy.velocityYaw)).append('\n');
            long token = robot.getSportClient().getClientToken();
            sb.append("本机令牌 : ").append(token == 0 ? "未注册(legacy 降级)" : String.valueOf(token))
              .append('\n');
            sb.append("控制模式 : ").append(robot.getStateClient().getRobotControlMode()).append('\n');
            sb.append("运动状态 : ").append(robot.getStateClient().getRobotMotionStatus()).append('\n');
            // getChargePercentage() 已做 /10 换算（话题原始值为×10 整数）
            sb.append("电量     : ").append(
                            String.format("%.1f%%", robot.getStateClient().getChargePercentage()))
                    .append('\n');
            sb.append("充电状态 : ").append(robot.getStateClient().getChargeState()).append('\n');
            sb.append("整机错误 : ").append(robot.getStateClient().getRobotSystemErrorCode()).append('\n');
            RobotGnssData gnss = robot.getStateClient().getRobotGnssData();
            sb.append("GNSS     : present=").append(gnss.devicePresent)
                    .append(" fix=").append(gnss.fixValid)
                    .append(" lat=").append(gnss.latitude).append(" lon=").append(gnss.longitude)
                    .append(" 卫星=").append(gnss.numSatellites).append('\n');
            JointTemperature jt = robot.getStateClient().getJointTemperature();
            sb.append("关节温度 : ");
            for (float t : jt.jointDriverTemp) sb.append(String.format("%.0f ", t));
            sb.append('\n');
            return sb.toString();
        } catch (Exception e) {
            return "状态读取失败: " + e.getMessage();
        }
    }

    // ------------------------------------------------------------------
    // 工具
    // ------------------------------------------------------------------

    private void runOnRobotThread(Runnable r) {
        mRobotExecutor.execute(() -> {
            if (mRobot == null) {
                toast("未连接");
                return;
            }
            r.run();
        });
    }

    private void toast(String msg) {
        mMain.post(() -> Toast.makeText(this, msg, Toast.LENGTH_SHORT).show());
    }

    private int dp(int value) {
        return (int) (value * getResources().getDisplayMetrics().density + 0.5f);
    }
}

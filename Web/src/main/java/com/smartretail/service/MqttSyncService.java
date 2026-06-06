package com.smartretail.service;

import com.smartretail.dao.DBUtil;
import com.google.gson.Gson;
import com.google.gson.JsonObject;
import com.google.gson.JsonParser;
import org.eclipse.paho.client.mqttv3.*;
import org.eclipse.paho.client.mqttv3.persist.MemoryPersistence;

import java.sql.Connection;
import java.sql.PreparedStatement;
import java.sql.Timestamp;
import java.time.LocalDateTime;
import java.time.format.DateTimeFormatter;

/**
 * MQTT 数据同步服务
 * 订阅 Qt 终端上报的数据主题，写入 MySQL 数据库
 *
 * 主题:
 *   /store/data       → orders 表
 *   /store/alarm      → alarms 表
 *   /store/environment → environment 表
 *   /store/heartbeat  → 设备状态（可选持久化）
 */
public class MqttSyncService {

    private static MqttSyncService instance;
    private MqttClient client;
    private final Gson gson = new Gson();
    private boolean running = false;

    // MQTT 配置
    private String broker = "tcp://127.0.0.1:1883";
    private String clientId = "SmartRetail-Web-" + System.currentTimeMillis();
    private String[] topics = {"/store/data", "/store/alarm", "/store/environment"};

    private MqttSyncService() {}

    public static synchronized MqttSyncService getInstance() {
        if (instance == null) {
            instance = new MqttSyncService();
        }
        return instance;
    }

    /**
     * 启动 MQTT 订阅
     */
    public void start() {
        if (running) return;

        new Thread(() -> {
            try {
                System.out.println("[MqttSync] 正在连接 MQTT Broker: " + broker);
                client = new MqttClient(broker, clientId, new MemoryPersistence());

                MqttConnectOptions options = new MqttConnectOptions();
                options.setCleanSession(true);
                options.setAutomaticReconnect(true);
                options.setConnectionTimeout(10);
                options.setKeepAliveInterval(30);

                client.setCallback(new MqttCallbackExtended() {
                    @Override
                    public void connectComplete(boolean reconnect, String serverURI) {
                        System.out.println("[MqttSync] MQTT连接成功: " + serverURI);
                        subscribeTopics();
                    }

                    @Override
                    public void connectionLost(Throwable cause) {
                        System.out.println("[MqttSync] MQTT连接断开: " + cause.getMessage());
                    }

                    @Override
                    public void messageArrived(String topic, MqttMessage message) {
                        handleMessage(topic, new String(message.getPayload()));
                    }

                    @Override
                    public void deliveryComplete(IMqttDeliveryToken token) {}
                });

                client.connect(options);
                running = true;
                System.out.println("[MqttSync] MQTT同步服务已启动");
            } catch (Exception e) {
                System.out.println("[MqttSync] MQTT连接失败，将在30秒后重试: " + e.getMessage());
                // 延迟重试
                try { Thread.sleep(30000); } catch (InterruptedException ignored) {}
                if (!running) start();
            }
        }, "mqtt-sync-thread").start();
    }

    /**
     * 停止服务
     */
    public void stop() {
        running = false;
        try {
            if (client != null && client.isConnected()) {
                client.disconnect();
            }
        } catch (Exception e) {
            System.out.println("[MqttSync] 断开连接异常: " + e.getMessage());
        }
    }

    /**
     * 订阅所有数据主题
     */
    private void subscribeTopics() {
        try {
            int[] qos = {1, 1, 1};
            client.subscribe(topics, qos);
            for (String topic : topics) {
                System.out.println("[MqttSync] 已订阅: " + topic);
            }
        } catch (Exception e) {
            System.out.println("[MqttSync] 订阅失败: " + e.getMessage());
        }
    }

    /**
     * 处理收到的 MQTT 消息
     */
    private void handleMessage(String topic, String payload) {
        try {
            JsonObject root = JsonParser.parseString(payload).getAsJsonObject();
            String dataType = root.has("data_type") ? root.get("data_type").getAsString() : "";
            String deviceId = root.has("device_id") ? root.get("device_id").getAsString() : "";
            JsonObject payloadObj = root.has("payload") ? root.getAsJsonObject("payload") : root;

            System.out.println("[MqttSync] 收到消息: topic=" + topic + ", type=" + dataType + ", device=" + deviceId);

            switch (topic) {
                case "/store/data":
                    syncOrder(payloadObj, deviceId);
                    break;
                case "/store/alarm":
                    syncAlarm(payloadObj, deviceId);
                    break;
                case "/store/environment":
                    syncEnvironment(payloadObj, deviceId);
                    break;
                default:
                    System.out.println("[MqttSync] 未知主题: " + topic);
            }
        } catch (Exception e) {
            System.out.println("[MqttSync] 消息处理异常: " + e.getMessage());
        }
    }

    /**
     * 同步订单数据 → orders 表
     */
    private void syncOrder(JsonObject p, String deviceId) {
        String sql = "INSERT INTO orders (order_no, goods_id, goods_name, weight, unit_price, "
                   + "total_amount, checkout_status, payment_method, operator_id, remark, created_at) "
                   + "VALUES (?, ?, ?, ?, ?, ?, 1, ?, ?, ?, NOW()) "
                   + "ON DUPLICATE KEY UPDATE total_amount = VALUES(total_amount)";

        try (Connection conn = DBUtil.getConnection();
             PreparedStatement ps = conn.prepareStatement(sql)) {
            ps.setString(1, p.get("order_no").getAsString());
            ps.setInt(2, p.get("goods_id").getAsInt());
            ps.setString(3, p.get("goods_name").getAsString());
            ps.setDouble(4, p.get("weight").getAsDouble());
            ps.setDouble(5, p.has("unit_price") ? p.get("unit_price").getAsDouble() : 0);
            ps.setDouble(6, p.get("total_amount").getAsDouble());
            ps.setString(7, p.has("payment_method") ? p.get("payment_method").getAsString() : "cash");
            ps.setInt(8, p.has("operator_id") ? p.get("operator_id").getAsInt() : 0);
            ps.setString(9, "sync:" + deviceId);

            int rows = ps.executeUpdate();
            System.out.println("[MqttSync] 订单同步成功: " + p.get("order_no").getAsString() + " (" + rows + "行)");
        } catch (Exception e) {
            System.out.println("[MqttSync] 订单同步失败: " + e.getMessage());
        }
    }

    /**
     * 同步告警数据 → alarms 表
     */
    private void syncAlarm(JsonObject p, String deviceId) {
        String sql = "INSERT INTO alarms (alarm_type, risk_score, weight_data, capture_img, "
                   + "sensor_data, description, status, created_at) "
                   + "VALUES (?, ?, ?, ?, ?, ?, ?, NOW())";

        try (Connection conn = DBUtil.getConnection();
             PreparedStatement ps = conn.prepareStatement(sql)) {
            ps.setString(1, p.get("alarm_type").getAsString());
            ps.setDouble(2, p.get("risk_score").getAsDouble());
            ps.setDouble(3, p.has("weight_data") ? p.get("weight_data").getAsDouble() : 0);
            ps.setString(4, p.has("capture_img") ? p.get("capture_img").getAsString() : "");
            ps.setString(5, p.has("wvdmr_scores") ? p.get("wvdmr_scores").toString() : "{}");
            ps.setString(6, p.has("description") ? p.get("description").getAsString() : "");
            ps.setInt(7, p.has("status") ? p.get("status").getAsInt() : 0);

            int rows = ps.executeUpdate();
            System.out.println("[MqttSync] 告警同步成功: " + p.get("alarm_type").getAsString() + " (" + rows + "行)");
        } catch (Exception e) {
            System.out.println("[MqttSync] 告警同步失败: " + e.getMessage());
        }
    }

    /**
     * 同步环境数据 → environment 表
     */
    private void syncEnvironment(JsonObject p, String deviceId) {
        String sql = "INSERT INTO environment (temperature, humidity, device_id, created_at) "
                   + "VALUES (?, ?, ?, NOW())";

        try (Connection conn = DBUtil.getConnection();
             PreparedStatement ps = conn.prepareStatement(sql)) {
            ps.setDouble(1, p.get("temperature").getAsDouble());
            ps.setDouble(2, p.get("humidity").getAsDouble());
            ps.setString(3, deviceId.isEmpty() ? "K1_MAIN" : deviceId);

            int rows = ps.executeUpdate();
            System.out.println("[MqttSync] 环境数据同步成功: 温度" + p.get("temperature").getAsDouble()
                    + "℃ 湿度" + p.get("humidity").getAsDouble() + "% (" + rows + "行)");
        } catch (Exception e) {
            System.out.println("[MqttSync] 环境数据同步失败: " + e.getMessage());
        }
    }

    public boolean isRunning() { return running; }
}

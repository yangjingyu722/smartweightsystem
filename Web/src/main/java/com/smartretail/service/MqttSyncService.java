package com.smartretail.service;

import com.smartretail.dao.DBUtil;
import com.google.gson.Gson;
import com.google.gson.JsonObject;
import com.google.gson.JsonParser;
import org.eclipse.paho.client.mqttv3.*;
import org.eclipse.paho.client.mqttv3.persist.MemoryPersistence;
import org.eclipse.paho.client.mqttv3.IMqttDeliveryToken;

import com.smartretail.util.ConfigUtil;
import java.nio.charset.StandardCharsets;
import java.sql.Connection;
import java.sql.PreparedStatement;
import java.sql.ResultSet;
import java.util.Map;
import java.util.UUID;
import java.util.concurrent.ConcurrentHashMap;

/**
 * MQTT v3.1.1 数据同步服务
 * - 订阅 Qt 终端上报的数据主题，写入 MySQL 数据库
 * - 发布指令到 Qt 终端（商品查询/远程结算/配置/系统控制）
 * - 管理设备在线状态
 */
public class MqttSyncService {

    private static MqttSyncService instance;
    private MqttClient client;
    private final Gson gson = new Gson();
    private volatile boolean running = false;

    private String broker = ConfigUtil.getMqttBrokerUrl();
    private String clientId = "SmartRetail-Web-" + System.currentTimeMillis();

    // 订阅主题（终端 → 云端）
    private String[] subscribeTopics = {
        "/store/data",
        "/store/alarm",
        "/store/environment",
        "/store/heartbeat",
        "/store/response"
    };

    // 发布主题（云端 → 终端）
    public static final String TOPIC_CMD = "/store/cmd";
    public static final String TOPIC_CMD_GOODS = "/store/cmd/goods";
    public static final String TOPIC_CMD_CHECKOUT = "/store/cmd/checkout";
    public static final String TOPIC_CMD_CONFIG = "/store/cmd/config";
    public static final String TOPIC_CMD_SYSTEM = "/store/cmd/system";

    // 设备状态缓存
    private final Map<String, DeviceStatus> deviceStatusMap = new ConcurrentHashMap<>();

    public static class DeviceStatus {
        public String deviceId;
        public boolean online;
        public long lastHeartbeat;
        public int todayOrders;
        public double todaySales;
        public int todayAlarms;
        public String firmwareVersion;
        public String ipAddress;

        @Override
        public String toString() {
            return deviceId + (online ? "[在线]" : "[离线]") + " 订单:" + todayOrders + " 营业额:" + todaySales;
        }
    }

    private MqttSyncService() {}

    public static synchronized MqttSyncService getInstance() {
        if (instance == null) {
            instance = new MqttSyncService();
        }
        return instance;
    }

    public void start() {
        if (running) return;
        running = true;
        startWithRetry();
    }

    private void startWithRetry() {
        new Thread(() -> {
            final int[] retryCount = {0};
            while (running) {
                try {
                    System.out.println("[MqttSync] 连接到 MQTT Broker: " + broker);
                    client = new MqttClient(broker, clientId, new MemoryPersistence());

                    MqttConnectOptions options = new MqttConnectOptions();
                    options.setCleanSession(true);
                    options.setConnectionTimeout(10);
                    options.setKeepAliveInterval(30);
                    options.setAutomaticReconnect(true);

                    client.setCallback(new MqttCallback() {
                        @Override
                        public void connectionLost(Throwable cause) {
                            System.out.println("[MqttSync] 断开: " + (cause != null ? cause.getMessage() : "unknown"));
                        }

                        @Override
                        public void messageArrived(String topic, MqttMessage message) {
                            handleMessage(topic, new String(message.getPayload(), StandardCharsets.UTF_8));
                        }

                        @Override
                        public void deliveryComplete(IMqttDeliveryToken token) {}
                    });

                    client.connect(options);
                    System.out.println("[MqttSync] MQTT v3.1.1 已连接: " + broker);
                    retryCount[0] = 0;
                    subscribeTopics();
                    return;
                } catch (Exception e) {
                    retryCount[0]++;
                    long delay = Math.min(retryCount[0] * 5000L, 60000L);
                    System.out.println("[MqttSync] 连接失败: " + e.getMessage()
                            + "，" + (delay / 1000) + "秒后重试(第" + retryCount[0] + "次)");
                    try { Thread.sleep(delay); } catch (InterruptedException ignored) {}
                }
            }
        }, "mqtt-sync-thread").start();
    }

    public void stop() {
        running = false;
        try {
            if (client != null && client.isConnected()) {
                client.disconnect();
            }
        } catch (Exception e) {
            System.out.println("[MqttSync] 断开错误: " + e.getMessage());
        }
    }

    private void subscribeTopics() {
        try {
            int[] qos = {1, 1, 0, 0, 1};
            client.subscribe(subscribeTopics, qos);
            for (int i = 0; i < subscribeTopics.length; i++) {
                System.out.println("[MqttSync] 已订阅: " + subscribeTopics[i] + " QoS=" + qos[i]);
            }
        } catch (Exception e) {
            System.out.println("[MqttSync] 订阅失败: " + e.getMessage());
        }
    }

    private void handleMessage(String topic, String payload) {
        try {
            JsonObject root = JsonParser.parseString(payload).getAsJsonObject();
            String dataType = root.has("data_type") ? root.get("data_type").getAsString() : "";
            String deviceId = root.has("device_id") ? root.get("device_id").getAsString() : "";
            JsonObject payloadObj = root.has("payload") ? root.getAsJsonObject("payload") : root;

            System.out.println("[MqttSync] 收到: topic=" + topic + " type=" + dataType + " device=" + deviceId);

            if ("/store/data".equals(topic)) {
                syncOrder(payloadObj, deviceId);
            } else if ("/store/alarm".equals(topic)) {
                syncAlarm(payloadObj, deviceId);
            } else if ("/store/environment".equals(topic)) {
                syncEnvironment(payloadObj, deviceId);
            } else if ("/store/heartbeat".equals(topic)) {
                updateDeviceStatus(payloadObj, deviceId);
            } else if ("/store/response".equals(topic)) {
                handleCommandResponse(payloadObj, deviceId);
            } else {
                System.out.println("[MqttSync] 未知主题: " + topic);
            }
        } catch (Exception e) {
            System.out.println("[MqttSync] 消息处理错误: " + e.getMessage());
            e.printStackTrace();
        }
    }

    private void syncOrder(JsonObject p, String deviceId) {
        String orderNo = p.get("order_no").getAsString();

        if (isOrderExists(orderNo)) {
            System.out.println("[MqttSync] 订单已存在，跳过: " + orderNo);
            return;
        }

        int goodsId = p.get("goods_id").isJsonPrimitive() && p.get("goods_id").getAsJsonPrimitive().isNumber()
            ? p.get("goods_id").getAsInt() : Integer.parseInt(p.get("goods_id").getAsString());
        String goodsName = p.get("goods_name").getAsString();

        if (goodsId > 0 && !isGoodsExists(goodsId)) {
            System.out.println("[MqttSync] 商品不存在，自动创建: id=" + goodsId + " name=" + goodsName);
            insertGoodsIfNotExists(goodsId, goodsName, p.has("unit_price") ? p.get("unit_price").getAsDouble() : 0);
        }

        String sql = "INSERT INTO orders (order_no, goods_id, goods_name, weight, unit_price, "
                   + "total_amount, checkout_status, payment_method, operator_id, remark, created_at) "
                   + "VALUES (?, ?, ?, ?, ?, ?, 1, ?, ?, ?, NOW())";

        try (Connection conn = DBUtil.getConnection();
             PreparedStatement ps = conn.prepareStatement(sql)) {
            ps.setString(1, orderNo);
            ps.setInt(2, goodsId);
            ps.setString(3, goodsName);
            ps.setDouble(4, p.get("weight").getAsDouble());
            ps.setDouble(5, p.has("unit_price") ? p.get("unit_price").getAsDouble() : 0);
            ps.setDouble(6, p.get("total_amount").getAsDouble());
            ps.setString(7, p.has("payment_method") ? p.get("payment_method").getAsString() : "cash");
            ps.setInt(8, p.has("operator_id") ? p.get("operator_id").getAsInt() : 0);
            ps.setString(9, "sync:" + deviceId);

            int rows = ps.executeUpdate();
            System.out.println("[MqttSync] 订单同步成功: " + orderNo + " (" + rows + " 行)");
        } catch (Exception e) {
            System.out.println("[MqttSync] 订单同步失败: " + e.getMessage());
        }
    }

    private boolean isGoodsExists(int goodsId) {
        String sql = "SELECT COUNT(*) FROM goods WHERE id = ?";
        try (Connection conn = DBUtil.getConnection();
             PreparedStatement ps = conn.prepareStatement(sql)) {
            ps.setInt(1, goodsId);
            ResultSet rs = ps.executeQuery();
            if (rs.next()) {
                return rs.getInt(1) > 0;
            }
        } catch (Exception e) {
            System.out.println("[MqttSync] 商品查询失败: " + e.getMessage());
        }
        return false;
    }

    private void insertGoodsIfNotExists(int goodsId, String goodsName, double price) {
        String sql = "INSERT IGNORE INTO goods (id, name, price, category, unit, image_path, barcode) "
                   + "VALUES (?, ?, ?, '水果', 'kg', '', '')";
        try (Connection conn = DBUtil.getConnection();
             PreparedStatement ps = conn.prepareStatement(sql)) {
            ps.setInt(1, goodsId);
            ps.setString(2, goodsName);
            ps.setDouble(3, price);
            ps.executeUpdate();
            System.out.println("[MqttSync] 商品自动创建成功: id=" + goodsId + " name=" + goodsName);
        } catch (Exception e) {
            System.out.println("[MqttSync] 商品自动创建失败: " + e.getMessage());
        }
    }

    private boolean isOrderExists(String orderNo) {
        String sql = "SELECT COUNT(*) FROM orders WHERE order_no = ?";
        try (Connection conn = DBUtil.getConnection();
             PreparedStatement ps = conn.prepareStatement(sql)) {
            ps.setString(1, orderNo);
            ResultSet rs = ps.executeQuery();
            if (rs.next()) {
                return rs.getInt(1) > 0;
            }
        } catch (Exception e) {
            System.out.println("[MqttSync] 去重查询失败: " + e.getMessage());
        }
        return false;
    }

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

            String wvdmrStr = "";
            if (p.has("wvdmr_scores")) {
                com.google.gson.JsonElement wvdmr = p.get("wvdmr_scores");
                if (wvdmr.isJsonObject()) {
                    wvdmrStr = wvdmr.getAsJsonObject().toString();
                } else {
                    wvdmrStr = wvdmr.getAsString();
                }
            }
            ps.setString(5, wvdmrStr);

            ps.setString(6, p.has("description") ? p.get("description").getAsString() : "");
            ps.setInt(7, p.has("status") ? p.get("status").getAsInt() : 0);

            int rows = ps.executeUpdate();
            System.out.println("[MqttSync] 告警同步成功: " + p.get("alarm_type").getAsString() + " (" + rows + " 行)");
        } catch (Exception e) {
            System.out.println("[MqttSync] 告警同步失败: " + e.getMessage());
        }
    }

    private void syncEnvironment(JsonObject p, String deviceId) {
        String sql = "INSERT INTO environment (temperature, humidity, device_id, created_at) "
                   + "VALUES (?, ?, ?, NOW())";

        try (Connection conn = DBUtil.getConnection();
             PreparedStatement ps = conn.prepareStatement(sql)) {
            ps.setDouble(1, p.get("temperature").getAsDouble());
            ps.setDouble(2, p.get("humidity").getAsDouble());
            ps.setString(3, deviceId.isEmpty() ? "K1_MAIN" : deviceId);

            int rows = ps.executeUpdate();
            System.out.println("[MqttSync] 环境数据同步成功: temp=" + p.get("temperature").getAsDouble()
                    + " humidity=" + p.get("humidity").getAsDouble() + "% (" + rows + " 行)");
        } catch (Exception e) {
            System.out.println("[MqttSync] 环境数据同步失败: " + e.getMessage());
        }
    }

    private void updateDeviceStatus(JsonObject p, String deviceId) {
        DeviceStatus status = deviceStatusMap.computeIfAbsent(deviceId, id -> new DeviceStatus());
        status.deviceId = deviceId;
        status.online = true;
        status.lastHeartbeat = System.currentTimeMillis();
        status.todayOrders = p.has("today_orders") ? p.get("today_orders").getAsInt() : 0;
        status.todaySales = p.has("today_sales") ? p.get("today_sales").getAsDouble() : 0;
        status.todayAlarms = p.has("today_alarms") ? p.get("today_alarms").getAsInt() : 0;
        status.firmwareVersion = p.has("firmware_version") ? p.get("firmware_version").getAsString() : "";
        status.ipAddress = p.has("ip_address") ? p.get("ip_address").getAsString() : "";

        System.out.println("[MqttSync] 设备心跳: " + status);
    }

    public Map<String, DeviceStatus> getDeviceStatusMap() {
        long now = System.currentTimeMillis();
        for (DeviceStatus status : deviceStatusMap.values()) {
            if (status.online && (now - status.lastHeartbeat > 90000)) {
                status.online = false;
                System.out.println("[MqttSync] 设备离线: " + status.deviceId);
            }
        }
        return deviceStatusMap;
    }

    public int getOnlineDeviceCount() {
        getDeviceStatusMap();
        int count = 0;
        for (DeviceStatus status : deviceStatusMap.values()) {
            if (status.online) count++;
        }
        return count;
    }

    private void handleCommandResponse(JsonObject p, String deviceId) {
        String cmdId = p.has("cmd_id") ? p.get("cmd_id").getAsString() : "";
        String cmdType = p.has("cmd_type") ? p.get("cmd_type").getAsString() : "";
        String status = p.has("status") ? p.get("status").getAsString() : "";
        int errorCode = p.has("error_code") ? p.get("error_code").getAsInt() : 0;

        System.out.println("[MqttSync] 指令响应: cmdId=" + cmdId + " type=" + cmdType
                + " status=" + status + " errorCode=" + errorCode + " device=" + deviceId);

        if (!"success".equals(status)) {
            String errorMsg = p.has("error_msg") ? p.get("error_msg").getAsString() : "";
            System.out.println("[MqttSync] 指令执行失败: " + errorMsg);
        }
    }

    public void publishCommand(String topic, JsonObject command) {
        if (client == null || !client.isConnected()) {
            System.out.println("[MqttSync] 无法发送指令: 未连接到 Broker");
            return;
        }
        try {
            MqttMessage msg = new MqttMessage(gson.toJson(command).getBytes(StandardCharsets.UTF_8));
            msg.setQos(1);
            client.publish(topic, msg);
            System.out.println("[MqttSync] 指令已发送: topic=" + topic);
        } catch (Exception e) {
            System.out.println("[MqttSync] 发送指令失败: " + e.getMessage());
        }
    }

    private JsonObject buildCommandHeader(String cmdType, String targetDevice) {
        JsonObject cmd = new JsonObject();
        cmd.addProperty("cmd_id", "CMD" + System.currentTimeMillis() + UUID.randomUUID().toString().substring(0, 4));
        cmd.addProperty("cmd_type", cmdType);
        cmd.addProperty("target_device", targetDevice);
        cmd.addProperty("timestamp", java.time.OffsetDateTime.now().toString());
        cmd.addProperty("timeout_seconds", 30);
        return cmd;
    }

    public void sendGoodsQuery(String targetDevice, String queryType, JsonObject params) {
        JsonObject cmd = buildCommandHeader("goods_query", targetDevice);
        JsonObject mergedParams = new JsonObject();
        mergedParams.addProperty("query_type", queryType);
        if (params != null) {
            for (Map.Entry<String, com.google.gson.JsonElement> entry : params.entrySet()) {
                mergedParams.add(entry.getKey(), entry.getValue());
            }
        }
        cmd.add("params", mergedParams);
        publishCommand(TOPIC_CMD_GOODS, cmd);
    }

    public void sendCheckoutCommand(String targetDevice, String action, JsonObject params) {
        JsonObject cmd = buildCommandHeader("checkout", targetDevice);
        JsonObject mergedParams = new JsonObject();
        mergedParams.addProperty("action", action);
        if (params != null) {
            for (Map.Entry<String, com.google.gson.JsonElement> entry : params.entrySet()) {
                mergedParams.add(entry.getKey(), entry.getValue());
            }
        }
        cmd.add("params", mergedParams);
        publishCommand(TOPIC_CMD_CHECKOUT, cmd);
    }

    public void sendConfigCommand(String targetDevice, String action, String configKey, Object configValue) {
        JsonObject cmd = buildCommandHeader("config", targetDevice);
        JsonObject params = new JsonObject();
        params.addProperty("action", action);
        if (configKey != null) params.addProperty("config_key", configKey);
        if (configValue != null) {
            if (configValue instanceof Number) {
                params.addProperty("config_value", (Number) configValue);
            } else if (configValue instanceof Boolean) {
                params.addProperty("config_value", (Boolean) configValue);
            } else {
                params.addProperty("config_value", configValue.toString());
            }
        }
        cmd.add("params", params);
        publishCommand(TOPIC_CMD_CONFIG, cmd);
    }

    public void sendBatchConfigCommand(String targetDevice, JsonObject configs) {
        JsonObject cmd = buildCommandHeader("config", targetDevice);
        JsonObject params = new JsonObject();
        params.addProperty("action", "set_batch");
        cmd.add("params", params);
        cmd.getAsJsonObject("params").add("configs", configs);
        publishCommand(TOPIC_CMD_CONFIG, cmd);
    }

    public void sendSystemCommand(String targetDevice, String action) {
        JsonObject cmd = buildCommandHeader("system", targetDevice);
        JsonObject params = new JsonObject();
        params.addProperty("action", action);
        cmd.add("params", params);
        publishCommand(TOPIC_CMD_SYSTEM, cmd);
    }

    public boolean isRunning() { return running; }
    public boolean isConnected() { return client != null && client.isConnected(); }
}

package com.smartretail.service;

import com.smartretail.dao.DBUtil;
import com.google.gson.Gson;
import com.google.gson.JsonObject;
import com.google.gson.JsonParser;
import org.eclipse.paho.mqttv5.client.*;
import org.eclipse.paho.mqttv5.client.persist.MemoryPersistence;
import org.eclipse.paho.mqttv5.common.MqttException;
import org.eclipse.paho.mqttv5.common.MqttMessage;

import com.smartretail.util.ConfigUtil;
import java.nio.charset.StandardCharsets;
import java.sql.Connection;
import java.sql.PreparedStatement;
import java.sql.ResultSet;
import java.util.Map;
import java.util.UUID;
import java.util.concurrent.ConcurrentHashMap;

/**
 * MQTT v5 数据同步服务
 * - 订阅 Qt 终端上报的数据主题，写入 MySQL 数据库
 * - 发布指令到 Qt 终端（商品查询/远程结算/配置/系统控制）
 * - 管理设备在线状态
 */
public class MqttSyncService {

    private static MqttSyncService instance;
    private MqttClient client;
    private final Gson gson = new Gson();
    private volatile boolean running = false;

    private String broker = ConfigUtil.getMqttBrokerUrl(); // 从配置文件读取，支持环境变量覆盖
    private String clientId = "SmartRetail-Web-" + System.currentTimeMillis();

    // 订阅主题（终端 → 云端）
    private String[] subscribeTopics = {
        "/store/data",          // 交易数据
        "/store/alarm",         // 告警数据
        "/store/environment",   // 环境数据
        "/store/heartbeat",     // 设备心跳
        "/store/response"       // 指令响应
    };

    // 发布主题（云端 → 终端）
    public static final String TOPIC_CMD = "/store/cmd";
    public static final String TOPIC_CMD_GOODS = "/store/cmd/goods";
    public static final String TOPIC_CMD_CHECKOUT = "/store/cmd/checkout";
    public static final String TOPIC_CMD_CONFIG = "/store/cmd/config";
    public static final String TOPIC_CMD_SYSTEM = "/store/cmd/system";

    // 设备状态缓存
    private final Map<String, DeviceStatus> deviceStatusMap = new ConcurrentHashMap<>();

    /**
     * 设备在线状态
     */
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

    // ======================== 启动/停止 ========================

    public void start() {
        if (running) return;
        running = true;
        startWithRetry();
    }

    /**
     * 带递增延迟的重连（避免递归调用栈溢出）
     */
    private void startWithRetry() {
        new Thread(() -> {
            final int[] retryCount = {0}; // 用数组包装，允许匿名内部类修改
            while (running) {
                try {
                    System.out.println("[MqttSync] 连接到 MQTT v5 Broker: " + broker);
                    client = new MqttClient(broker, clientId, new MemoryPersistence());

                    MqttConnectionOptions options = new MqttConnectionOptions();
                    options.setCleanStart(true);
                    options.setConnectionTimeout(10);
                    options.setKeepAliveInterval(30);
                    options.setAutomaticReconnect(true);

                    client.setCallback(new MqttCallback() {
                        @Override
                        public void disconnected(MqttDisconnectResponse response) {
                            System.out.println("[MqttSync] 断开: " + response.getReasonString());
                        }

                        @Override
                        public void mqttErrorOccurred(MqttException exception) {
                            System.out.println("[MqttSync] 错误: " + exception.getMessage());
                        }

                        @Override
                        public void messageArrived(String topic, MqttMessage message) {
                            handleMessage(topic, new String(message.getPayload(), StandardCharsets.UTF_8));
                        }

                        @Override
                        public void deliveryComplete(IMqttToken token) {}

                        @Override
                        public void authPacketArrived(int reasonCode, org.eclipse.paho.mqttv5.common.packet.MqttProperties properties) {}

                        @Override
                        public void connectComplete(boolean reconnect, String serverURI) {
                            System.out.println("[MqttSync] MQTT v5 已连接: " + serverURI + " 重连=" + reconnect);
                            retryCount[0] = 0; // 连接成功，重置计数
                            subscribeTopics();
                        }
                    });

                    client.connect(options);
                    System.out.println("[MqttSync] MQTT v5 同步服务已启动");
                    return; // 连接成功，退出重试循环
                } catch (Exception e) {
                    retryCount[0]++;
                    long delay = Math.min(retryCount[0] * 5000L, 60000L); // 递增延迟，最大60秒
                    System.out.println("[MqttSync] 连接失败: " + e.getMessage()
                            + "，" + (delay / 1000) + "秒后重试(第" + retryCount + "次)");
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

    // ======================== 订阅 ========================

    private void subscribeTopics() {
        try {
            int[] qos = {1, 1, 1, 1, 1}; // 全部 QoS 1
            client.subscribe(subscribeTopics, qos);
            for (String topic : subscribeTopics) {
                System.out.println("[MqttSync] 已订阅: " + topic);
            }
        } catch (Exception e) {
            System.out.println("[MqttSync] 订阅失败: " + e.getMessage());
        }
    }

    // ======================== 消息接收处理 ========================

    private void handleMessage(String topic, String payload) {
        try {
            JsonObject root = JsonParser.parseString(payload).getAsJsonObject();
            String dataType = root.has("data_type") ? root.get("data_type").getAsString() : "";
            String deviceId = root.has("device_id") ? root.get("device_id").getAsString() : "";
            JsonObject payloadObj = root.has("payload") ? root.getAsJsonObject("payload") : root;

            System.out.println("[MqttSync] 收到消息: topic=" + topic + " type=" + dataType + " device=" + deviceId);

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
                case "/store/heartbeat":
                    updateDeviceStatus(payloadObj, deviceId);
                    break;
                case "/store/response":
                    handleCommandResponse(payloadObj, deviceId);
                    break;
                default:
                    System.out.println("[MqttSync] 未知主题: " + topic);
            }
        } catch (Exception e) {
            System.out.println("[MqttSync] 消息处理错误: " + e.getMessage());
            e.printStackTrace();
        }
    }

    // ======================== 数据同步 ========================

    /**
     * 交易数据同步（带去重）
     */
    private void syncOrder(JsonObject p, String deviceId) {
        String orderNo = p.get("order_no").getAsString();

        // 去重检查：防止终端重连后重发缓存消息导致重复
        if (isOrderExists(orderNo)) {
            System.out.println("[MqttSync] 订单已存在，跳过: " + orderNo);
            return;
        }

        int goodsId = p.get("goods_id").getAsInt();
        String goodsName = p.get("goods_name").getAsString();

        // 检查商品是否存在，不存在则自动创建
        if (!isGoodsExists(goodsId)) {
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

    /**
     * 检查商品是否存在
     */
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

    /**
     * 商品不存在时自动创建
     */
    private void insertGoodsIfNotExists(int goodsId, String goodsName, double price) {
        String sql = "INSERT IGNORE INTO goods (id, name, price, category, unit, image_path, barcode) "
                   + "VALUES (?, ?, ?, '其他', 'kg', '', '')";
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

    /**
     * 检查订单是否已存在（去重）
     */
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

    /**
     * 告警数据同步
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
            System.out.println("[MqttSync] 告警同步成功: " + p.get("alarm_type").getAsString() + " (" + rows + " 行)");
        } catch (Exception e) {
            System.out.println("[MqttSync] 告警同步失败: " + e.getMessage());
        }
    }

    /**
     * 环境数据同步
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
            System.out.println("[MqttSync] 环境数据同步成功: temp=" + p.get("temperature").getAsDouble()
                    + " humidity=" + p.get("humidity").getAsDouble() + "% (" + rows + " 行)");
        } catch (Exception e) {
            System.out.println("[MqttSync] 环境数据同步失败: " + e.getMessage());
        }
    }

    // ======================== 设备状态管理 ========================

    /**
     * 处理设备心跳，更新在线状态
     */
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

    /**
     * 获取所有设备状态
     */
    public Map<String, DeviceStatus> getDeviceStatusMap() {
        // 检查超时（90秒无心跳标记为离线）
        long now = System.currentTimeMillis();
        for (DeviceStatus status : deviceStatusMap.values()) {
            if (status.online && (now - status.lastHeartbeat > 90000)) {
                status.online = false;
                System.out.println("[MqttSync] 设备离线: " + status.deviceId);
            }
        }
        return deviceStatusMap;
    }

    /**
     * 获取在线设备数
     */
    public int getOnlineDeviceCount() {
        getDeviceStatusMap(); // 触发超时检查
        int count = 0;
        for (DeviceStatus status : deviceStatusMap.values()) {
            if (status.online) count++;
        }
        return count;
    }

    // ======================== 指令响应处理 ========================

    /**
     * 处理终端返回的指令响应
     */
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

    // ======================== 指令下发（云端 → 终端） ========================

    /**
     * 发布指令到指定主题
     */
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

    /**
     * 构建指令公共头部
     */
    private JsonObject buildCommandHeader(String cmdType, String targetDevice) {
        JsonObject cmd = new JsonObject();
        cmd.addProperty("cmd_id", "CMD" + System.currentTimeMillis() + UUID.randomUUID().toString().substring(0, 4));
        cmd.addProperty("cmd_type", cmdType);
        cmd.addProperty("target_device", targetDevice);
        cmd.addProperty("timestamp", java.time.OffsetDateTime.now().toString());
        cmd.addProperty("timeout_seconds", 30);
        return cmd;
    }

    /**
     * 发送商品查询指令
     * @param targetDevice 目标设备ID（"all"为广播）
     * @param queryType 查询类型: all / by_id / by_barcode / by_name
     * @param params 额外参数（goods_id / barcode / keyword）
     */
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

    /**
     * 发送远程结算指令
     * @param targetDevice 目标设备ID
     * @param action 操作: checkout / cancel / reset
     * @param params 额外参数（goods_id / weight / payment_method / operator_id）
     */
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

    /**
     * 发送配置指令
     * @param targetDevice 目标设备ID
     * @param action 操作: get / set / set_batch / reset
     * @param configKey 配置项（action=get/set时使用）
     * @param configValue 配置值（action=set时使用）
     */
    public void sendConfigCommand(String targetDevice, String action, String configKey, Object configValue) {
        JsonObject cmd = buildCommandHeader("config", targetDevice);
        JsonObject params = new JsonObject();
        params.addProperty("action", action);
        if (configKey != null) params.addProperty("config_key", configKey);
        if (configValue != null) {
            // 保持原始类型：数字用 Number，布尔用 Boolean，其他用 String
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

    /**
     * 发送批量配置指令
     */
    public void sendBatchConfigCommand(String targetDevice, JsonObject configs) {
        JsonObject cmd = buildCommandHeader("config", targetDevice);
        JsonObject params = new JsonObject();
        params.addProperty("action", "set_batch");
        cmd.add("params", params);
        cmd.getAsJsonObject("params").add("configs", configs);
        publishCommand(TOPIC_CMD_CONFIG, cmd);
    }

    /**
     * 发送系统控制指令
     * @param targetDevice 目标设备ID
     * @param action 操作: reboot / shutdown / restart_app / tare / calibrate / sync_time
     */
    public void sendSystemCommand(String targetDevice, String action) {
        JsonObject cmd = buildCommandHeader("system", targetDevice);
        JsonObject params = new JsonObject();
        params.addProperty("action", action);
        cmd.add("params", params);
        publishCommand(TOPIC_CMD_SYSTEM, cmd);
    }

    // ======================== 状态查询 ========================

    public boolean isRunning() { return running; }
    public boolean isConnected() { return client != null && client.isConnected(); }
}

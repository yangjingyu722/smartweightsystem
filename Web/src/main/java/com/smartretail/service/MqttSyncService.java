package com.smartretail.service;

import com.smartretail.dao.DBUtil;
import com.google.gson.Gson;
import com.google.gson.JsonObject;
import com.google.gson.JsonParser;
import org.eclipse.paho.client.mqttv3.*;
import org.eclipse.paho.client.mqttv3.persist.MemoryPersistence;
import org.eclipse.paho.client.mqttv3.IMqttDeliveryToken;
import org.eclipse.paho.client.mqttv3.MqttCallbackExtended;

import com.smartretail.util.ConfigUtil;
import java.nio.charset.StandardCharsets;
import java.sql.Connection;
import java.sql.PreparedStatement;
import java.sql.ResultSet;
import java.sql.SQLException;
import java.util.Map;
import java.util.UUID;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.atomic.AtomicLong;

/**
 * MQTT v3.1.1 数据同步服务
 * - 订阅 Qt 终端上报的数据主题，写入 MySQL 数据库
 * - 发布指令到 Qt 终端（商品查询/远程结算/配置/系统控制）
 * - 管理设备在线状态
 */
public class MqttSyncService {

    private static MqttSyncService instance;
    private volatile MqttClient client;
    private final Gson gson = new Gson();
    private volatile boolean running = false;
    private volatile boolean connecting = false;  // 防止多个重连线程同时运行

    private String broker = ConfigUtil.getMqttBrokerUrl();
    private String clientId = "SmartRetail-Web-" + System.currentTimeMillis();

    // 连接诊断信息
    private volatile String connectedBroker = "";
    private volatile String lastError = "";
    private volatile long lastConnectAttempt = 0;
    private volatile long lastConnectedTime = 0;
    private final AtomicLong totalMessagesReceived = new AtomicLong(0);
    private final AtomicLong totalOrdersSynced = new AtomicLong(0);
    private final AtomicLong totalAlarmsSynced = new AtomicLong(0);
    private volatile long lastMessageTime = 0;

    // 单一 Broker 配置（重要：Qt 端和 Web 端必须连接同一个 Broker）
    // 使用 ConfigUtil 中配置的 Broker，不再多 Broker 回退
    // 因为多 Broker 回退会导致两端连接到不同 Broker，数据无法同步
    private String[] brokerFallbackList = {
        ConfigUtil.getMqttBrokerUrl()
    };

    // 订阅主题（终端 → 云端）
    private String[] subscribeTopics = {
        "/store/data",
        "/store/alarm",
        "/store/alarm_status",
        "/store/environment",
        "/store/heartbeat",
        "/store/response",
        "/store/order_summary",
        "/store/goods_sync",
        "/store/bulk_sync"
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
        public double currentWeight;
        public double currentDistance;
        public boolean sensorConnected;
        public boolean visionConnected;
        public boolean antifraudConnected;
        public boolean dbConnected;

        @Override
        public String toString() {
            return deviceId + (online ? "[在线]" : "[离线]") + " 订单:" + todayOrders + " 营业额:" + todaySales
                + " 重量:" + String.format("%.3f", currentWeight) + "kg 测距:" + String.format("%.0f", currentDistance) + "mm";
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
        startHealthCheck();
    }

    private void startWithRetry() {
        if (connecting) {
            System.out.println("[MqttSync] startWithRetry 跳过: connecting=true (已有重连线程在运行)");
            return;  // 防止多个重连线程同时运行
        }
        connecting = true;
        new Thread(() -> {
            final int[] retryCount = {0};
            int brokerIndex = 0;
            while (running) {
                String currentBroker = brokerFallbackList[brokerIndex % brokerFallbackList.length];
                lastConnectAttempt = System.currentTimeMillis();
                try {
                    System.out.println("[MqttSync] 尝试连接 MQTT Broker: " + currentBroker
                            + " (尝试 " + (brokerIndex + 1) + "/" + brokerFallbackList.length + ")");
                    client = new MqttClient(currentBroker, clientId, new MemoryPersistence());

                    MqttConnectOptions options = new MqttConnectOptions();
                    options.setCleanSession(true);
                    options.setConnectionTimeout(10);
                    options.setKeepAliveInterval(90);  // 90秒，与 Qt 端保持一致，对不稳定网络更宽容
                    options.setAutomaticReconnect(true);
                    options.setMaxReconnectDelay(30000);  // 最大重连间隔 30秒

                    client.setCallback(new MqttCallbackExtended() {
                        @Override
                        public void connectComplete(boolean reconnect, String serverURI) {
                            if (reconnect) {
                                // 自动重连后必须重新订阅主题（CleanSession=true 时订阅会丢失）
                                System.out.println("[MqttSync] MQTT 自动重连成功，重新订阅所有主题...");
                                lastConnectedTime = System.currentTimeMillis();
                                lastError = "";
                                connecting = false;  // 重置标志位，允许后续重连
                                subscribeTopics();
                            }
                        }

                        @Override
                        public void connectionLost(Throwable cause) {
                            System.out.println("[MqttSync] 断开: " + (cause != null ? cause.getMessage() : "unknown"));
                            lastError = cause != null ? cause.getMessage() : "unknown";
                            // 关键：重置 connecting 标志位，否则健康检查无法触发手动重连
                            connecting = false;
                        }

                        @Override
                        public void messageArrived(String topic, MqttMessage message) {
                            handleMessage(topic, new String(message.getPayload(), StandardCharsets.UTF_8));
                        }

                        @Override
                        public void deliveryComplete(IMqttDeliveryToken token) {}
                    });

                    client.connect(options);
                    connectedBroker = currentBroker;
                    broker = currentBroker;
                    lastConnectedTime = System.currentTimeMillis();
                    lastError = "";
                    connecting = false;  // 关键：重置标志位，否则连接断开后永远无法重连
                    System.out.println("[MqttSync] ✓ MQTT v3.1.1 已连接: " + currentBroker);
                    retryCount[0] = 0;
                    subscribeTopics();
                    return;
                } catch (Exception e) {
                    lastError = currentBroker + " -> " + e.getMessage();
                    System.out.println("[MqttSync] 连接失败: " + currentBroker + " - " + e.getMessage());
                    brokerIndex++;
                    // 所有 Broker 都试过一轮后，等待更长时间
                    if (brokerIndex % brokerFallbackList.length == 0) {
                        retryCount[0]++;
                        // 指数退避：5s, 10s, 15s, 20s, 25s, 30s(封顶)
                        long delay = Math.min(retryCount[0] * 5000L, 30000L);
                        System.out.println("[MqttSync] Broker 连接失败，" + (delay / 1000) + "秒后重试(第" + retryCount[0] + "轮)");
                        try { Thread.sleep(delay); } catch (InterruptedException ignored) {}
                    }
                }
            }
            connecting = false;
        }, "mqtt-sync-thread").start();
    }

    /**
     * MQTT 连接健康检查线程
     * 每 60 秒检查一次连接状态，如果连接断开超过 2 分钟则强制重新连接
     * 这是 automaticReconnect 的后备保障机制
     */
    private void startHealthCheck() {
        new Thread(() -> {
            int healthCheckCounter = 0;
            while (running) {
                try {
                    Thread.sleep(60000); // 每60秒检查一次
                } catch (InterruptedException ignored) {
                    break;
                }
                if (!running) break;

                healthCheckCounter++;

                // 每6次健康检查(约6分钟)清理一次旧环境数据，保留30天
                if (healthCheckCounter % 6 == 0) {
                    cleanupOldEnvironmentData(30);
                }

                try {
                    if (client == null) {
                        System.out.println("[MqttSync] 健康检查: client 为 null，触发重新连接");
                        connecting = false;
                        startWithRetry();
                        continue;
                    }

                    if (!client.isConnected()) {
                        long disconnectDuration = System.currentTimeMillis() - lastConnectedTime;
                        System.out.println("[MqttSync] 健康检查: 连接断开已 "
                                + (disconnectDuration / 1000) + " 秒，lastError=" + lastError
                                + " connecting=" + connecting);

                        // 安全机制: 如果 connecting 标志卡在 true 超过 5 分钟，强制重置
                        if (connecting && disconnectDuration > 300000) {
                            System.out.println("[MqttSync] 健康检查: connecting 标志卡住超过 5 分钟，强制重置");
                            connecting = false;
                        }

                        // 如果断开超过 120 秒，且 automaticReconnect 没有恢复，强制重新连接
                        if (disconnectDuration > 120000) {
                            System.out.println("[MqttSync] 健康检查: 断开超过 2 分钟，强制重新初始化连接");
                            try {
                                client.close();
                            } catch (Exception ignored) {}
                            client = null;
                            connecting = false;  // 强制重置，确保 startWithRetry 能执行
                            startWithRetry();
                        }
                    } else {
                        // 连接正常，检查是否需要重新订阅（以防 connectComplete 回调遗漏）
                        long msgGap = lastMessageTime > 0
                                ? (System.currentTimeMillis() - lastMessageTime) / 1000 : 0;
                        if (msgGap > 300) {
                            // 超过 5 分钟没收到任何消息，可能订阅丢失，重新订阅
                            System.out.println("[MqttSync] 健康检查: " + msgGap
                                    + " 秒未收到消息，重新订阅主题");
                            subscribeTopics();
                            lastMessageTime = System.currentTimeMillis();
                        }
                    }
                } catch (Exception e) {
                    System.out.println("[MqttSync] 健康检查异常: " + e.getMessage());
                }
            }
        }, "mqtt-health-check").start();
    }

    public void stop() {
        running = false;
        connecting = false;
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
            // QoS 说明: 所有主题使用 QoS 1 确保可靠投递
            // Qt 端发布环境/心跳也使用 QoS 1，两端 QoS 一致才能保证消息不丢失
            int[] qos = {1, 1, 1, 1, 1, 1, 1, 1, 1};
            client.subscribe(subscribeTopics, qos);
            for (int i = 0; i < subscribeTopics.length; i++) {
                System.out.println("[MqttSync] 已订阅: " + subscribeTopics[i] + " QoS=" + qos[i]);
            }
        } catch (Exception e) {
            System.out.println("[MqttSync] 订阅失败: " + e.getMessage());
        }
    }

    private void handleMessage(String topic, String payload) {
        totalMessagesReceived.incrementAndGet();
        lastMessageTime = System.currentTimeMillis();
        try {
            JsonObject root = JsonParser.parseString(payload).getAsJsonObject();
            String dataType = root.has("data_type") ? root.get("data_type").getAsString() : "";
            String deviceId = root.has("device_id") ? root.get("device_id").getAsString() : "";
            JsonObject payloadObj = root.has("payload") ? root.getAsJsonObject("payload") : root;

            System.out.println("[MqttSync] 收到(#" + totalMessagesReceived.get() + "): topic=" + topic + " type=" + dataType + " device=" + deviceId);

            if ("/store/data".equals(topic)) {
                syncOrder(payloadObj, deviceId);
            } else if ("/store/alarm".equals(topic)) {
                syncAlarm(payloadObj, deviceId);
            } else if ("/store/alarm_status".equals(topic)) {
                syncAlarmStatus(payloadObj, deviceId);
            } else if ("/store/environment".equals(topic)) {
                syncEnvironment(payloadObj, deviceId);
            } else if ("/store/heartbeat".equals(topic)) {
                updateDeviceStatus(payloadObj, deviceId);
            } else if ("/store/response".equals(topic)) {
                handleCommandResponse(payloadObj, deviceId);
            } else if ("/store/order_summary".equals(topic)) {
                String summaryOrderNo = payloadObj.has("order_no") ? payloadObj.get("order_no").getAsString() : "";
                double summaryTotal = payloadObj.has("total_amount") ? payloadObj.get("total_amount").getAsDouble() : 0;
                int summaryCount = payloadObj.has("item_count") ? payloadObj.get("item_count").getAsInt() : 0;
                System.out.println("[MqttSync] 订单汇总: " + summaryOrderNo + " 共" + summaryCount + "件 总计=" + summaryTotal);
            } else if ("/store/goods_sync".equals(topic)) {
                syncGoods(payloadObj, deviceId);
            } else if ("/store/bulk_sync".equals(topic)) {
                syncBulkData(payloadObj, deviceId);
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

        int goodsId = p.get("goods_id").isJsonPrimitive() && p.get("goods_id").getAsJsonPrimitive().isNumber()
            ? p.get("goods_id").getAsInt() : Integer.parseInt(p.get("goods_id").getAsString());
        String goodsName = p.get("goods_name").getAsString();

        // 去重: 使用 order_no + goods_id + goods_name 组合
        if (isOrderItemExists(orderNo, goodsId, goodsName)) {
            System.out.println("[MqttSync] 订单明细已存在，跳过: " + orderNo + " goodsId=" + goodsId);
            return;
        }

        // goods_id=0 (手动添加商品) 无外键引用，需要创建占位商品记录
        if (goodsId <= 0) {
            goodsId = ensureManualGoodsExists(goodsName, p.has("unit_price") ? p.get("unit_price").getAsDouble() : 0);
        } else if (!isGoodsExists(goodsId)) {
            System.out.println("[MqttSync] 商品不存在，自动创建: id=" + goodsId + " name=" + goodsName);
            insertGoodsIfNotExists(goodsId, goodsName, p.has("unit_price") ? p.get("unit_price").getAsDouble() : 0);
        }

        // 读取计价单位: "kg"=称重, "个"=计件 (默认 kg)
        String unit = p.has("unit") ? p.get("unit").getAsString() : "kg";
        int quantity = p.has("quantity") ? p.get("quantity").getAsInt() : 1;

        String sql = "INSERT INTO orders (order_no, goods_id, goods_name, weight, unit_price, "
                   + "total_amount, quantity, unit, checkout_status, payment_method, operator_id, remark, created_at) "
                   + "VALUES (?, ?, ?, ?, ?, ?, ?, ?, 1, ?, ?, ?, NOW())";

        try (Connection conn = DBUtil.getConnection();
             PreparedStatement ps = conn.prepareStatement(sql)) {
            ps.setString(1, orderNo);
            ps.setInt(2, goodsId);
            ps.setString(3, goodsName);
            ps.setDouble(4, p.get("weight").getAsDouble());
            ps.setDouble(5, p.has("unit_price") ? p.get("unit_price").getAsDouble() : 0);
            ps.setDouble(6, p.get("total_amount").getAsDouble());
            ps.setInt(7, quantity);
            ps.setString(8, unit);
            ps.setString(9, p.has("payment_method") ? p.get("payment_method").getAsString() : "cash");
            ps.setInt(10, p.has("operator_id") ? p.get("operator_id").getAsInt() : 0);
            ps.setString(11, "sync:" + deviceId);

            int rows = ps.executeUpdate();
            totalOrdersSynced.incrementAndGet();
            System.out.println("[MqttSync] 订单明细同步成功: " + orderNo + " goodsId=" + goodsId
                    + " qty=" + quantity + " unit=" + unit + " (" + rows + " 行)");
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

    private boolean isOrderItemExists(String orderNo, int goodsId) {
        return isOrderItemExists(orderNo, goodsId, null);
    }

    private boolean isOrderItemExists(String orderNo, int goodsId, String goodsName) {
        String sql;
        if (goodsName != null && !goodsName.isEmpty()) {
            sql = "SELECT COUNT(*) FROM orders WHERE order_no = ? AND goods_id = ? AND goods_name = ?";
        } else {
            sql = "SELECT COUNT(*) FROM orders WHERE order_no = ? AND goods_id = ?";
        }
        try (Connection conn = DBUtil.getConnection();
             PreparedStatement ps = conn.prepareStatement(sql)) {
            ps.setString(1, orderNo);
            ps.setInt(2, goodsId);
            if (goodsName != null && !goodsName.isEmpty()) {
                ps.setString(3, goodsName);
            }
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
     * 为手动添加的商品(goods_id=0)创建占位记录，返回可用的 goods_id
     * 按商品名称查找已有记录，不存在则新增
     */
    private int ensureManualGoodsExists(String goodsName, double price) {
        // 先按名称查找
        try {
            Map<String, Object> existing = DBUtil.queryOne(
                "SELECT id FROM goods WHERE name = ? AND status = 1", goodsName);
            if (existing != null && !existing.isEmpty()) {
                return ((Number) existing.get("id")).intValue();
            }
        } catch (Exception e) {
            System.out.println("[MqttSync] 查找手动商品失败: " + e.getMessage());
        }
        // 不存在则新增
        try {
            return DBUtil.executeInsert(
                "INSERT INTO goods (name, price, category, unit, barcode, status) VALUES (?, ?, '其他', 'kg', '', 1)",
                goodsName, price);
        } catch (Exception e) {
            System.out.println("[MqttSync] 创建手动商品失败: " + e.getMessage());
        }
        return 1; // 回退到ID=1的商品
    }

    private void syncAlarm(JsonObject p, String deviceId) {
        // 去重: 使用 alarm_id(终端本地ID) + device_id 组合作为唯一标识
        String alarmUuid = "";
        if (p.has("alarm_id")) {
            alarmUuid = deviceId + ":" + p.get("alarm_id").getAsString();
        }

        // 检查是否已存在（防止 MQTT QoS 1 重传导致重复）
        if (!alarmUuid.isEmpty() && isAlarmExists(alarmUuid)) {
            System.out.println("[MqttSync] 告警已存在(去重)，跳过: uuid=" + alarmUuid);
            return;
        }

        String sql = "INSERT INTO alarms (alarm_type, risk_score, weight_data, capture_img, "
                   + "sensor_data, description, alarm_uuid, status, created_at) "
                   + "VALUES (?, ?, ?, ?, ?, ?, ?, ?, NOW())";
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
            ps.setString(7, alarmUuid.isEmpty() ? null : alarmUuid);
            ps.setInt(8, p.has("status") ? p.get("status").getAsInt() : 0);

            int rows = ps.executeUpdate();
            totalAlarmsSynced.incrementAndGet();
            System.out.println("[MqttSync] 告警同步成功: " + p.get("alarm_type").getAsString() + " (" + rows + " 行) uuid=" + alarmUuid);
        } catch (Exception e) {
            System.out.println("[MqttSync] 告警同步失败: " + e.getMessage());
        }
    }

    /**
     * 检查告警是否已存在（基于 alarm_uuid 去重）
     */
    private boolean isAlarmExists(String alarmUuid) {
        try {
            Object result = DBUtil.queryScalar(
                "SELECT COUNT(*) FROM alarms WHERE alarm_uuid = ?", alarmUuid);
            return result != null && ((Number) result).intValue() > 0;
        } catch (Exception e) {
            System.out.println("[MqttSync] 告警去重查询失败: " + e.getMessage());
            return false;
        }
    }

    /**
     * 处理 Qt 端告警状态变更同步（处理/忽略）
     * Qt 端发送的 alarm_id 是本地 SQLite ID，Web 端需要通过 alarm_uuid 查找对应的 MySQL 记录
     * alarm_uuid 格式: deviceId:localAlarmId
     */
    private void syncAlarmStatus(JsonObject p, String deviceId) {
        int alarmId = p.has("alarm_id") ? p.get("alarm_id").getAsInt() : 0;
        int status = p.has("status") ? p.get("status").getAsInt() : 0;
        if (alarmId <= 0) {
            System.out.println("[MqttSync] 告警状态同步: 无效的 alarmId");
            return;
        }

        // 构造 alarm_uuid 查找 MySQL 中的对应记录
        // alarm_uuid = deviceId + ":" + localAlarmId
        String alarmUuid = deviceId.isEmpty() ? "" : (deviceId + ":" + alarmId);

        String sql;
        if (!alarmUuid.isEmpty()) {
            // 优先通过 alarm_uuid 查找（跨数据库唯一标识）
            sql = "UPDATE alarms SET status = ? WHERE alarm_uuid = ?";
        } else {
            // 回退: 直接用 id 查找（兼容旧版无 header 的消息）
            sql = "UPDATE alarms SET status = ? WHERE id = ?";
        }

        try (Connection conn = DBUtil.getConnection();
             PreparedStatement ps = conn.prepareStatement(sql)) {
            ps.setInt(1, status);
            if (!alarmUuid.isEmpty()) {
                ps.setString(2, alarmUuid);
            } else {
                ps.setInt(2, alarmId);
            }
            int rows = ps.executeUpdate();
            System.out.println("[MqttSync] 告警状态同步成功: alarm_id=" + alarmId
                + " uuid=" + alarmUuid + " status=" + status + " (" + rows + " 行)");
        } catch (Exception e) {
            System.out.println("[MqttSync] 告警状态同步失败: " + e.getMessage());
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

    /**
     * 处理 Qt 端上报的商品变更（新增/修改/删除），同步到 MySQL
     */
    private void syncGoods(JsonObject p, String deviceId) {
        String action = p.has("action") ? p.get("action").getAsString() : "";
        int goodsId = p.has("goods_id") ? p.get("goods_id").getAsInt() : 0;
        String name = p.has("name") ? p.get("name").getAsString() : "";
        double price = p.has("price") ? p.get("price").getAsDouble() : 0;
        String category = p.has("category") ? p.get("category").getAsString() : "";
        String unit = p.has("unit") ? p.get("unit").getAsString() : "kg";
        String barcode = p.has("barcode") ? p.get("barcode").getAsString() : "";

        try {
            if ("add".equals(action)) {
                // 检查是否已存在（按 ID 或条形码去重）
                boolean exists = false;
                if (goodsId > 0) {
                    Map<String, Object> existing = DBUtil.queryOne("SELECT id FROM goods WHERE id = ?", goodsId);
                    exists = (existing != null && !existing.isEmpty());
                }
                if (!exists && !barcode.isEmpty()) {
                    Map<String, Object> existing = DBUtil.queryOne("SELECT id FROM goods WHERE barcode = ? AND status = 1", barcode);
                    exists = (existing != null && !existing.isEmpty());
                }

                if (exists) {
                    // 已存在则更新
                    DBUtil.executeUpdate(
                        "UPDATE goods SET name=?, price=?, category=?, unit=?, barcode=?, status=1 WHERE id=?",
                        name, price, category, unit, barcode, goodsId);
                    System.out.println("[MqttSync] 商品已存在，已更新: id=" + goodsId + " name=" + name);
                } else {
                    // 不存在则新增
                    DBUtil.executeInsert(
                        "INSERT INTO goods (name, price, category, unit, barcode, status) VALUES (?, ?, ?, ?, ?, 1)",
                        name, price, category, unit, barcode);
                    System.out.println("[MqttSync] 商品同步新增成功: name=" + name + " price=" + price + " barcode=" + barcode);
                }
            } else if ("modify".equals(action)) {
                int rows = DBUtil.executeUpdate(
                    "UPDATE goods SET name=?, price=?, category=?, unit=?, barcode=? WHERE id=?",
                    name, price, category, unit, barcode, goodsId);
                System.out.println("[MqttSync] 商品同步修改成功: id=" + goodsId + " name=" + name + " (" + rows + " 行)");
            } else if ("delete".equals(action)) {
                int rows = DBUtil.executeUpdate("UPDATE goods SET status = 0 WHERE id = ?", goodsId);
                System.out.println("[MqttSync] 商品同步删除(下架)成功: id=" + goodsId + " (" + rows + " 行)");
            } else {
                System.out.println("[MqttSync] 未知商品同步操作: " + action);
            }
        } catch (Exception e) {
            System.out.println("[MqttSync] 商品同步失败: " + e.getMessage());
        }
    }

    /**
     * 处理 Qt 端批量上传的历史订单和告警数据，同步到 MySQL
     * 使用 order_no 去重，避免重复插入
     */
    private void syncBulkData(JsonObject p, String deviceId) {
        int orderCount = 0;
        int alarmCount = 0;
        int orderSkipped = 0;
        int alarmSkipped = 0;

        // 使用事务保证批量同步的原子性：全部成功才提交，任一失败回滚
        Connection conn = null;
        try {
            conn = DBUtil.getConnection();
            conn.setAutoCommit(false);

        // 同步订单
        if (p.has("orders") && p.get("orders").isJsonArray()) {
            com.google.gson.JsonArray orders = p.getAsJsonArray("orders");
            String orderSql = "INSERT INTO orders (order_no, goods_id, goods_name, weight, unit_price, "
                           + "total_amount, quantity, unit, checkout_status, payment_method, "
                           + "operator_id, remark, created_at) "
                           + "VALUES (?, ?, ?, ?, ?, ?, ?, ?, 1, ?, ?, ?, ?)";
            PreparedStatement orderPs = conn.prepareStatement(orderSql);
            for (com.google.gson.JsonElement elem : orders) {
                JsonObject o = elem.getAsJsonObject();
                String orderNo = o.has("order_no") ? o.get("order_no").getAsString() : "";
                if (orderNo.isEmpty()) continue;

                int goodsId = o.has("goods_id") ? o.get("goods_id").getAsInt() : 0;
                String bulkGoodsName = o.has("goods_name") ? o.get("goods_name").getAsString() : "";
                if (isOrderItemExists(orderNo, goodsId, bulkGoodsName)) {
                    orderSkipped++;
                    continue;
                }

                // 确保商品存在 (goods_id=0 时创建占位记录)
                if (goodsId <= 0) {
                    double price = o.has("unit_price") ? o.get("unit_price").getAsDouble() : 0;
                    goodsId = ensureManualGoodsExists(
                        bulkGoodsName.isEmpty() ? "手动商品" : bulkGoodsName, price);
                } else if (!isGoodsExists(goodsId)) {
                    double price = o.has("unit_price") ? o.get("unit_price").getAsDouble() : 0;
                    insertGoodsIfNotExists(goodsId,
                        bulkGoodsName.isEmpty() ? "未知商品" : bulkGoodsName, price);
                }

                orderPs.setString(1, orderNo);
                orderPs.setInt(2, goodsId);
                orderPs.setString(3, o.has("goods_name") ? o.get("goods_name").getAsString() : "");
                orderPs.setDouble(4, o.has("weight") ? o.get("weight").getAsDouble() : 0);
                orderPs.setDouble(5, o.has("unit_price") ? o.get("unit_price").getAsDouble() : 0);
                orderPs.setDouble(6, o.has("total_amount") ? o.get("total_amount").getAsDouble() : 0);
                orderPs.setInt(7, o.has("quantity") ? o.get("quantity").getAsInt() : 1);
                orderPs.setString(8, o.has("unit") ? o.get("unit").getAsString() : "kg");
                orderPs.setString(9, o.has("payment_method") ? o.get("payment_method").getAsString() : "cash");
                orderPs.setInt(10, o.has("operator_id") ? o.get("operator_id").getAsInt() : 0);
                orderPs.setString(11, "bulk_sync:" + deviceId);
                psSetStringOrNull(orderPs, 12, o, "created_at");
                orderPs.executeUpdate();
                orderCount++;
            }
            orderPs.close();
        }

        // 同步告警 (带去重)
        if (p.has("alarms") && p.get("alarms").isJsonArray()) {
            com.google.gson.JsonArray alarms = p.getAsJsonArray("alarms");
            String alarmSql = "INSERT INTO alarms (alarm_type, risk_score, weight_data, capture_img, "
                           + "sensor_data, description, alarm_uuid, status, created_at) "
                           + "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)";
            PreparedStatement alarmPs = conn.prepareStatement(alarmSql);
            for (com.google.gson.JsonElement elem : alarms) {
                JsonObject a = elem.getAsJsonObject();

                // 去重: alarm_id + device_id
                String alarmUuid = "";
                if (a.has("alarm_id")) {
                    alarmUuid = deviceId + ":" + a.get("alarm_id").getAsString();
                }
                if (!alarmUuid.isEmpty()) {
                    try {
                        PreparedStatement checkPs = conn.prepareStatement(
                            "SELECT COUNT(*) FROM alarms WHERE alarm_uuid = ?");
                        checkPs.setString(1, alarmUuid);
                        ResultSet rs = checkPs.executeQuery();
                        if (rs.next() && rs.getInt(1) > 0) {
                            alarmSkipped++;
                            rs.close();
                            checkPs.close();
                            continue;
                        }
                        rs.close();
                        checkPs.close();
                    } catch (Exception e) {
                        System.out.println("[MqttSync] 批量告警去重查询失败: " + e.getMessage());
                    }
                }

                alarmPs.setString(1, a.has("alarm_type") ? a.get("alarm_type").getAsString() : "unknown");
                alarmPs.setDouble(2, a.has("risk_score") ? a.get("risk_score").getAsDouble() : 0);
                alarmPs.setDouble(3, a.has("weight_data") ? a.get("weight_data").getAsDouble() : 0);
                alarmPs.setString(4, a.has("capture_img") ? a.get("capture_img").getAsString() : "");
                alarmPs.setString(5, a.has("sensor_data") ? a.get("sensor_data").getAsString() : "");
                alarmPs.setString(6, a.has("description") ? a.get("description").getAsString() : "");
                alarmPs.setString(7, alarmUuid.isEmpty() ? null : alarmUuid);
                alarmPs.setInt(8, a.has("status") ? a.get("status").getAsInt() : 0);
                psSetStringOrNull(alarmPs, 9, a, "created_at");
                alarmPs.executeUpdate();
                alarmCount++;
            }
            alarmPs.close();
        }

            conn.commit();
            System.out.println("[MqttSync] 批量同步完成(事务提交): 订单=" + orderCount
                + "(跳过" + orderSkipped + ") 告警=" + alarmCount + "(跳过" + alarmSkipped + ")");
        } catch (Exception e) {
            System.out.println("[MqttSync] 批量同步失败(事务回滚): " + e.getMessage());
            if (conn != null) {
                try { conn.rollback(); } catch (Exception ignored) {}
            }
        } finally {
            if (conn != null) {
                try { conn.setAutoCommit(true); conn.close(); } catch (Exception ignored) {}
            }
        }
    }

    /**
     * 安全设置 String 参数，如果 JSON 中不存在该字段则设为 null
     */
    private void psSetStringOrNull(PreparedStatement ps, int index, JsonObject obj, String field) throws SQLException {
        if (obj.has(field) && !obj.get(field).isJsonNull()) {
            ps.setString(index, obj.get(field).getAsString());
        } else {
            ps.setNull(index, java.sql.Types.VARCHAR);
        }
    }

    /**
     * 向 Qt 终端推送商品变更指令（Web端 → Qt端）
     * @param targetDevice 目标设备 ID，"all" 表示所有设备
     * @param action 操作类型: "add" / "modify" / "delete"
     * @param goodsId 商品 ID
     * @param name 商品名称
     * @param price 单价
     * @param category 分类
     * @param unit 计价单位
     * @param barcode 条形码
     */
    public void sendGoodsSyncCommand(String targetDevice, String action, int goodsId,
                                      String name, double price, String category,
                                      String unit, String barcode) {
        JsonObject cmd = buildCommandHeader("goods_sync", targetDevice);
        JsonObject params = new JsonObject();
        params.addProperty("action", action);
        params.addProperty("goods_id", goodsId);
        params.addProperty("name", name != null ? name : "");
        params.addProperty("price", price);
        params.addProperty("category", category != null ? category : "");
        params.addProperty("unit", unit != null ? unit : "kg");
        params.addProperty("barcode", barcode != null ? barcode : "");
        cmd.add("params", params);
        publishCommand(TOPIC_CMD_GOODS, cmd);
        System.out.println("[MqttSync] 商品同步指令已推送: action=" + action + " id=" + goodsId + " name=" + name);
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
        status.currentWeight = p.has("current_weight") ? p.get("current_weight").getAsDouble() : 0;
        status.currentDistance = p.has("current_distance") ? p.get("current_distance").getAsDouble() : 0;
        status.sensorConnected = p.has("sensor_connected") && p.get("sensor_connected").getAsBoolean();
        status.visionConnected = p.has("vision_connected") && p.get("vision_connected").getAsBoolean();
        status.antifraudConnected = p.has("antifraud_connected") && p.get("antifraud_connected").getAsBoolean();
        status.dbConnected = p.has("db_connected") && p.get("db_connected").getAsBoolean();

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

    /**
     * 获取 MQTT 连接诊断信息
     */
    public java.util.Map<String, Object> getDiagnosticInfo() {
        java.util.Map<String, Object> info = new java.util.LinkedHashMap<>();
        info.put("running", running);
        info.put("connected", isConnected());
        info.put("connecting", connecting);
        info.put("connected_broker", connectedBroker);
        info.put("configured_broker", ConfigUtil.getMqttBrokerUrl());
        info.put("last_error", lastError);
        info.put("last_connect_attempt", lastConnectAttempt > 0
                ? new java.util.Date(lastConnectAttempt).toString() : "N/A");
        info.put("last_connected_time", lastConnectedTime > 0
                ? new java.util.Date(lastConnectedTime).toString() : "N/A");
        info.put("total_messages_received", totalMessagesReceived.get());
        info.put("total_orders_synced", totalOrdersSynced.get());
        info.put("total_alarms_synced", totalAlarmsSynced.get());
        info.put("last_message_time", lastMessageTime > 0
                ? new java.util.Date(lastMessageTime).toString() : "N/A");
        info.put("online_devices", getOnlineDeviceCount());
        info.put("device_count", deviceStatusMap.size());
        return info;
    }

    /**
     * 向 Qt 终端发送全量数据同步请求
     * Qt 端收到后会上传最近7天的订单和告警数据
     * @param targetDevice 目标设备 ID，"all" 表示所有设备
     */
    public void sendSyncRequest(String targetDevice) {
        JsonObject cmd = buildCommandHeader("sync_request", targetDevice);
        JsonObject params = new JsonObject();
        params.addProperty("sync_type", "full");
        params.addProperty("days", 7);
        cmd.add("params", params);
        publishCommand(TOPIC_CMD, cmd);
        System.out.println("[MqttSync] 全量同步请求已发送: target=" + targetDevice);
    }

    /**
     * 向 Qt 终端推送告警状态变更
     * 当 Web 端处理/忽略告警时，同步状态到 Qt 终端
     * 注意: Web 端 MySQL 的 alarm id 与 Qt 端 SQLite 的 id 不同，
     * 需要从 alarm_uuid 中提取 Qt 本地 ID 再发送
     * @param targetDevice 目标设备 ID，"all" 表示所有设备
     * @param alarmId MySQL 中的告警 ID
     * @param status 新状态 (0=未处理, 1=已处理, 2=已忽略)
     */
    public void sendAlarmStatusSync(String targetDevice, int alarmId, int status) {
        // 从 MySQL 查找 alarm_uuid，提取 Qt 本地 alarm_id
        int qtLocalAlarmId = alarmId;
        try {
            Object uuidResult = DBUtil.queryScalar(
                "SELECT alarm_uuid FROM alarms WHERE id = ?", alarmId);
            if (uuidResult != null) {
                String alarmUuid = uuidResult.toString();
                // alarm_uuid 格式: deviceId:localAlarmId
                int colonIdx = alarmUuid.lastIndexOf(':');
                if (colonIdx > 0 && colonIdx < alarmUuid.length() - 1) {
                    String localIdStr = alarmUuid.substring(colonIdx + 1);
                    qtLocalAlarmId = Integer.parseInt(localIdStr);
                    System.out.println("[MqttSync] 告警ID映射: MySQL id=" + alarmId
                        + " → Qt local id=" + qtLocalAlarmId + " uuid=" + alarmUuid);
                }
            }
        } catch (Exception e) {
            System.out.println("[MqttSync] 查找 alarm_uuid 失败，使用原始 ID: " + e.getMessage());
        }

        JsonObject cmd = buildCommandHeader("alarm_status_sync", targetDevice);
        JsonObject params = new JsonObject();
        params.addProperty("alarm_id", qtLocalAlarmId);  // 发送 Qt 本地 ID
        params.addProperty("status", status);
        cmd.add("params", params);
        publishCommand(TOPIC_CMD, cmd);
        System.out.println("[MqttSync] 告警状态同步已发送: qtLocalId=" + qtLocalAlarmId + " status=" + status);
    }

    /**
     * 定期清理超过指定天数的旧环境数据，防止 environment 表无限增长
     * @param daysToKeep 保留天数
     */
    private void cleanupOldEnvironmentData(int daysToKeep) {
        try {
            int deleted = DBUtil.executeUpdate(
                "DELETE FROM environment WHERE created_at < DATE_SUB(NOW(), INTERVAL ? DAY)",
                daysToKeep);
            if (deleted > 0) {
                System.out.println("[MqttSync] 环境数据清理: 删除" + deleted + "条超过" + daysToKeep + "天的旧数据");
            }
        } catch (Exception e) {
            System.out.println("[MqttSync] 环境数据清理失败: " + e.getMessage());
        }
    }
}

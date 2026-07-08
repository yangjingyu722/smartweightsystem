package com.smartretail.controller;

import com.smartretail.service.MqttSyncService;
import com.smartretail.util.ConfigUtil;
import com.smartretail.util.JsonUtil;
import com.smartretail.util.ThymeleafUtil;
import com.google.gson.JsonObject;
import com.google.gson.JsonParser;

import javax.servlet.ServletException;
import javax.servlet.http.*;
import java.io.BufferedReader;
import java.io.IOException;
import java.util.*;

/**
 * 设备管理与 MQTT 指令下发控制器
 *
 * API:
 *   GET  /api/devices/status         — 所有设备在线状态
 *   GET  /api/devices/status?id=xxx  — 指定设备状态
 *   POST /api/devices/cmd/goods      — 发送商品查询指令
 *   POST /api/devices/cmd/checkout   — 发送远程结算指令
 *   POST /api/devices/cmd/config     — 发送配置指令
 *   POST /api/devices/cmd/system     — 发送系统控制指令
 *   GET  /devices                    — 设备管理页面
 */
public class DeviceServlet extends HttpServlet {

    private final MqttSyncService mqttService = MqttSyncService.getInstance();

    @Override
    protected void doGet(HttpServletRequest req, HttpServletResponse resp) throws ServletException, IOException {
        String path = req.getRequestURI();

        try {
            if (path.contains("/api/devices/status")) {
                handleStatusApi(req, resp);
            } else if (path.contains("/api/mqtt/status")) {
                handleMqttStatusApi(req, resp);
            } else if (path.contains("/api/mqtt/config")) {
                handleMqttConfigApi(req, resp);
            } else if (path.contains("/api/mqtt/diagnostic")) {
                handleMqttDiagnosticApi(req, resp);
            } else {
                handleDevicePage(req, resp);
            }
        } catch (Exception e) {
            throw new ServletException(e);
        }
    }

    @Override
    protected void doPost(HttpServletRequest req, HttpServletResponse resp) throws ServletException, IOException {
        String path = req.getRequestURI();

        try {
            if (path.contains("/cmd/goods")) {
                handleGoodsCommand(req, resp);
            } else if (path.contains("/cmd/checkout")) {
                handleCheckoutCommand(req, resp);
            } else if (path.contains("/cmd/config")) {
                handleConfigCommand(req, resp);
            } else if (path.contains("/cmd/system")) {
                handleSystemCommand(req, resp);
            } else {
                sendError(resp, 404, "未知接口");
            }
        } catch (Exception e) {
            throw new ServletException(e);
        }
    }

    // ======================== 设备状态 API ========================

    private void handleStatusApi(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        String deviceId = req.getParameter("id");

        resp.setContentType("application/json;charset=UTF-8");

        if (deviceId != null && !deviceId.isEmpty()) {
            // 查询指定设备
            MqttSyncService.DeviceStatus status = mqttService.getDeviceStatusMap().get(deviceId);
            if (status != null) {
                resp.getWriter().write(JsonUtil.toJson(status));
            } else {
                resp.getWriter().write("{\"error\":\"设备未找到\",\"deviceId\":\"" + deviceId + "\"}");
            }
        } else {
            // 查询所有设备
            Map<String, MqttSyncService.DeviceStatus> allStatus = mqttService.getDeviceStatusMap();
            Map<String, Object> result = new LinkedHashMap<>();
            result.put("total", allStatus.size());
            result.put("online", mqttService.getOnlineDeviceCount());
            result.put("mqttConnected", mqttService.isConnected());
            result.put("devices", allStatus);
            resp.getWriter().write(JsonUtil.toJson(result));
        }
    }

    // ======================== 商品查询指令 ========================

    private void handleGoodsCommand(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        JsonObject body = readJsonBody(req);
        String targetDevice = getStringOrDefault(body, "target_device", "all");
        String queryType = getStringOrDefault(body, "query_type", "all");

        mqttService.sendGoodsQuery(targetDevice, queryType, body.has("params") ? body.getAsJsonObject("params") : null);

        sendSuccess(resp, "商品查询指令已发送", targetDevice);
    }

    // ======================== 远程结算指令 ========================

    private void handleCheckoutCommand(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        JsonObject body = readJsonBody(req);
        String targetDevice = getStringOrDefault(body, "target_device", "all");
        String action = getStringOrDefault(body, "action", "checkout");

        mqttService.sendCheckoutCommand(targetDevice, action, body.has("params") ? body.getAsJsonObject("params") : null);

        sendSuccess(resp, "远程结算指令已发送: " + action, targetDevice);
    }

    // ======================== 配置指令 ========================

    private void handleConfigCommand(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        JsonObject body = readJsonBody(req);
        String targetDevice = getStringOrDefault(body, "target_device", "all");
        String action = getStringOrDefault(body, "action", "set");

        if ("set_batch".equals(action) && body.has("configs")) {
            mqttService.sendBatchConfigCommand(targetDevice, body.getAsJsonObject("configs"));
        } else {
            String configKey = getStringOrDefault(body, "config_key", null);
            // 将 Gson JsonElement 转换为 Java 原生类型
            Object configValue = null;
            if (body.has("config_value") && !body.get("config_value").isJsonNull()) {
                com.google.gson.JsonElement elem = body.get("config_value");
                if (elem.isJsonPrimitive()) {
                    com.google.gson.JsonPrimitive prim = elem.getAsJsonPrimitive();
                    if (prim.isNumber()) {
                        configValue = prim.getAsDouble();
                    } else if (prim.isBoolean()) {
                        configValue = prim.getAsBoolean();
                    } else {
                        configValue = prim.getAsString();
                    }
                } else {
                    configValue = elem.toString();
                }
            }
            mqttService.sendConfigCommand(targetDevice, action, configKey, configValue);
        }

        sendSuccess(resp, "配置指令已发送: " + action, targetDevice);
    }

    // ======================== 系统控制指令 ========================

    private void handleSystemCommand(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        JsonObject body = readJsonBody(req);
        String targetDevice = getStringOrDefault(body, "target_device", "all");
        String action = getStringOrDefault(body, "action", null);

        if (action == null || action.isEmpty()) {
            sendError(resp, 400, "缺少 action 参数");
            return;
        }

        // 危险操作二次确认
        if ("reboot".equals(action) || "shutdown".equals(action) || "factory_reset".equals(action)) {
            boolean confirmed = body.has("confirm") && body.get("confirm").getAsBoolean();
            if (!confirmed) {
                sendError(resp, 400, "危险操作需要 confirm=true 确认");
                return;
            }
        }

        mqttService.sendSystemCommand(targetDevice, action);

        sendSuccess(resp, "系统控制指令已发送: " + action, targetDevice);
    }

    // ======================== MQTT 状态 API ========================

    /**
     * GET /api/mqtt/status — 获取 MQTT 连接状态
     */
    private void handleMqttStatusApi(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        resp.setContentType("application/json;charset=UTF-8");
        resp.getWriter().write("{\"connected\":" + mqttService.isConnected() +
                               ",\"onlineDevices\":" + mqttService.getOnlineDeviceCount() + "}");
    }

    // ======================== MQTT 配置 API ========================

    /**
     * GET /api/mqtt/config — 查看当前 MQTT 连接配置
     */
    private void handleMqttConfigApi(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        MqttSyncService mqttService = MqttSyncService.getInstance();

        JsonObject config = new JsonObject();
        config.addProperty("broker_host", ConfigUtil.getMqttBrokerHost());
        config.addProperty("broker_port", ConfigUtil.getMqttBrokerPort());
        config.addProperty("broker_url", ConfigUtil.getMqttBrokerUrl());
        config.addProperty("mqtt_connected", mqttService.isConnected());
        config.addProperty("service_running", mqttService.isRunning());
        config.addProperty("online_devices", mqttService.getOnlineDeviceCount());

        resp.setContentType("application/json;charset=UTF-8");
        resp.getWriter().write(JsonUtil.toJson(config));
    }

    /**
     * GET /api/mqtt/diagnostic — MQTT 连接诊断信息
     */
    private void handleMqttDiagnosticApi(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        MqttSyncService mqttService = MqttSyncService.getInstance();
        Map<String, Object> diag = mqttService.getDiagnosticInfo();
        resp.setContentType("application/json;charset=UTF-8");
        resp.getWriter().write(JsonUtil.toJson(diag));
    }

    // ======================== 设备管理页面 ========================

    private void handleDevicePage(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        Map<String, MqttSyncService.DeviceStatus> allStatus = mqttService.getDeviceStatusMap();
        int onlineCount = mqttService.getOnlineDeviceCount();

        // 转为 ArrayList 避免 Java 17 模块系统限制 ConcurrentHashMap.values()
        List<MqttSyncService.DeviceStatus> deviceList = new ArrayList<>(allStatus.values());

        ThymeleafUtil.process("devices/list", req, resp, ctx -> {
            ctx.setVariable("devices", deviceList);
            ctx.setVariable("totalDevices", deviceList.size());
            ctx.setVariable("onlineDevices", onlineCount);
            ctx.setVariable("mqttConnected", mqttService.isConnected());
            ctx.setVariable("navPage", "devices");
        });
    }

    // ======================== 工具方法 ========================

    private JsonObject readJsonBody(HttpServletRequest req) throws IOException {
        StringBuilder sb = new StringBuilder();
        try (BufferedReader reader = req.getReader()) {
            String line;
            while ((line = reader.readLine()) != null) {
                sb.append(line);
            }
        }
        String json = sb.toString().trim();
        if (json.isEmpty()) {
            return new JsonObject();
        }
        return JsonParser.parseString(json).getAsJsonObject();
    }

    private String getStringOrDefault(JsonObject obj, String key, String defaultValue) {
        return (obj.has(key) && !obj.get(key).isJsonNull()) ? obj.get(key).getAsString() : defaultValue;
    }

    private void sendSuccess(HttpServletResponse resp, String message, String target) throws IOException {
        JsonObject result = new JsonObject();
        result.addProperty("success", true);
        result.addProperty("message", message);
        result.addProperty("target_device", target);
        result.addProperty("timestamp", java.time.OffsetDateTime.now().toString());
        resp.setContentType("application/json;charset=UTF-8");
        resp.getWriter().write(JsonUtil.toJson(result));
    }

    private void sendError(HttpServletResponse resp, int code, String message) throws IOException {
        JsonObject result = new JsonObject();
        result.addProperty("success", false);
        result.addProperty("error", message);
        resp.setStatus(code);
        resp.setContentType("application/json;charset=UTF-8");
        resp.getWriter().write(JsonUtil.toJson(result));
    }
}

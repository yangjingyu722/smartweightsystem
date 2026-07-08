package com.smartretail.controller;

import com.smartretail.model.DashboardStats;
import com.smartretail.service.DashboardService;
import com.smartretail.service.AlarmService;
import com.smartretail.service.OrderService;
import com.smartretail.service.MqttSyncService;
import com.smartretail.util.JsonUtil;
import com.smartretail.util.ThymeleafUtil;

import javax.servlet.ServletException;
import javax.servlet.http.*;
import java.io.IOException;
import java.text.SimpleDateFormat;
import java.util.*;

public class DashboardServlet extends HttpServlet {
    private final DashboardService dashboardService = new DashboardService();
    private final AlarmService alarmService = new AlarmService();
    private final OrderService orderService = new OrderService();

    @Override
    protected void doGet(HttpServletRequest req, HttpServletResponse resp) throws ServletException, IOException {
        String path = req.getRequestURI();

        try {
            if (path.endsWith("/api/dashboard/stats")) {
                handleStatsApi(req, resp);
            } else if (path.endsWith("/api/dashboard/recent")) {
                handleRecentApi(req, resp);
            } else if (path.endsWith("/api/mqtt/status")) {
                handleMqttStatus(req, resp);
            } else {
                handleDashboardPage(req, resp);
            }
        } catch (Exception e) {
            throw new ServletException(e);
        }
    }

    @Override
    protected void doPost(HttpServletRequest req, HttpServletResponse resp) throws ServletException, IOException {
        String path = req.getRequestURI();

        try {
            if (path.endsWith("/api/dashboard/sync")) {
                handleSyncRequest(req, resp);
            }
        } catch (Exception e) {
            throw new ServletException(e);
        }
    }

    private void handleDashboardPage(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        DashboardStats stats = dashboardService.getStats();
        List<Map<String, Object>> recentAlarms = alarmService.getRecentAlarms(5);
        List<Map<String, Object>> recentOrders = orderService.getRecentOrders(5);

        // 设备在线状态
        MqttSyncService mqttService = MqttSyncService.getInstance();
        int onlineDevices = mqttService.getOnlineDeviceCount();
        boolean mqttConnected = mqttService.isConnected();
        Map<String, MqttSyncService.DeviceStatus> deviceStatusMap = mqttService.getDeviceStatusMap();

        ThymeleafUtil.process("dashboard/index", req, resp, ctx -> {
            ctx.setVariable("stats", stats);
            ctx.setVariable("recentAlarms", recentAlarms);
            ctx.setVariable("recentOrders", recentOrders);
            ctx.setVariable("onlineDevices", onlineDevices);
            ctx.setVariable("mqttConnected", mqttConnected);
            ctx.setVariable("deviceStatusMap", deviceStatusMap);
            ctx.setVariable("currentPage", "dashboard");
        });
    }

    private void handleStatsApi(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        DashboardStats stats = dashboardService.getStats();
        resp.setContentType("application/json;charset=UTF-8");
        resp.getWriter().write(JsonUtil.toJson(stats));
    }

    /**
     * GET /api/dashboard/recent — 返回最近订单和最近告警的 JSON，供前端 AJAX 刷新
     */
    private void handleRecentApi(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        List<Map<String, Object>> recentOrders = orderService.getRecentOrders(5);
        List<Map<String, Object>> recentAlarms = alarmService.getRecentAlarms(5);
        DashboardStats stats = dashboardService.getStats();

        SimpleDateFormat fmt = new SimpleDateFormat("MM-dd HH:mm");

        StringBuilder json = new StringBuilder();
        json.append("{");

        // 统计数据
        json.append("\"stats\":{");
        json.append("\"todaySales\":").append(stats.getTodaySales());
        json.append(",\"todayOrders\":").append(stats.getTodayOrders());
        json.append(",\"todayAlarms\":").append(stats.getTodayAlarms());
        int alarmSum = 0;
        if (stats.getAlarmTypes() != null) {
            for (Integer v : stats.getAlarmTypes().values()) alarmSum += v;
        }
        json.append(",\"activeAlarms\":").append(alarmSum);
        json.append("}");

        // 最近订单
        json.append(",\"recentOrders\":[");
        for (int i = 0; i < recentOrders.size(); i++) {
            Map<String, Object> o = recentOrders.get(i);
            if (i > 0) json.append(",");
            json.append("{");
            json.append("\"order_no\":\"").append(escapeJson(String.valueOf(o.get("order_no")))).append("\"");
            json.append(",\"goods_name\":\"").append(escapeJson(String.valueOf(o.get("goods_name")))).append("\"");
            json.append(",\"total_amount\":").append(o.get("total_amount"));
            json.append(",\"checkout_status\":").append(o.get("checkout_status"));
            String timeStr = "";
            Object createdAt = o.get("created_at");
            if (createdAt instanceof java.util.Date) {
                timeStr = fmt.format((java.util.Date) createdAt);
            } else if (createdAt != null) {
                timeStr = String.valueOf(createdAt);
            }
            json.append(",\"created_at\":\"").append(escapeJson(timeStr)).append("\"");
            json.append("}");
        }
        json.append("]");

        // 最近告警
        json.append(",\"recentAlarms\":[");
        for (int i = 0; i < recentAlarms.size(); i++) {
            Map<String, Object> a = recentAlarms.get(i);
            if (i > 0) json.append(",");
            json.append("{");
            json.append("\"alarm_type\":\"").append(escapeJson(String.valueOf(a.get("alarm_type")))).append("\"");
            json.append(",\"risk_score\":").append(a.get("risk_score"));
            String desc = String.valueOf(a.get("description"));
            if (desc.length() > 20) desc = desc.substring(0, 20) + "...";
            json.append(",\"description\":\"").append(escapeJson(desc)).append("\"");
            json.append(",\"status\":").append(a.get("status"));
            String aTimeStr = "";
            Object aCreatedAt = a.get("created_at");
            if (aCreatedAt instanceof java.util.Date) {
                aTimeStr = fmt.format((java.util.Date) aCreatedAt);
            } else if (aCreatedAt != null) {
                aTimeStr = String.valueOf(aCreatedAt);
            }
            json.append(",\"created_at\":\"").append(escapeJson(aTimeStr)).append("\"");
            json.append("}");
        }
        json.append("]");

        json.append("}");

        resp.setContentType("application/json;charset=UTF-8");
        resp.setHeader("Cache-Control", "no-cache, no-store, must-revalidate");
        resp.getWriter().write(json.toString());
    }

    private void handleMqttStatus(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        MqttSyncService mqttService = MqttSyncService.getInstance();
        boolean connected = mqttService.isConnected();
        int onlineDevices = mqttService.getOnlineDeviceCount();
        Map<String, MqttSyncService.DeviceStatus> deviceMap = mqttService.getDeviceStatusMap();

        StringBuilder json = new StringBuilder();
        json.append("{\"connected\":").append(connected);
        json.append(",\"onlineDevices\":").append(onlineDevices);
        json.append(",\"devices\":[");
        boolean first = true;
        for (Map.Entry<String, MqttSyncService.DeviceStatus> entry : deviceMap.entrySet()) {
            MqttSyncService.DeviceStatus s = entry.getValue();
            if (!first) json.append(",");
            first = false;
            json.append("{\"deviceId\":\"").append(escapeJson(s.deviceId)).append("\"");
            json.append(",\"online\":").append(s.online);
            json.append(",\"currentWeight\":").append(s.currentWeight);
            json.append(",\"currentDistance\":").append(s.currentDistance);
            json.append(",\"sensorConnected\":").append(s.sensorConnected);
            json.append(",\"visionConnected\":").append(s.visionConnected);
            json.append(",\"antifraudConnected\":").append(s.antifraudConnected);
            json.append(",\"dbConnected\":").append(s.dbConnected);
            json.append(",\"ipAddress\":\"").append(escapeJson(s.ipAddress)).append("\"");
            json.append(",\"firmwareVersion\":\"").append(escapeJson(s.firmwareVersion)).append("\"");
            json.append(",\"todayOrders\":").append(s.todayOrders);
            json.append(",\"todaySales\":").append(s.todaySales);
            json.append("}");
        }
        json.append("]}");

        resp.setContentType("application/json;charset=UTF-8");
        resp.getWriter().write(json.toString());
    }

    private String escapeJson(String s) {
        if (s == null) return "";
        return s.replace("\\", "\\\\").replace("\"", "\\\"");
    }

    private void handleSyncRequest(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        MqttSyncService mqttService = MqttSyncService.getInstance();
        boolean mqttOk = mqttService.isRunning() && mqttService.isConnected();

        if (mqttOk) {
            mqttService.sendSyncRequest("all");
            resp.setContentType("application/json;charset=UTF-8");
            resp.getWriter().write("{\"success\":true,\"message\":\"同步请求已发送到所有在线终端\"}");
        } else {
            resp.setContentType("application/json;charset=UTF-8");
            resp.getWriter().write("{\"success\":false,\"message\":\"MQTT未连接\"}");
        }
    }
}

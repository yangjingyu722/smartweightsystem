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
            } else if (path.endsWith("/api/mqtt/status")) {
                handleMqttStatus(req, resp);
            } else {
                handleDashboardPage(req, resp);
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

        ThymeleafUtil.process("dashboard/index", req, resp, ctx -> {
            ctx.setVariable("stats", stats);
            ctx.setVariable("recentAlarms", recentAlarms);
            ctx.setVariable("recentOrders", recentOrders);
            ctx.setVariable("onlineDevices", onlineDevices);
            ctx.setVariable("mqttConnected", mqttConnected);
            ctx.setVariable("currentPage", "dashboard");
        });
    }

    private void handleStatsApi(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        DashboardStats stats = dashboardService.getStats();
        resp.setContentType("application/json;charset=UTF-8");
        resp.getWriter().write(JsonUtil.toJson(stats));
    }

    private void handleMqttStatus(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        MqttSyncService mqttService = MqttSyncService.getInstance();
        boolean connected = mqttService.isConnected();
        int onlineDevices = mqttService.getOnlineDeviceCount();

        resp.setContentType("application/json;charset=UTF-8");
        resp.getWriter().write("{\"connected\":" + connected + ",\"onlineDevices\":" + onlineDevices + "}");
    }
}

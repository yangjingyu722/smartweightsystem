package com.smartretail.controller;

import com.smartretail.service.AlarmService;
import com.smartretail.service.MqttSyncService;
import com.smartretail.util.JsonUtil;
import com.smartretail.util.ThymeleafUtil;

import javax.servlet.ServletException;
import javax.servlet.http.*;
import java.io.IOException;
import java.util.*;

public class AlarmServlet extends HttpServlet {
    private final AlarmService alarmService = new AlarmService();

    @Override
    protected void doGet(HttpServletRequest req, HttpServletResponse resp) throws ServletException, IOException {
        String path = req.getRequestURI();

        try {
            if (path.endsWith("/data") || path.endsWith("/data/")) {
                handleDataApi(req, resp);
            } else {
                handleAnalysisPage(req, resp);
            }
        } catch (Exception e) {
            throw new ServletException(e);
        }
    }

    @Override
    protected void doPost(HttpServletRequest req, HttpServletResponse resp) throws ServletException, IOException {
        String path = req.getRequestURI();

        try {
            if (path.contains("/handle")) {
                handleAlarmAction(req, resp);
            }
        } catch (Exception e) {
            throw new ServletException(e);
        }
    }

    private void handleAnalysisPage(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        Map<String, Object> stats = alarmService.getAlarmStats();
        List<Map<String, Object>> recentAlarms = alarmService.getRecentAlarms(20);
        Map<String, Object> wvdmrScores = alarmService.getLatestWvdmrScores();

        ThymeleafUtil.process("alarms/analysis", req, resp, ctx -> {
            ctx.setVariable("stats", stats);
            ctx.setVariable("alarms", recentAlarms);
            ctx.setVariable("wvdmrScores", wvdmrScores);
            ctx.setVariable("navPage", "alarms");
        });
    }

    private void handleDataApi(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        Map<String, Object> stats = alarmService.getAlarmStats();
        resp.setContentType("application/json;charset=UTF-8");
        resp.getWriter().write(JsonUtil.toJson(stats));
    }

    private void handleAlarmAction(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        int alarmId = Integer.parseInt(req.getParameter("alarmId"));
        int status = Integer.parseInt(req.getParameter("status"));

        boolean success = alarmService.handleAlarm(alarmId, status);

        // 同步告警状态到 Qt 终端
        if (success) {
            try {
                MqttSyncService mqttSync = MqttSyncService.getInstance();
                if (mqttSync.isRunning()) {
                    mqttSync.sendAlarmStatusSync("all", alarmId, status);
                }
            } catch (Exception e) {
                System.out.println("[AlarmServlet] 告警状态MQTT同步失败: " + e.getMessage());
            }
        }

        // 记录操作日志
        HttpSession session = req.getSession(false);
        if (session != null) {
            Integer userId = (Integer) session.getAttribute("userId");
            String username = (String) session.getAttribute("username");
            if (userId != null) {
                String action = status == 1 ? "处理告警" : "忽略告警";
                try {
                    new com.smartretail.service.UserService().recordOperation(
                            userId, username, "handle", "alarm",
                            action + " ID:" + alarmId, req.getRemoteAddr());
                } catch (Exception ignored) {}
            }
        }

        resp.setContentType("application/json;charset=UTF-8");
        resp.getWriter().write("{\"success\":" + success + "}");
    }
}

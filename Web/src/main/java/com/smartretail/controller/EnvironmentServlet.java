package com.smartretail.controller;

import com.smartretail.service.EnvironmentService;
import com.smartretail.util.JsonUtil;
import com.smartretail.util.ThymeleafUtil;

import javax.servlet.ServletException;
import javax.servlet.http.*;
import java.io.IOException;
import java.util.*;

public class EnvironmentServlet extends HttpServlet {
    private final EnvironmentService envService = new EnvironmentService();

    @Override
    protected void doGet(HttpServletRequest req, HttpServletResponse resp) throws ServletException, IOException {
        String path = req.getRequestURI();

        try {
            if (path.endsWith("/data") || path.endsWith("/data/")) {
                handleDataApi(req, resp);
            } else {
                handleMonitorPage(req, resp);
            }
        } catch (Exception e) {
            throw new ServletException(e);
        }
    }

    private void handleMonitorPage(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        Map<String, Object> latest = envService.getLatest();
        List<Map<String, Object>> todayData = envService.getTodayData();

        ThymeleafUtil.process("environment/monitor", req, resp, ctx -> {
            ctx.setVariable("latest", latest);
            ctx.setVariable("todayData", todayData);
            ctx.setVariable("navPage", "environment");
        });
    }

    private void handleDataApi(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        String type = req.getParameter("type");
        List<Map<String, Object>> data;

        if ("today".equals(type)) {
            data = envService.getTodayData();
        } else {
            int hours = 24;
            try { hours = Integer.parseInt(req.getParameter("hours")); } catch (Exception ignored) {}
            data = envService.getRecentData(hours);
        }

        resp.setContentType("application/json;charset=UTF-8");
        resp.getWriter().write(JsonUtil.toJson(data));
    }
}

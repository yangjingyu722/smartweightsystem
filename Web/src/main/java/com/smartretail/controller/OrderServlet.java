package com.smartretail.controller;

import com.smartretail.service.OrderService;
import com.smartretail.util.JsonUtil;
import com.smartretail.util.ThymeleafUtil;

import javax.servlet.ServletException;
import javax.servlet.http.*;
import java.io.IOException;
import java.util.*;

public class OrderServlet extends HttpServlet {
    private final OrderService orderService = new OrderService();

    @Override
    protected void doGet(HttpServletRequest req, HttpServletResponse resp) throws ServletException, IOException {
        String path = req.getRequestURI();

        try {
            if (path.contains("/api/orders/trend")) {
                handleTrendApi(req, resp);
            } else if (path.contains("/detail")) {
                handleDetail(req, resp);
            } else if (path.contains("/export")) {
                handleExport(req, resp);
            } else {
                handleList(req, resp);
            }
        } catch (Exception e) {
            throw new ServletException(e);
        }
    }

    private void handleList(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        int page = getIntParam(req, "page", 1);
        int pageSize = getIntParam(req, "pageSize", 10);
        String keyword = req.getParameter("keyword");
        String status = req.getParameter("status");

        List<Map<String, Object>> orders = orderService.getOrders(page, pageSize, keyword, status);
        int totalCount = orderService.getOrderCount(keyword, status);
        int totalPages = (int) Math.ceil((double) totalCount / pageSize);

        ThymeleafUtil.process("orders/list", req, resp, ctx -> {
            ctx.setVariable("orders", orders);
            ctx.setVariable("currentPage", page);
            ctx.setVariable("totalPages", totalPages);
            ctx.setVariable("totalCount", totalCount);
            ctx.setVariable("pageSize", pageSize);
            ctx.setVariable("keyword", keyword != null ? keyword : "");
            ctx.setVariable("status", status != null ? status : "");
            ctx.setVariable("navPage", "orders");
        });
    }

    private void handleDetail(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        int id = getIntParam(req, "id", 0);
        resp.setContentType("application/json;charset=UTF-8");
        try {
            Map<String, Object> order = orderService.getOrderById(id);
            if (order == null) {
                resp.getWriter().write("{}");
            } else {
                resp.getWriter().write(JsonUtil.toJson(order));
            }
        } catch (Exception e) {
            System.out.println("[OrderServlet] handleDetail 异常: " + e.getMessage());
            e.printStackTrace();
            resp.setStatus(500);
            resp.getWriter().write("{\"error\":\"" + e.getMessage().replace("\"", "'") + "\"}");
        }
    }

    private void handleTrendApi(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        // 近7天每日营业额和订单数
        List<Map<String, Object>> trend = com.smartretail.dao.DBUtil.queryList(
                "SELECT DATE(created_at) AS d, " +
                "COALESCE(SUM(total_amount), 0) AS sales, " +
                "COUNT(*) AS orders " +
                "FROM orders WHERE checkout_status = 1 " +
                "AND created_at >= DATE_SUB(CURDATE(), INTERVAL 7 DAY) " +
                "GROUP BY DATE(created_at) ORDER BY d");
        resp.setContentType("application/json;charset=UTF-8");
        resp.getWriter().write(JsonUtil.toJson(trend));
    }

    private void handleExport(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        String date = req.getParameter("date");
        if (date == null || date.isEmpty()) {
            date = new java.text.SimpleDateFormat("yyyy-MM-dd").format(new java.util.Date());
        }

        List<Map<String, Object>> orders = com.smartretail.dao.DBUtil.queryList(
                "SELECT order_no, goods_name, weight, unit_price, total_amount, " +
                "CASE checkout_status WHEN 1 THEN '已结算' WHEN 2 THEN '已退款' ELSE '未结算' END AS status, " +
                "payment_method, created_at " +
                "FROM orders WHERE DATE(created_at) = ? ORDER BY created_at", date);

        resp.setContentType("text/csv;charset=UTF-8");
        resp.setHeader("Content-Disposition", "attachment; filename=orders_" + date + ".csv");
        resp.getWriter().write("﻿"); // BOM for Excel
        resp.getWriter().write("订单编号,商品名称,重量(kg),单价(元/kg),总价(元),状态,支付方式,时间\n");
        for (Map<String, Object> o : orders) {
            resp.getWriter().write(String.format("%s,%s,%s,%s,%s,%s,%s,%s\n",
                    o.get("order_no"), o.get("goods_name"), o.get("weight"),
                    o.get("unit_price"), o.get("total_amount"), o.get("status"),
                    o.get("payment_method"), o.get("created_at")));
        }

        // 记录操作日志
        HttpSession session = req.getSession(false);
        if (session != null) {
            Integer userId = (Integer) session.getAttribute("userId");
            String username = (String) session.getAttribute("username");
            if (userId != null) {
                try {
                    new com.smartretail.service.UserService().recordOperation(
                            userId, username, "export", "orders", "导出订单数据：" + date, req.getRemoteAddr());
                } catch (Exception ignored) {}
            }
        }
    }

    private int getIntParam(HttpServletRequest req, String name, int defaultValue) {
        String val = req.getParameter(name);
        if (val != null && !val.isEmpty()) {
            try { return Integer.parseInt(val); } catch (NumberFormatException e) { /* ignore */ }
        }
        return defaultValue;
    }
}

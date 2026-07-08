package com.smartretail.controller;

import com.smartretail.service.GoodsService;
import com.smartretail.service.MqttSyncService;
import com.smartretail.service.UserService;
import com.smartretail.util.JsonUtil;
import com.smartretail.util.ThymeleafUtil;

import javax.servlet.ServletException;
import javax.servlet.http.*;
import java.io.IOException;
import java.util.*;

public class GoodsServlet extends HttpServlet {
    private final GoodsService goodsService = new GoodsService();
    private final UserService userService = new UserService();
    private final MqttSyncService mqttSync = MqttSyncService.getInstance();

    @Override
    protected void doGet(HttpServletRequest req, HttpServletResponse resp) throws ServletException, IOException {
        String path = req.getRequestURI();

        try {
            if (path.contains("/api/goods")) {
                handleApi(req, resp);
            } else {
                handleListPage(req, resp);
            }
        } catch (Exception e) {
            throw new ServletException(e);
        }
    }

    @Override
    protected void doPost(HttpServletRequest req, HttpServletResponse resp) throws ServletException, IOException {
        String path = req.getRequestURI();

        try {
            if (path.contains("/add")) {
                handleAdd(req, resp);
            } else if (path.contains("/edit")) {
                handleEdit(req, resp);
            } else if (path.contains("/delete")) {
                handleDelete(req, resp);
            }
        } catch (Exception e) {
            throw new ServletException(e);
        }
    }

    private void handleListPage(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        String keyword = req.getParameter("keyword");
        List<Map<String, Object>> goodsList = goodsService.getAllGoods(keyword);

        ThymeleafUtil.process("goods/list", req, resp, ctx -> {
            ctx.setVariable("goodsList", goodsList);
            ctx.setVariable("keyword", keyword != null ? keyword : "");
            ctx.setVariable("navPage", "goods");
        });
    }

    private void handleApi(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        String keyword = req.getParameter("keyword");
        List<Map<String, Object>> goodsList = goodsService.getAllGoods(keyword);
        resp.setContentType("application/json;charset=UTF-8");
        resp.getWriter().write(JsonUtil.toJson(goodsList));
    }

    private void handleAdd(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        String name = req.getParameter("name");
        double price = Double.parseDouble(req.getParameter("price"));
        String category = req.getParameter("category");
        String unit = req.getParameter("unit");
        String barcode = req.getParameter("barcode");

        int id = goodsService.addGoods(name, price, category, unit, barcode);

        // 记录操作日志
        logOperation(req, "add", "goods", "新增商品：" + name + "，单价" + price + "元/" + unit);

        // 通过 MQTT 同步到 Qt 终端
        if (id > 0) {
            mqttSync.sendGoodsSyncCommand("all", "add", id, name, price, category, unit, barcode);
        }

        resp.setContentType("application/json;charset=UTF-8");
        resp.getWriter().write("{\"success\":" + (id > 0) + ",\"id\":" + id + "}");
    }

    private void handleEdit(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        int id = Integer.parseInt(req.getParameter("id"));
        String name = req.getParameter("name");
        double price = Double.parseDouble(req.getParameter("price"));
        String category = req.getParameter("category");
        String unit = req.getParameter("unit");
        String barcode = req.getParameter("barcode");

        boolean success = goodsService.updateGoods(id, name, price, category, unit, barcode);

        logOperation(req, "edit", "goods", "修改商品 ID:" + id + " " + name);

        // 通过 MQTT 同步到 Qt 终端
        if (success) {
            mqttSync.sendGoodsSyncCommand("all", "modify", id, name, price, category, unit, barcode);
        }

        resp.setContentType("application/json;charset=UTF-8");
        resp.getWriter().write("{\"success\":" + success + "}");
    }

    private void handleDelete(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        int id = Integer.parseInt(req.getParameter("id"));
        Map<String, Object> goods = goodsService.getGoodsById(id);
        String goodsName = goods != null ? (String) goods.get("name") : "ID:" + id;

        boolean success = goodsService.deleteGoods(id);

        logOperation(req, "delete", "goods", "下架商品：" + goodsName);

        // 通过 MQTT 同步到 Qt 终端
        if (success) {
            mqttSync.sendGoodsSyncCommand("all", "delete", id, "", 0, "", "", "");
        }

        resp.setContentType("application/json;charset=UTF-8");
        resp.getWriter().write("{\"success\":" + success + "}");
    }

    private void logOperation(HttpServletRequest req, String action, String target, String detail) {
        HttpSession session = req.getSession(false);
        if (session != null) {
            Integer userId = (Integer) session.getAttribute("userId");
            String username = (String) session.getAttribute("username");
            if (userId != null) {
                try {
                    userService.recordOperation(userId, username, action, target, detail, req.getRemoteAddr());
                } catch (Exception ignored) {}
            }
        }
    }
}

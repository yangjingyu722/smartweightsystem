package com.smartretail.controller;

import com.smartretail.service.UserService;
import com.smartretail.util.JsonUtil;
import com.smartretail.util.ThymeleafUtil;

import javax.servlet.ServletException;
import javax.servlet.http.*;
import java.io.IOException;
import java.util.*;

public class UserServlet extends HttpServlet {
    private final UserService userService = new UserService();

    @Override
    protected void doGet(HttpServletRequest req, HttpServletResponse resp) throws ServletException, IOException {
        String path = req.getRequestURI();

        try {
            if (path.contains("/logs")) {
                handleLogsPage(req, resp);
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
            } else if (path.contains("/resetPassword")) {
                handleResetPassword(req, resp);
            }
        } catch (Exception e) {
            throw new ServletException(e);
        }
    }

    private void handleListPage(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        List<Map<String, Object>> users = userService.getAllUsers();

        ThymeleafUtil.process("users/list", req, resp, ctx -> {
            ctx.setVariable("users", users);
            ctx.setVariable("navPage", "users");
        });
    }

    private void handleLogsPage(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        List<Map<String, Object>> loginLogs = userService.getLoginLogs(50);

        ThymeleafUtil.process("users/logs", req, resp, ctx -> {
            ctx.setVariable("loginLogs", loginLogs);
            ctx.setVariable("navPage", "users");
        });
    }

    private void handleAdd(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        String username = req.getParameter("username");
        String password = req.getParameter("password");
        String realName = req.getParameter("realName");
        String role = req.getParameter("role");
        String phone = req.getParameter("phone");

        boolean success = userService.addUser(username, password, realName, role, phone);

        logOperation(req, "add", "user", "新增用户：" + username + " (" + realName + ")");

        resp.setContentType("application/json;charset=UTF-8");
        resp.getWriter().write("{\"success\":" + success + "}");
    }

    private void handleEdit(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        int id = Integer.parseInt(req.getParameter("id"));
        String realName = req.getParameter("realName");
        String role = req.getParameter("role");
        String phone = req.getParameter("phone");
        int status = Integer.parseInt(req.getParameter("status"));

        boolean success = userService.updateUser(id, realName, role, phone, status);

        logOperation(req, "edit", "user", "修改用户 ID:" + id + " " + realName);

        resp.setContentType("application/json;charset=UTF-8");
        resp.getWriter().write("{\"success\":" + success + "}");
    }

    private void handleResetPassword(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        int id = Integer.parseInt(req.getParameter("id"));
        String newPassword = req.getParameter("newPassword");

        boolean success = userService.resetPassword(id, newPassword);

        logOperation(req, "resetPassword", "user", "重置密码 用户ID:" + id);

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

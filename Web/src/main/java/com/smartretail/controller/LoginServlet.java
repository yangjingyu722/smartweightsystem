package com.smartretail.controller;

import com.smartretail.service.UserService;
import com.smartretail.util.ThymeleafUtil;

import javax.servlet.ServletException;
import javax.servlet.http.*;
import java.io.IOException;
import java.util.Map;

public class LoginServlet extends HttpServlet {
    private final UserService userService = new UserService();

    @Override
    protected void doGet(HttpServletRequest req, HttpServletResponse resp) throws ServletException, IOException {
        String path = req.getRequestURI();
        if (path.endsWith("/logout")) {
            HttpSession session = req.getSession(false);
            if (session != null) {
                Integer userId = (Integer) session.getAttribute("userId");
                String username = (String) session.getAttribute("username");
                if (userId != null) {
                    try { userService.recordLogin(userId, username, req.getRemoteAddr(), true); } catch (Exception ignored) {}
                }
                session.invalidate();
            }
            resp.sendRedirect(req.getContextPath() + "/login");
            return;
        }
        // 已登录则跳转到dashboard
        HttpSession session = req.getSession(false);
        if (session != null && session.getAttribute("userId") != null) {
            resp.sendRedirect(req.getContextPath() + "/dashboard");
            return;
        }
        try {
            ThymeleafUtil.process("login/login", req, resp, ctx -> {
                ctx.setVariable("error", req.getParameter("error"));
            });
        } catch (Exception e) {
            throw new ServletException(e);
        }
    }

    @Override
    protected void doPost(HttpServletRequest req, HttpServletResponse resp) throws ServletException, IOException {
        String username = req.getParameter("username");
        String password = req.getParameter("password");

        try {
            Map<String, Object> user = userService.authenticate(username, password);
            if (user != null) {
                HttpSession session = req.getSession(true);
                session.setAttribute("userId", ((Number) user.get("id")).intValue());
                session.setAttribute("username", user.get("username"));
                session.setAttribute("realName", user.get("real_name"));
                session.setAttribute("role", user.get("role"));

                userService.recordLogin(((Number) user.get("id")).intValue(), username, req.getRemoteAddr(), true);
                userService.updateLastLogin(((Number) user.get("id")).intValue());

                resp.sendRedirect(req.getContextPath() + "/dashboard");
            } else {
                userService.recordLogin(0, username, req.getRemoteAddr(), false);
                resp.sendRedirect(req.getContextPath() + "/login?error=1");
            }
        } catch (Exception e) {
            throw new ServletException(e);
        }
    }
}

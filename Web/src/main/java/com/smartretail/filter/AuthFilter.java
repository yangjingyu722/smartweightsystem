package com.smartretail.filter;

import javax.servlet.*;
import javax.servlet.annotation.WebFilter;
import javax.servlet.http.HttpServletRequest;
import javax.servlet.http.HttpServletResponse;
import javax.servlet.http.HttpSession;
import java.io.IOException;

public class AuthFilter implements Filter {

    @Override
    public void init(FilterConfig filterConfig) throws ServletException {}

    @Override
    public void doFilter(ServletRequest req, ServletResponse resp, FilterChain chain)
            throws IOException, ServletException {
        HttpServletRequest request = (HttpServletRequest) req;
        HttpServletResponse response = (HttpServletResponse) resp;
        String path = request.getRequestURI();
        String contextPath = request.getContextPath();

        // 放行登录页、静态资源、API
        if (path.equals(contextPath + "/login")
                || path.equals(contextPath + "/")
                || path.contains("/static/")
                || path.contains("/css/")
                || path.contains("/js/")
                || path.contains("/images/")
                || path.contains("/api/")
                || path.endsWith("/alarms/data")
                || path.endsWith(".ico")) {
            chain.doFilter(req, resp);
            return;
        }

        // 检查登录状态
        HttpSession session = request.getSession(false);
        if (session != null && session.getAttribute("userId") != null) {
            chain.doFilter(req, resp);
        } else {
            response.sendRedirect(contextPath + "/login");
        }
    }

    @Override
    public void destroy() {}
}

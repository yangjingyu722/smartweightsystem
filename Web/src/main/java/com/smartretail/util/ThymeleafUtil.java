package com.smartretail.util;

import org.thymeleaf.TemplateEngine;
import org.thymeleaf.context.WebContext;
import org.thymeleaf.templatemode.TemplateMode;
import org.thymeleaf.templateresolver.ServletContextTemplateResolver;

import javax.servlet.ServletContext;
import javax.servlet.http.HttpServletRequest;
import javax.servlet.http.HttpServletResponse;

public class ThymeleafUtil {
    private static TemplateEngine engine;

    public static void init(ServletContext servletContext) {
        ServletContextTemplateResolver resolver = new ServletContextTemplateResolver(servletContext);
        // tomcat7:run: 模板在 target/classes/templates/ -> servlet context 根路径 templates/
        // WAR 部署: 模板在 WEB-INF/classes/templates/
        resolver.setPrefix("templates/");
        resolver.setSuffix(".html");
        resolver.setTemplateMode(TemplateMode.HTML);
        resolver.setCharacterEncoding("UTF-8");
        resolver.setCacheable(false);

        engine = new TemplateEngine();
        engine.setTemplateResolver(resolver);
        System.out.println("[SmartRetail] Thymeleaf 初始化完成, prefix=templates/");
    }

    public static void process(String templateName, HttpServletRequest request,
                               HttpServletResponse response) throws Exception {
        WebContext ctx = new WebContext(request, response, request.getServletContext(), request.getLocale());
        response.setContentType("text/html;charset=UTF-8");
        engine.process(templateName, ctx, response.getWriter());
    }

    public static void process(String templateName, HttpServletRequest request,
                               HttpServletResponse response,
                               java.util.function.Consumer<WebContext> customizer) throws Exception {
        WebContext ctx = new WebContext(request, response, request.getServletContext(), request.getLocale());
        customizer.accept(ctx);
        response.setContentType("text/html;charset=UTF-8");
        engine.process(templateName, ctx, response.getWriter());
    }
}

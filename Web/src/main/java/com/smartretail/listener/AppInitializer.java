package com.smartretail.listener;

import com.smartretail.service.MqttSyncService;
import com.smartretail.util.ThymeleafUtil;

import javax.servlet.ServletContextEvent;
import javax.servlet.ServletContextListener;

public class AppInitializer implements ServletContextListener {

    @Override
    public void contextInitialized(ServletContextEvent sce) {
        System.out.println("[SmartRetail] Web应用初始化...");
        ThymeleafUtil.init(sce.getServletContext());
        System.out.println("[SmartRetail] Thymeleaf模板引擎初始化完成");

        // 启动 MQTT 数据同步服务
        MqttSyncService.getInstance().start();
        System.out.println("[SmartRetail] MQTT同步服务已启动，等待终端数据上报...");
    }

    @Override
    public void contextDestroyed(ServletContextEvent sce) {
        System.out.println("[SmartRetail] 停止MQTT同步服务...");
        MqttSyncService.getInstance().stop();
        System.out.println("[SmartRetail] Web应用销毁");
    }
}

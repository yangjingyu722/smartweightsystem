package com.smartretail.util;

import java.io.InputStream;
import java.util.Properties;

/**
 * 配置文件加载工具
 * 优先读取 classpath 下的 smartretail.properties
 * 支持环境变量覆盖: MQTT_BROKER_HOST, MQTT_BROKER_PORT, DB_URL 等
 */
public class ConfigUtil {

    private static final Properties props = new Properties();
    private static boolean loaded = false;

    static {
        try (InputStream is = ConfigUtil.class.getClassLoader()
                .getResourceAsStream("smartretail.properties")) {
            if (is != null) {
                props.load(is);
                loaded = true;
                System.out.println("[ConfigUtil] 配置文件加载成功");
            } else {
                System.out.println("[ConfigUtil] 未找到配置文件，使用默认值");
            }
        } catch (Exception e) {
            System.out.println("[ConfigUtil] 配置文件加载失败: " + e.getMessage());
        }
    }

    /**
     * 获取配置值（支持环境变量覆盖）
     * 优先级: 环境变量 > 配置文件 > 默认值
     */
    public static String get(String key, String defaultValue) {
        // 1. 检查环境变量（将 key 中的 . 替换为 _ 并大写）
        String envKey = key.replace(".", "_").toUpperCase();
        String envValue = System.getenv(envKey);
        if (envValue != null && !envValue.isEmpty()) {
            return envValue;
        }

        // 2. 检查配置文件
        String propValue = props.getProperty(key);
        if (propValue != null && !propValue.isEmpty()) {
            return propValue;
        }

        // 3. 返回默认值
        return defaultValue;
    }

    public static int getInt(String key, int defaultValue) {
        String value = get(key, String.valueOf(defaultValue));
        try {
            return Integer.parseInt(value);
        } catch (NumberFormatException e) {
            return defaultValue;
        }
    }

    public static String getMqttBrokerHost() {
        return get("mqtt.broker.host", "broker-cn.emqx.io");
    }

    public static int getMqttBrokerPort() {
        return getInt("mqtt.broker.port", 1883);
    }

    public static String getMqttBrokerUrl() {
        return "tcp://" + getMqttBrokerHost() + ":" + getMqttBrokerPort();
    }

    public static String getDbUrl() {
        return get("db.url", "jdbc:mysql://127.0.0.1:3307/intelligent_weight_db?useSSL=false&serverTimezone=Asia/Shanghai&characterEncoding=UTF-8");
    }

    public static String getDbUser() {
        return get("db.user", "root");
    }

    public static String getDbPassword() {
        return get("db.password", "123456");
    }

    public static boolean isLoaded() {
        return loaded;
    }
}

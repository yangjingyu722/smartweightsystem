package com.smartretail.util;

/**
 * DeepSeek API 配置
 * 统一管理 Qt 端和 Web 端的 API 配置
 */
public class DeepSeekConfig {
    public static final String API_URL = "https://api.deepseek.com/v1/chat/completions";
    public static final String API_KEY = "sk-65cb4d85c5f444f1985e7ae2878316bc";
    public static final String MODEL = "deepseek-v4-flash";

    // API 请求超时设置
    public static final int CONNECT_TIMEOUT = 30000;  // 30秒
    public static final int READ_TIMEOUT = 60000;     // 60秒

    // 模型参数
    public static final double TEMPERATURE = 0.7;
    public static final int MAX_TOKENS = 2000;  // 推理模型需要更多 token
}

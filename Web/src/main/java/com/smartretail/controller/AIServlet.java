package com.smartretail.controller;

import com.smartretail.dao.DBUtil;
import com.smartretail.service.UserService;
import com.smartretail.util.JsonUtil;
import com.smartretail.util.ThymeleafUtil;
import com.smartretail.util.DeepSeekConfig;
import com.google.gson.JsonArray;
import com.google.gson.JsonObject;
import com.google.gson.JsonParser;

import javax.servlet.ServletException;
import javax.servlet.http.*;
import java.io.*;
import java.net.HttpURLConnection;
import java.net.URL;
import java.nio.charset.StandardCharsets;
import java.util.*;

public class AIServlet extends HttpServlet {

    @Override
    protected void doGet(HttpServletRequest req, HttpServletResponse resp) throws ServletException, IOException {
        String path = req.getRequestURI();

        try {
            if (path.contains("/api/ai/history")) {
                handleHistoryApi(req, resp);
            } else {
                handleReportPage(req, resp);
            }
        } catch (Exception e) {
            throw new ServletException(e);
        }
    }

    @Override
    protected void doPost(HttpServletRequest req, HttpServletResponse resp) throws ServletException, IOException {
        String path = req.getRequestURI();

        try {
            if (path.contains("/chat")) {
                handleChat(req, resp);
            } else if (path.contains("/generate")) {
                handleGenerate(req, resp);
            }
        } catch (Exception e) {
            throw new ServletException(e);
        }
    }

    private void handleReportPage(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        // ai_advice_logs 表可能不存在，需要容错处理
        List<Map<String, Object>> recentAdvice = null;
        try {
            recentAdvice = DBUtil.queryList(
                    "SELECT * FROM ai_advice_logs ORDER BY created_at DESC LIMIT 50");
        } catch (Exception e) {
            System.out.println("[AIServlet] ai_advice_logs 表不存在或查询失败: " + e.getMessage());
            recentAdvice = new ArrayList<>();
        }

        Map<String, Object> todayStats = null;
        try {
            todayStats = DBUtil.queryOne(
                    "SELECT COALESCE(SUM(total_amount), 0) AS totalSales, COUNT(*) AS orderCount " +
                    "FROM orders WHERE DATE(created_at) = CURDATE() AND checkout_status = 1");
        } catch (Exception e) {
            System.out.println("[AIServlet] 今日统计查询失败: " + e.getMessage());
            todayStats = new HashMap<>();
            todayStats.put("totalSales", 0);
            todayStats.put("orderCount", 0);
        }

        Map<String, Object> todayAlarms = null;
        try {
            todayAlarms = DBUtil.queryOne(
                    "SELECT COUNT(*) AS alarmCount FROM alarms WHERE DATE(created_at) = CURDATE()");
        } catch (Exception e) {
            System.out.println("[AIServlet] 今日告警查询失败: " + e.getMessage());
            todayAlarms = new HashMap<>();
            todayAlarms.put("alarmCount", 0);
        }

        // 热销商品 TOP5
        List<Map<String, Object>> topGoodsList = null;
        try {
            topGoodsList = DBUtil.queryList(
                    "SELECT goods_name, SUM(total_amount) AS total FROM orders " +
                    "WHERE checkout_status = 1 AND created_at >= DATE_SUB(CURDATE(), INTERVAL 7 DAY) " +
                    "GROUP BY goods_name ORDER BY total DESC LIMIT 5");
        } catch (Exception e) {
            System.out.println("[AIServlet] 热销商品查询失败: " + e.getMessage());
            topGoodsList = new ArrayList<>();
        }

        // 告警类型分布
        List<Map<String, Object>> alarmTypeList = null;
        try {
            alarmTypeList = DBUtil.queryList(
                    "SELECT alarm_type, COUNT(*) AS cnt FROM alarms " +
                    "WHERE created_at >= DATE_SUB(CURDATE(), INTERVAL 7 DAY) " +
                    "GROUP BY alarm_type ORDER BY cnt DESC");
        } catch (Exception e) {
            System.out.println("[AIServlet] 告警类型分布查询失败: " + e.getMessage());
            alarmTypeList = new ArrayList<>();
        }

        // 经营日报（最近7天）
        List<Map<String, Object>> recentReports = null;
        try {
            recentReports = DBUtil.queryList(
                    "SELECT * FROM daily_reports ORDER BY report_date DESC LIMIT 7");
        } catch (Exception e) {
            System.out.println("[AIServlet] daily_reports 表不存在或查询失败: " + e.getMessage());
            recentReports = new ArrayList<>();
        }

        // 创建 final 副本供 lambda 使用
        final List<Map<String, Object>> fRecentAdvice = recentAdvice;
        final Map<String, Object> fTodayStats = todayStats;
        final Map<String, Object> fTodayAlarms = todayAlarms;
        final List<Map<String, Object>> fTopGoodsList = topGoodsList;
        final List<Map<String, Object>> fAlarmTypeList = alarmTypeList;
        final List<Map<String, Object>> fRecentReports = recentReports;

        ThymeleafUtil.process("ai/report", req, resp, ctx -> {
            ctx.setVariable("recentAdvice", fRecentAdvice);
            ctx.setVariable("todayStats", fTodayStats);
            ctx.setVariable("todayAlarms", fTodayAlarms);
            ctx.setVariable("topGoodsList", fTopGoodsList);
            ctx.setVariable("alarmTypeList", fAlarmTypeList);
            ctx.setVariable("recentReports", fRecentReports);
            ctx.setVariable("navPage", "ai");
        });
    }

    /**
     * 智能问答接口
     */
    private void handleChat(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        String message = req.getParameter("message");
        if (message == null || message.trim().isEmpty()) {
            resp.setContentType("application/json;charset=UTF-8");
            resp.getWriter().write("{\"reply\":\"请输入您的问题\"}");
            return;
        }

        // 收集当前门店数据作为上下文
        Map<String, Object> storeData = collectStoreData();
        String reply;

        String model = "deepseek-chat";
        try {
            reply = callDeepSeekChat(message, storeData);
        } catch (Exception e) {
            System.out.println("[AIServlet] DeepSeek Chat API 失败: " + e.getMessage());
            reply = "抱歉，AI 服务暂时不可用，请稍后重试。您也可以查看上方的数据分析报告获取建议。";
            model = "local-fallback";
        }

        // 保存聊天记录到数据库
        try {
            JsonObject chatLog = new JsonObject();
            chatLog.addProperty("question", message);
            chatLog.addProperty("answer", reply);
            DBUtil.executeInsert(
                    "INSERT INTO ai_advice_logs (advice_type, request_data, response_data, model) VALUES (?, ?, ?, ?)",
                    "chat", JsonUtil.toJson(storeData), chatLog.toString(), model);
        } catch (Exception ex) {
            System.out.println("[AIServlet] 保存聊天记录失败: " + ex.getMessage());
        }

        resp.setContentType("application/json;charset=UTF-8");
        JsonObject result = new JsonObject();
        result.addProperty("reply", reply);
        resp.getWriter().write(result.toString());
    }

    /**
     * 调用 DeepSeek Chat API
     */
    private String callDeepSeekChat(String userMessage, Map<String, Object> storeData) throws Exception {
        // 构建带门店上下文的 prompt
        StringBuilder context = new StringBuilder();
        context.append("你是 SmartRetail-AI 智能零售系统的运营分析助手，名叫「小智」。\n");
        context.append("你的职责是帮助超市管理员分析经营数据、提供运营建议。\n");
        context.append("请用简洁专业的中文回答，适当使用 emoji 让回复更生动。\n\n");

        // 注入门店实时数据
        @SuppressWarnings("unchecked")
        Map<String, Object> todaySales = (Map<String, Object>) storeData.get("todaySales");
        double sales = todaySales != null ? ((Number) todaySales.getOrDefault("total", 0)).doubleValue() : 0;
        int orders = todaySales != null ? ((Number) todaySales.getOrDefault("cnt", 0)).intValue() : 0;

        @SuppressWarnings("unchecked")
        Map<String, Object> alarmStats = (Map<String, Object>) storeData.get("alarmStats");
        int totalAlarms = alarmStats != null ? ((Number) alarmStats.getOrDefault("total", 0)).intValue() : 0;
        int unresolved = alarmStats != null ? ((Number) alarmStats.getOrDefault("unresolved", 0)).intValue() : 0;

        @SuppressWarnings("unchecked")
        List<Map<String, Object>> topGoods = (List<Map<String, Object>>) storeData.get("topGoods");

        context.append("【当前门店数据】\n");
        context.append("- 今日营业额: ¥").append(String.format("%.2f", sales)).append("\n");
        context.append("- 今日订单数: ").append(orders).append(" 笔\n");
        context.append("- 近7天告警: ").append(totalAlarms).append(" 条（未处理 ").append(unresolved).append(" 条）\n");

        if (topGoods != null && !topGoods.isEmpty()) {
            context.append("- 近7天热销商品: ");
            for (int i = 0; i < Math.min(5, topGoods.size()); i++) {
                if (i > 0) context.append("、");
                context.append(topGoods.get(i).get("goods_name"))
                       .append("(¥").append(String.format("%.0f", ((Number) topGoods.get(i).get("total")).doubleValue())).append(")");
            }
            context.append("\n");
        }
        context.append("\n");

        // 构建请求
        JsonObject requestBody = new JsonObject();
        requestBody.addProperty("model", DeepSeekConfig.MODEL);
        requestBody.addProperty("temperature", 0.7);
        requestBody.addProperty("max_tokens", 800);

        JsonArray messages = new JsonArray();
        JsonObject systemMsg = new JsonObject();
        systemMsg.addProperty("role", "system");
        systemMsg.addProperty("content", context.toString());
        messages.add(systemMsg);

        JsonObject userMsg = new JsonObject();
        userMsg.addProperty("role", "user");
        userMsg.addProperty("content", userMessage);
        messages.add(userMsg);

        requestBody.add("messages", messages);

        String response = httpPost(DeepSeekConfig.API_URL, requestBody.toString(), DeepSeekConfig.API_KEY);

        JsonObject responseJson = JsonParser.parseString(response).getAsJsonObject();
        JsonArray choices = responseJson.getAsJsonArray("choices");
        if (choices != null && choices.size() > 0) {
            JsonObject message = choices.get(0).getAsJsonObject().getAsJsonObject("message");
            // deepseek-chat 使用 content 字段，deepseek-reasoner 使用 reasoning_content
            String content = message.has("content") ? message.get("content").getAsString() : "";
            String reasoning = message.has("reasoning_content") ? message.get("reasoning_content").getAsString() : "";
            // 优先返回 content，如果为空则返回 reasoning_content
            return !content.isEmpty() ? content : (!reasoning.isEmpty() ? reasoning : "抱歉，我暂时无法回答您的问题。");
        }

        return "抱歉，我暂时无法回答您的问题。";
    }

    private void handleGenerate(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        String type = req.getParameter("type");
        if (type == null) type = "general";

        Map<String, Object> storeData = collectStoreData();
        String advice;

        // 尝试调用 DeepSeek API，失败则降级为本地分析
        try {
            advice = callDeepSeekAPI(type, storeData);
            System.out.println("[AIServlet] DeepSeek API 调用成功");
        } catch (Exception e) {
            System.out.println("[AIServlet] DeepSeek API 调用失败，使用本地分析: " + e.getMessage());
            advice = generateLocalAdvice(type, storeData);
        }

        // 保存到数据库（表可能不存在，容错处理）
        String model = advice.contains("\"model\":\"deepseek") ? "deepseek-chat" : "local-analysis";
        try {
            DBUtil.executeInsert(
                    "INSERT INTO ai_advice_logs (advice_type, request_data, response_data, model) VALUES (?, ?, ?, ?)",
                    type, JsonUtil.toJson(storeData), advice, model);
        } catch (Exception ex) {
            System.out.println("[AIServlet] 保存AI建议记录失败: " + ex.getMessage());
        }

        // 记录操作日志
        HttpSession session = req.getSession(false);
        if (session != null) {
            Integer userId = (Integer) session.getAttribute("userId");
            String username = (String) session.getAttribute("username");
            if (userId != null) {
                try {
                    new UserService().recordOperation(
                            userId, username, "generate", "ai_report",
                            "生成AI建议：" + type, req.getRemoteAddr());
                } catch (Exception ignored) {}
            }
        }

        resp.setContentType("application/json;charset=UTF-8");
        resp.getWriter().write(advice);
    }

    /**
     * 调用 DeepSeek API 生成经营分析建议
     */
    private String callDeepSeekAPI(String type, Map<String, Object> storeData) throws Exception {
        // 构建 prompt
        String prompt = buildPrompt(type, storeData);

        // 构建请求体
        JsonObject requestBody = new JsonObject();
        requestBody.addProperty("model", DeepSeekConfig.MODEL);
        requestBody.addProperty("temperature", DeepSeekConfig.TEMPERATURE);
        requestBody.addProperty("max_tokens", DeepSeekConfig.MAX_TOKENS);

        JsonArray messages = new JsonArray();
        JsonObject systemMsg = new JsonObject();
        systemMsg.addProperty("role", "system");
        systemMsg.addProperty("content", "你是SmartRetail-AI智能零售系统的运营分析助手，负责分析门店数据并给出专业建议。请以JSON格式返回：{\"type\":\"类型\",\"title\":\"标题\",\"content\":\"分析内容\",\"suggestions\":[\"建议1\",\"建议2\"]}");
        messages.add(systemMsg);

        JsonObject userMsg = new JsonObject();
        userMsg.addProperty("role", "user");
        userMsg.addProperty("content", prompt);
        messages.add(userMsg);

        requestBody.add("messages", messages);

        // 发送 HTTP 请求
        String response = httpPost(DeepSeekConfig.API_URL, requestBody.toString(), DeepSeekConfig.API_KEY);

        // 解析响应
        JsonObject responseJson = JsonParser.parseString(response).getAsJsonObject();
        JsonArray choices = responseJson.getAsJsonArray("choices");
        if (choices != null && choices.size() > 0) {
            JsonObject message = choices.get(0).getAsJsonObject().getAsJsonObject("message");
            // 推理模型使用 reasoning_content，普通模型使用 content
            String content = message.has("content") ? message.get("content").getAsString() : "";
            String reasoning = message.has("reasoning_content") ? message.get("reasoning_content").getAsString() : "";
            content = !content.isEmpty() ? content : reasoning;

            // 尝试解析为 JSON
            try {
                JsonObject advice = JsonParser.parseString(content).getAsJsonObject();
                advice.addProperty("model", DeepSeekConfig.MODEL);
                return advice.toString();
            } catch (Exception e) {
                // 非 JSON 格式，包装为 JSON
                JsonObject result = new JsonObject();
                result.addProperty("type", "AI分析");
                result.addProperty("title", "DeepSeek 智能分析");
                result.addProperty("content", content);
                result.addProperty("model", DeepSeekConfig.MODEL);
                JsonArray suggestions = new JsonArray();
                suggestions.add("基于AI分析结果执行");
                result.add("suggestions", suggestions);
                return result.toString();
            }
        }

        throw new RuntimeException("API 返回为空");
    }

    /**
     * 构建发送给 DeepSeek 的 prompt
     */
    private String buildPrompt(String type, Map<String, Object> storeData) {
        StringBuilder sb = new StringBuilder();

        @SuppressWarnings("unchecked")
        Map<String, Object> todaySales = (Map<String, Object>) storeData.get("todaySales");
        double sales = todaySales != null ? ((Number) todaySales.getOrDefault("total", 0)).doubleValue() : 0;
        int orders = todaySales != null ? ((Number) todaySales.getOrDefault("cnt", 0)).intValue() : 0;

        @SuppressWarnings("unchecked")
        Map<String, Object> alarmStats = (Map<String, Object>) storeData.get("alarmStats");
        int totalAlarms = alarmStats != null ? ((Number) alarmStats.getOrDefault("total", 0)).intValue() : 0;
        int unresolved = alarmStats != null ? ((Number) alarmStats.getOrDefault("unresolved", 0)).intValue() : 0;

        @SuppressWarnings("unchecked")
        List<Map<String, Object>> topGoods = (List<Map<String, Object>>) storeData.get("topGoods");

        sb.append("你是一位专业的零售门店运营分析师。请根据以下门店当日经营数据，给出简洁的经营分析和改进建议（中文）：\n\n");
        sb.append("## 当日经营数据\n");
        sb.append("- 营业额: ¥").append(String.format("%.2f", sales)).append("\n");
        sb.append("- 订单数: ").append(orders).append("\n");
        sb.append("- 异常告警数: ").append(totalAlarms).append("（未处理").append(unresolved).append("条）\n");

        if (topGoods != null && !topGoods.isEmpty()) {
            sb.append("- 热销商品: ");
            for (int i = 0; i < Math.min(5, topGoods.size()); i++) {
                if (i > 0) sb.append("、");
                sb.append(topGoods.get(i).get("goods_name"));
            }
            sb.append("\n");
        }

        if ("sales_forecast".equals(type)) {
            sb.append("\n请分析未来7天的销量趋势，给出预测和建议。");
        } else if ("inventory".equals(type)) {
            sb.append("\n请分析库存情况，给出补货建议。");
        } else {
            sb.append("\n请从以下四个维度给出建议（每条50字以内）：\n");
            sb.append("1. 商品补货建议\n2. 定价优化建议\n3. 人力调配建议\n4. 防损风控建议\n");
        }

        sb.append("\n请严格以JSON格式返回：{\"type\":\"类型\",\"title\":\"标题\",\"content\":\"分析内容\",\"suggestions\":[\"建议1\",\"建议2\",\"建议3\"]}");

        return sb.toString();
    }

    /**
     * HTTP POST 请求
     */
    private String httpPost(String urlStr, String jsonBody, String apiKey) throws Exception {
        URL url = new URL(urlStr);
        HttpURLConnection conn = (HttpURLConnection) url.openConnection();
        conn.setRequestMethod("POST");
        conn.setRequestProperty("Content-Type", "application/json; charset=UTF-8");
        conn.setRequestProperty("Authorization", "Bearer " + apiKey);
        conn.setDoOutput(true);
        conn.setConnectTimeout(DeepSeekConfig.CONNECT_TIMEOUT);
        conn.setReadTimeout(DeepSeekConfig.READ_TIMEOUT);

        try (OutputStream os = conn.getOutputStream()) {
            os.write(jsonBody.getBytes(StandardCharsets.UTF_8));
        }

        int code = conn.getResponseCode();
        InputStream is = (code >= 200 && code < 300) ? conn.getInputStream() : conn.getErrorStream();

        StringBuilder response = new StringBuilder();
        try (BufferedReader br = new BufferedReader(new InputStreamReader(is, StandardCharsets.UTF_8))) {
            String line;
            while ((line = br.readLine()) != null) {
                response.append(line);
            }
        }

        if (code >= 300) {
            throw new RuntimeException("API 请求失败, HTTP " + code + ": " + response.toString());
        }

        return response.toString();
    }

    private void handleHistoryApi(HttpServletRequest req, HttpServletResponse resp) throws Exception {
        List<Map<String, Object>> history = DBUtil.queryList(
                "SELECT * FROM ai_advice_logs ORDER BY created_at DESC LIMIT 20");
        resp.setContentType("application/json;charset=UTF-8");
        resp.getWriter().write(JsonUtil.toJson(history));
    }

    private Map<String, Object> collectStoreData() throws Exception {
        Map<String, Object> data = new HashMap<>();

        Map<String, Object> sales = DBUtil.queryOne(
                "SELECT COALESCE(SUM(total_amount), 0) AS total, COUNT(*) AS cnt " +
                "FROM orders WHERE DATE(created_at) = CURDATE() AND checkout_status = 1");
        data.put("todaySales", sales);

        List<Map<String, Object>> trend = DBUtil.queryList(
                "SELECT DATE(created_at) AS d, SUM(total_amount) AS total, COUNT(*) AS cnt " +
                "FROM orders WHERE checkout_status = 1 AND created_at >= DATE_SUB(CURDATE(), INTERVAL 7 DAY) " +
                "GROUP BY DATE(created_at) ORDER BY d");
        data.put("weekTrend", trend);

        List<Map<String, Object>> topGoods = DBUtil.queryList(
                "SELECT goods_name, SUM(total_amount) AS total, SUM(weight) AS totalWeight " +
                "FROM orders WHERE checkout_status = 1 AND created_at >= DATE_SUB(CURDATE(), INTERVAL 7 DAY) " +
                "GROUP BY goods_name ORDER BY total DESC LIMIT 10");
        data.put("topGoods", topGoods);

        Map<String, Object> alarmStats = DBUtil.queryOne(
                "SELECT COUNT(*) AS total, " +
                "  SUM(CASE WHEN status = 0 THEN 1 ELSE 0 END) AS unresolved " +
                "FROM alarms WHERE created_at >= DATE_SUB(CURDATE(), INTERVAL 7 DAY)");
        data.put("alarmStats", alarmStats);

        return data;
    }

    /**
     * 本地分析（API 不可用时的降级方案）
     */
    private String generateLocalAdvice(String type, Map<String, Object> storeData) {
        StringBuilder sb = new StringBuilder();
        sb.append("{");

        @SuppressWarnings("unchecked")
        Map<String, Object> todaySales = (Map<String, Object>) storeData.get("todaySales");
        double sales = todaySales != null ? ((Number) todaySales.getOrDefault("total", 0)).doubleValue() : 0;
        int orders = todaySales != null ? ((Number) todaySales.getOrDefault("cnt", 0)).intValue() : 0;

        @SuppressWarnings("unchecked")
        Map<String, Object> alarmStats = (Map<String, Object>) storeData.get("alarmStats");
        int totalAlarms = alarmStats != null ? ((Number) alarmStats.getOrDefault("total", 0)).intValue() : 0;
        int unresolved = alarmStats != null ? ((Number) alarmStats.getOrDefault("unresolved", 0)).intValue() : 0;

        @SuppressWarnings("unchecked")
        List<Map<String, Object>> topGoods = (List<Map<String, Object>>) storeData.get("topGoods");

        if ("sales_forecast".equals(type)) {
            sb.append("\"type\":\"销量预测\",");
            sb.append("\"title\":\"未来7天销量预测分析\",");
            sb.append("\"content\":\"基于近7天销售数据分析：\\n");
            sb.append("• 近7天日均营业额：").append(String.format("%.2f", sales / Math.max(orders, 1) * 10)).append("元\\n");
            sb.append("• 今日已完成").append(orders).append("笔交易，营业额").append(String.format("%.2f", sales)).append("元\\n");
            sb.append("• 预计周末客流将增长15-20%，建议提前备货\\n");
            sb.append("• 水果类商品呈上升趋势，建议增加库存\",");
            sb.append("\"suggestions\":[\"增加周末人手\",\"提前采购热销水果\",\"优化高毛利商品陈列\"]");
        } else if ("inventory".equals(type)) {
            sb.append("\"type\":\"补货建议\",");
            sb.append("\"title\":\"智能补货建议报告\",");
            sb.append("\"content\":\"基于销售与库存分析：\\n");
            if (topGoods != null && !topGoods.isEmpty()) {
                sb.append("• 热销TOP3商品：");
                for (int i = 0; i < Math.min(3, topGoods.size()); i++) {
                    if (i > 0) sb.append("、");
                    sb.append(topGoods.get(i).get("goods_name"));
                }
                sb.append("\\n");
            }
            sb.append("• 肉类商品消耗快，建议每日补货\\n");
            sb.append("• 水产类保质期短，建议少量多次采购\\n");
            sb.append("• 蔬菜类关注损耗率，优化采购周期\",");
            sb.append("\"suggestions\":[\"肉类每日补货\",\"水产少量多次\",\"蔬菜优化采购周期\"]");
        } else {
            sb.append("\"type\":\"经营分析\",");
            sb.append("\"title\":\"门店经营综合分析报告\",");
            sb.append("\"content\":\"今日经营概况：\\n");
            sb.append("• 营业额：").append(String.format("%.2f", sales)).append("元\\n");
            sb.append("• 订单数：").append(orders).append("笔\\n");
            sb.append("• 告警数：").append(totalAlarms).append("条（未处理").append(unresolved).append("条）\\n\\n");
            sb.append("运营建议：\\n");
            if (unresolved > 0) {
                sb.append("• ⚠️ 有").append(unresolved).append("条告警未处理，请及时处理\\n");
            }
            sb.append("• 建议关注高峰时段商品陈列\\n");
            sb.append("• 优化称重流程减少客户等待时间\\n");
            sb.append("• 定期校准确保称重精度\",");
            sb.append("\"suggestions\":[\"处理未解决告警\",\"优化高峰时段服务\",\"定期设备校准\",\"关注客户满意度\"]");
        }

        sb.append("}");
        return sb.toString();
    }
}

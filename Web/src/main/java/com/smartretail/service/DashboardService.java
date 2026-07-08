package com.smartretail.service;

import com.smartretail.dao.DBUtil;
import com.smartretail.model.DashboardStats;

import java.sql.SQLException;
import java.util.*;

public class DashboardService {

    public DashboardStats getStats() throws SQLException {
        DashboardStats stats = new DashboardStats();

        // 今日营业额
        Object sales = DBUtil.queryScalar(
                "SELECT COALESCE(SUM(total_amount), 0) FROM orders WHERE DATE(created_at) = CURDATE() AND checkout_status = 1");
        stats.setTodaySales(sales != null ? ((Number) sales).doubleValue() : 0);

        // 今日订单数
        Object orders = DBUtil.queryScalar(
                "SELECT COUNT(*) FROM orders WHERE DATE(created_at) = CURDATE() AND checkout_status = 1");
        stats.setTodayOrders(orders != null ? ((Number) orders).intValue() : 0);

        // 今日告警数
        Object alarms = DBUtil.queryScalar(
                "SELECT COUNT(*) FROM alarms WHERE DATE(created_at) = CURDATE()");
        stats.setTodayAlarms(alarms != null ? ((Number) alarms).intValue() : 0);

        // 近7日销售趋势
        List<Map<String, Object>> daily = DBUtil.queryList(
                "SELECT DATE(created_at) AS d, COALESCE(SUM(total_amount), 0) AS total, COUNT(*) AS cnt " +
                "FROM orders WHERE checkout_status = 1 AND created_at >= DATE_SUB(CURDATE(), INTERVAL 7 DAY) " +
                "GROUP BY DATE(created_at) ORDER BY d");
        List<Double> weekTrend = new ArrayList<>();
        List<Integer> weekOrderTrend = new ArrayList<>();
        for (Map<String, Object> row : daily) {
            weekTrend.add(((Number) row.get("total")).doubleValue());
            weekOrderTrend.add(((Number) row.get("cnt")).intValue());
        }
        stats.setWeekSalesTrend(weekTrend);
        stats.setWeekOrderTrend(weekOrderTrend);

        // 客流时段（近7天平均，比仅今日更有展示价值）
        List<Map<String, Object>> hourly = DBUtil.queryList(
                "SELECT HOUR(created_at) AS h, COUNT(*) AS cnt FROM orders " +
                "WHERE created_at >= DATE_SUB(CURDATE(), INTERVAL 7 DAY) AND checkout_status = 1 GROUP BY HOUR(created_at) ORDER BY h");
        List<Integer> hourlyList = new ArrayList<>(Collections.nCopies(24, 0));
        for (Map<String, Object> row : hourly) {
            int h = ((Number) row.get("h")).intValue();
            hourlyList.set(h, ((Number) row.get("cnt")).intValue());
        }
        stats.setHourly客流(hourlyList);

        // 热销商品TOP5（近7天）
        List<Map<String, Object>> topGoods = DBUtil.queryList(
                "SELECT goods_name, SUM(total_amount) AS total FROM orders " +
                "WHERE created_at >= DATE_SUB(CURDATE(), INTERVAL 7 DAY) AND checkout_status = 1 " +
                "GROUP BY goods_name ORDER BY total DESC LIMIT 5");
        stats.setTopGoods(topGoods);

        // 告警类型分布（近7天）
        List<Map<String, Object>> alarmTypes = DBUtil.queryList(
                "SELECT alarm_type, COUNT(*) AS cnt FROM alarms " +
                "WHERE created_at >= DATE_SUB(CURDATE(), INTERVAL 7 DAY) GROUP BY alarm_type");
        Map<String, Integer> typeMap = new LinkedHashMap<>();
        for (Map<String, Object> row : alarmTypes) {
            typeMap.put((String) row.get("alarm_type"), ((Number) row.get("cnt")).intValue());
        }
        stats.setAlarmTypes(typeMap);

        return stats;
    }
}

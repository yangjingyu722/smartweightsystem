package com.smartretail.service;

import com.smartretail.dao.DBUtil;

import java.sql.SQLException;
import java.util.*;

public class AlarmService {

    public List<Map<String, Object>> getRecentAlarms(int count) throws SQLException {
        return DBUtil.queryList("SELECT * FROM alarms ORDER BY created_at DESC LIMIT ?", count);
    }

    public Map<String, Object> getAlarmStats() throws SQLException {
        Map<String, Object> result = new HashMap<>();

        // 近7日告警趋势
        List<Map<String, Object>> trend = DBUtil.queryList(
                "SELECT DATE(created_at) AS d, COUNT(*) AS cnt FROM alarms " +
                "WHERE created_at >= DATE_SUB(CURDATE(), INTERVAL 7 DAY) " +
                "GROUP BY DATE(created_at) ORDER BY d");
        List<String> dates = new ArrayList<>();
        List<Integer> counts = new ArrayList<>();
        for (Map<String, Object> row : trend) {
            dates.add(row.get("d").toString());
            counts.add(((Number) row.get("cnt")).intValue());
        }
        result.put("dates", dates);
        result.put("counts", counts);

        // 告警类型分布
        List<Map<String, Object>> types = DBUtil.queryList(
                "SELECT alarm_type, COUNT(*) AS cnt FROM alarms " +
                "WHERE created_at >= DATE_SUB(CURDATE(), INTERVAL 30 DAY) " +
                "GROUP BY alarm_type ORDER BY cnt DESC");
        List<Map<String, Object>> typeDistribution = new ArrayList<>();
        for (Map<String, Object> row : types) {
            Map<String, Object> item = new HashMap<>();
            item.put("name", row.get("alarm_type"));
            item.put("value", ((Number) row.get("cnt")).intValue());
            typeDistribution.add(item);
        }
        result.put("typeDistribution", typeDistribution);

        // 风险分数分布
        List<Map<String, Object>> riskDist = DBUtil.queryList(
                "SELECT " +
                "  SUM(CASE WHEN risk_score < 50 THEN 1 ELSE 0 END) AS low, " +
                "  SUM(CASE WHEN risk_score >= 50 AND risk_score < 80 THEN 1 ELSE 0 END) AS medium, " +
                "  SUM(CASE WHEN risk_score >= 80 THEN 1 ELSE 0 END) AS high " +
                "FROM alarms WHERE created_at >= DATE_SUB(CURDATE(), INTERVAL 30 DAY)");
        if (!riskDist.isEmpty()) {
            result.put("riskDistribution", riskDist.get(0));
        }

        return result;
    }

    public boolean handleAlarm(int alarmId, int status) throws SQLException {
        return DBUtil.executeUpdate("UPDATE alarms SET status = ? WHERE id = ?", status, alarmId) > 0;
    }
}

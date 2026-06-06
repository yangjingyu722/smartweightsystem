package com.smartretail.service;

import com.smartretail.dao.DBUtil;

import java.sql.SQLException;
import java.util.List;
import java.util.Map;

public class EnvironmentService {

    public Map<String, Object> getLatest() throws SQLException {
        return DBUtil.queryOne("SELECT * FROM environment ORDER BY created_at DESC LIMIT 1");
    }

    public List<Map<String, Object>> getTodayData() throws SQLException {
        return DBUtil.queryList(
                "SELECT * FROM environment WHERE DATE(created_at) = CURDATE() ORDER BY created_at");
    }

    public List<Map<String, Object>> getRecentData(int hours) throws SQLException {
        return DBUtil.queryList(
                "SELECT * FROM environment WHERE created_at >= DATE_SUB(NOW(), INTERVAL ? HOUR) ORDER BY created_at",
                hours);
    }
}

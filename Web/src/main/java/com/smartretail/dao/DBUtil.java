package com.smartretail.dao;

import com.smartretail.util.ConfigUtil;
import com.zaxxer.hikari.HikariConfig;
import com.zaxxer.hikari.HikariDataSource;

import java.sql.*;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

public class DBUtil {

    private static final HikariDataSource dataSource;

    static {
        try {
            Class.forName("com.mysql.cj.jdbc.Driver");
        } catch (ClassNotFoundException e) {
            throw new RuntimeException("MySQL Driver not found", e);
        }

        // 初始化 HikariCP 连接池
        HikariConfig config = new HikariConfig();
        config.setJdbcUrl(ConfigUtil.getDbUrl());
        config.setUsername(ConfigUtil.getDbUser());
        config.setPassword(ConfigUtil.getDbPassword());
        config.setDriverClassName("com.mysql.cj.jdbc.Driver");

        // 连接池大小配置
        config.setMaximumPoolSize(20);           // 最大连接数
        config.setMinimumIdle(5);                // 最小空闲连接
        config.setIdleTimeout(300000);            // 空闲超时 5 分钟
        config.setConnectionTimeout(10000);       // 获取连接超时 10 秒
        config.setMaxLifetime(1800000);           // 连接最大生命周期 30 分钟
        config.setLeakDetectionThreshold(60000);  // 连接泄漏检测 60 秒

        // 连接测试
        config.setConnectionTestQuery("SELECT 1");

        // 池名 (便于日志识别)
        config.setPoolName("SmartRetail-HikariPool");

        dataSource = new HikariDataSource(config);
        System.out.println("[DBUtil] HikariCP 连接池已初始化: " + ConfigUtil.getDbUrl());
    }

    public static Connection getConnection() throws SQLException {
        return dataSource.getConnection();
    }

    public static void close(AutoCloseable... resources) {
        for (AutoCloseable r : resources) {
            if (r != null) {
                try { r.close(); } catch (Exception ignored) {}
            }
        }
    }

    /**
     * 查询单条记录
     */
    public static Map<String, Object> queryOne(String sql, Object... params) throws SQLException {
        Connection conn = null;
        PreparedStatement ps = null;
        ResultSet rs = null;
        try {
            conn = getConnection();
            ps = conn.prepareStatement(sql);
            for (int i = 0; i < params.length; i++) {
                ps.setObject(i + 1, params[i]);
            }
            rs = ps.executeQuery();
            if (rs.next()) {
                return resultSetToMap(rs);
            }
            return null;
        } finally {
            close(rs, ps, conn);
        }
    }

    /**
     * 查询多条记录
     */
    public static List<Map<String, Object>> queryList(String sql, Object... params) throws SQLException {
        Connection conn = null;
        PreparedStatement ps = null;
        ResultSet rs = null;
        try {
            conn = getConnection();
            ps = conn.prepareStatement(sql);
            for (int i = 0; i < params.length; i++) {
                ps.setObject(i + 1, params[i]);
            }
            rs = ps.executeQuery();
            List<Map<String, Object>> list = new ArrayList<>();
            while (rs.next()) {
                list.add(resultSetToMap(rs));
            }
            return list;
        } finally {
            close(rs, ps, conn);
        }
    }

    /**
     * 查询单个值
     */
    public static Object queryScalar(String sql, Object... params) throws SQLException {
        Connection conn = null;
        PreparedStatement ps = null;
        ResultSet rs = null;
        try {
            conn = getConnection();
            ps = conn.prepareStatement(sql);
            for (int i = 0; i < params.length; i++) {
                ps.setObject(i + 1, params[i]);
            }
            rs = ps.executeQuery();
            if (rs.next()) {
                return rs.getObject(1);
            }
            return null;
        } finally {
            close(rs, ps, conn);
        }
    }

    /**
     * 执行增删改
     */
    public static int executeUpdate(String sql, Object... params) throws SQLException {
        Connection conn = null;
        PreparedStatement ps = null;
        try {
            conn = getConnection();
            ps = conn.prepareStatement(sql);
            for (int i = 0; i < params.length; i++) {
                ps.setObject(i + 1, params[i]);
            }
            return ps.executeUpdate();
        } finally {
            close(ps, conn);
        }
    }

    /**
     * 执行插入并返回自增ID
     */
    public static int executeInsert(String sql, Object... params) throws SQLException {
        Connection conn = null;
        PreparedStatement ps = null;
        ResultSet rs = null;
        try {
            conn = getConnection();
            ps = conn.prepareStatement(sql, Statement.RETURN_GENERATED_KEYS);
            for (int i = 0; i < params.length; i++) {
                ps.setObject(i + 1, params[i]);
            }
            ps.executeUpdate();
            rs = ps.getGeneratedKeys();
            if (rs.next()) {
                return rs.getInt(1);
            }
            return -1;
        } finally {
            close(rs, ps, conn);
        }
    }

    private static final java.time.format.DateTimeFormatter DT_FMT =
            java.time.format.DateTimeFormatter.ofPattern("yyyy-MM-dd HH:mm:ss");
    private static final java.time.format.DateTimeFormatter DATE_FMT =
            java.time.format.DateTimeFormatter.ofPattern("yyyy-MM-dd");

    private static Map<String, Object> resultSetToMap(ResultSet rs) throws SQLException {
        ResultSetMetaData meta = rs.getMetaData();
        int count = meta.getColumnCount();
        Map<String, Object> map = new java.util.LinkedHashMap<>();
        for (int i = 1; i <= count; i++) {
            Object val = rs.getObject(i);
            // 统一将 Java 8 时间类型转为字符串，避免 Thymeleaf / Gson 序列化失败
            if (val instanceof java.time.LocalDateTime) {
                val = ((java.time.LocalDateTime) val).format(DT_FMT);
            } else if (val instanceof java.time.LocalDate) {
                val = ((java.time.LocalDate) val).format(DATE_FMT);
            } else if (val instanceof java.time.LocalTime) {
                val = val.toString();
            } else if (val instanceof java.sql.Timestamp) {
                val = ((java.sql.Timestamp) val).toLocalDateTime().format(DT_FMT);
            } else if (val instanceof java.sql.Date) {
                val = val.toString();
            } else if (val instanceof java.sql.Time) {
                val = val.toString();
            }
            map.put(meta.getColumnLabel(i), val);
        }
        return map;
    }
}

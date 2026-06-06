package com.smartretail.service;

import com.smartretail.dao.DBUtil;

import java.sql.SQLException;
import java.util.List;
import java.util.Map;

public class UserService {

    public Map<String, Object> authenticate(String username, String password) throws SQLException {
        return DBUtil.queryOne(
                "SELECT id, username, real_name, role, phone FROM users " +
                "WHERE username = ? AND password = SHA2(?, 256) AND status = 1",
                username, password);
    }

    public void recordLogin(int userId, String username, String ip, boolean success) throws SQLException {
        DBUtil.executeInsert(
                "INSERT INTO login_logs (user_id, username, login_ip, status) VALUES (?, ?, ?, ?)",
                userId, username, ip, success ? 1 : 0);
    }

    public void updateLastLogin(int userId) throws SQLException {
        DBUtil.executeUpdate("UPDATE users SET last_login = NOW() WHERE id = ?", userId);
    }

    public List<Map<String, Object>> getAllUsers() throws SQLException {
        return DBUtil.queryList("SELECT id, username, real_name, role, phone, status, last_login, created_at FROM users ORDER BY id");
    }

    public boolean addUser(String username, String password, String realName, String role, String phone) throws SQLException {
        return DBUtil.executeInsert(
                "INSERT INTO users (username, password, real_name, role, phone) VALUES (?, SHA2(?, 256), ?, ?, ?)",
                username, password, realName, role, phone) > 0;
    }

    public boolean updateUser(int id, String realName, String role, String phone, int status) throws SQLException {
        return DBUtil.executeUpdate(
                "UPDATE users SET real_name=?, role=?, phone=?, status=? WHERE id=?",
                realName, role, phone, status, id) > 0;
    }

    public boolean resetPassword(int id, String newPassword) throws SQLException {
        return DBUtil.executeUpdate(
                "UPDATE users SET password = SHA2(?, 256) WHERE id = ?", newPassword, id) > 0;
    }

    public List<Map<String, Object>> getLoginLogs(int limit) throws SQLException {
        return DBUtil.queryList("SELECT * FROM login_logs ORDER BY login_time DESC LIMIT ?", limit);
    }

    public void recordOperation(int userId, String username, String action, String target, String detail, String ip) throws SQLException {
        DBUtil.executeInsert(
                "INSERT INTO operation_logs (user_id, username, action, target, detail, ip) VALUES (?, ?, ?, ?, ?, ?)",
                userId, username, action, target, detail, ip);
    }
}

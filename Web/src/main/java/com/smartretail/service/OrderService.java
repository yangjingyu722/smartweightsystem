package com.smartretail.service;

import com.smartretail.dao.DBUtil;

import java.sql.SQLException;
import java.util.List;
import java.util.Map;

public class OrderService {

    public List<Map<String, Object>> getOrders(int page, int pageSize, String keyword, String status) throws SQLException {
        StringBuilder sql = new StringBuilder("SELECT * FROM orders WHERE 1=1");
        if (keyword != null && !keyword.isEmpty()) {
            sql.append(" AND (goods_name LIKE ? OR order_no LIKE ?)");
        }
        if (status != null && !status.isEmpty()) {
            sql.append(" AND checkout_status = ?");
        }
        sql.append(" ORDER BY created_at DESC LIMIT ?, ?");

        int offset = (page - 1) * pageSize;
        if (keyword != null && !keyword.isEmpty() && status != null && !status.isEmpty()) {
            String kw = "%" + keyword + "%";
            return DBUtil.queryList(sql.toString(), kw, kw, Integer.parseInt(status), offset, pageSize);
        } else if (keyword != null && !keyword.isEmpty()) {
            String kw = "%" + keyword + "%";
            return DBUtil.queryList(sql.toString(), kw, kw, offset, pageSize);
        } else if (status != null && !status.isEmpty()) {
            return DBUtil.queryList(sql.toString(), Integer.parseInt(status), offset, pageSize);
        }
        return DBUtil.queryList(sql.toString(), offset, pageSize);
    }

    public int getOrderCount(String keyword, String status) throws SQLException {
        StringBuilder sql = new StringBuilder("SELECT COUNT(*) FROM orders WHERE 1=1");
        if (keyword != null && !keyword.isEmpty()) {
            sql.append(" AND (goods_name LIKE ? OR order_no LIKE ?)");
        }
        if (status != null && !status.isEmpty()) {
            sql.append(" AND checkout_status = ?");
        }
        Object result;
        if (keyword != null && !keyword.isEmpty() && status != null && !status.isEmpty()) {
            String kw = "%" + keyword + "%";
            result = DBUtil.queryScalar(sql.toString(), kw, kw, Integer.parseInt(status));
        } else if (keyword != null && !keyword.isEmpty()) {
            String kw = "%" + keyword + "%";
            result = DBUtil.queryScalar(sql.toString(), kw, kw);
        } else if (status != null && !status.isEmpty()) {
            result = DBUtil.queryScalar(sql.toString(), Integer.parseInt(status));
        } else {
            result = DBUtil.queryScalar(sql.toString());
        }
        return result != null ? ((Number) result).intValue() : 0;
    }

    public Map<String, Object> getOrderById(int id) throws SQLException {
        return DBUtil.queryOne("SELECT * FROM orders WHERE id = ?", id);
    }

    public List<Map<String, Object>> getRecentOrders(int count) throws SQLException {
        return DBUtil.queryList("SELECT * FROM orders ORDER BY created_at DESC LIMIT ?", count);
    }
}

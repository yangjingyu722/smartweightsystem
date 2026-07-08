package com.smartretail.service;

import com.smartretail.dao.DBUtil;

import java.sql.SQLException;
import java.util.List;
import java.util.Map;

public class OrderService {

    public List<Map<String, Object>> getOrders(int page, int pageSize, String keyword, String status) throws SQLException {
        // 分页参数校验，防止负数/零导致 SQL 错误
        if (page < 1) page = 1;
        if (pageSize < 1) pageSize = 10;
        if (pageSize > 500) pageSize = 500;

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
        // 参数校验
        if (keyword == null) keyword = "";
        if (status == null) status = "";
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
        // JOIN goods 表获取商品分类、条码等额外信息（LEFT JOIN 容错 goods_id=0 的手动商品）
        // 注意：goods 表可能没有 stock 列，使用 try-catch 容错
        try {
            return DBUtil.queryOne(
                    "SELECT o.*, g.category AS goods_category, g.barcode AS goods_barcode " +
                    "FROM orders o LEFT JOIN goods g ON o.goods_id = g.id " +
                    "WHERE o.id = ?", id);
        } catch (Exception e) {
            // 如果 JOIN 失败（如 goods 表结构不同），回退到简单查询
            System.out.println("[OrderService] JOIN goods 失败，回退简单查询: " + e.getMessage());
            return DBUtil.queryOne("SELECT * FROM orders WHERE id = ?", id);
        }
    }

    public List<Map<String, Object>> getRecentOrders(int count) throws SQLException {
        return DBUtil.queryList("SELECT * FROM orders ORDER BY created_at DESC LIMIT ?", count);
    }
}

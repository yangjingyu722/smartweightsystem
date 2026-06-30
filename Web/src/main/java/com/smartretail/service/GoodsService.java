package com.smartretail.service;

import com.smartretail.dao.DBUtil;

import java.sql.SQLException;
import java.util.List;
import java.util.Map;

public class GoodsService {

    public List<Map<String, Object>> getAllGoods(String keyword) throws SQLException {
        if (keyword != null && !keyword.isEmpty()) {
            String kw = "%" + keyword + "%";
            return DBUtil.queryList(
                    "SELECT * FROM goods WHERE status = 1 AND (name LIKE ? OR barcode LIKE ?) ORDER BY category, name",
                    kw, kw);
        }
        return DBUtil.queryList("SELECT * FROM goods WHERE status = 1 ORDER BY category, name");
    }

    public Map<String, Object> getGoodsById(int id) throws SQLException {
        return DBUtil.queryOne("SELECT * FROM goods WHERE id = ?", id);
    }

    public int addGoods(String name, double price, String category, String unit, String barcode) throws SQLException {
        return DBUtil.executeInsert(
                "INSERT INTO goods (name, price, category, unit, barcode) VALUES (?, ?, ?, ?, ?)",
                name, price, category, unit, barcode);
    }

    public boolean updateGoods(int id, String name, double price, String category, String unit, String barcode) throws SQLException {
        return DBUtil.executeUpdate(
                "UPDATE goods SET name=?, price=?, category=?, unit=?, barcode=? WHERE id=?",
                name, price, category, unit, barcode, id) > 0;
    }

    public boolean deleteGoods(int id) throws SQLException {
        return DBUtil.executeUpdate("UPDATE goods SET status = 0 WHERE id = ?", id) > 0;
    }
}

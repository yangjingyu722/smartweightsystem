USE intelligent_weight_db;
SET NAMES utf8mb4;
SELECT o.id, o.order_no, o.goods_name, o.goods_id, g.category AS goods_category, g.barcode AS goods_barcode
FROM orders o LEFT JOIN goods g ON o.goods_id = g.id
WHERE o.id = 457;

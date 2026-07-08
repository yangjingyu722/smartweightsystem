USE intelligent_weight_db;
SET NAMES utf8mb4;
SELECT id, order_no, goods_id, goods_name, weight, unit, quantity, unit_price, total_amount, payment_method, remark, created_at
FROM orders WHERE order_no LIKE 'TEST_MQTT%' ORDER BY created_at DESC;

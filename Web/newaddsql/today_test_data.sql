-- 今日测试数据（2026-06-28）
USE intelligent_weight_db;

-- 今日订单数据
INSERT INTO orders (order_no, goods_id, goods_name, weight, unit_price, total_amount, checkout_status, payment_method, operator_id, remark, created_at) VALUES
('ORD20260628001', 1, '苹果', 2.500, 8.50, 21.25, 1, 'wechat', 2, 'sync:K1_001', '2026-06-28 08:15:00'),
('ORD20260628002', 3, '西红柿', 1.800, 6.20, 11.16, 1, 'alipay', 2, 'sync:K1_001', '2026-06-28 09:30:00'),
('ORD20260628003', 15, '猪肉', 1.200, 28.00, 33.60, 1, 'cash', 3, 'sync:K1_001', '2026-06-28 10:45:00'),
('ORD20260628004', 5, '黄瓜', 2.000, 4.50, 9.00, 1, 'wechat', 2, 'sync:K1_001', '2026-06-28 11:00:00'),
('ORD20260628005', 16, '牛肉', 0.800, 65.00, 52.00, 1, 'alipay', 3, 'sync:K1_001', '2026-06-28 12:30:00'),
('ORD20260628006', 2, '香蕉', 3.000, 5.80, 17.40, 1, 'wechat', 2, 'sync:K1_001', '2026-06-28 14:00:00'),
('ORD20260628007', 12, '草莓', 1.000, 25.00, 25.00, 1, 'alipay', 3, 'sync:K1_001', '2026-06-28 15:30:00'),
('ORD20260628008', 20, '鸡蛋', 2.000, 12.00, 24.00, 1, 'cash', 2, 'sync:K1_001', '2026-06-28 16:45:00');

-- 今日告警数据
INSERT INTO alarms (alarm_type, risk_score, weight_data, capture_img, sensor_data, description, status, operator_id, created_at) VALUES
('underweight', 75.50, 0.850, '/captures/alarm_001.jpg', '{"w":0.85,"v":"apple","d":15,"m":1,"r":1}', '称重不足：苹果实际重量0.85kg低于预期', 1, 1, '2026-06-28 09:20:00'),
('hand_cover', 88.00, 1.200, '/captures/alarm_002.jpg', '{"w":1.20,"v":"unknown","d":5,"m":1,"r":0}', '遮挡秤盘：检测到手部遮挡行为', 0, 0, '2026-06-28 14:30:00');

-- 今日环境数据
INSERT INTO environment (temperature, humidity, device_id, created_at) VALUES
(24.50, 62.00, 'K1_MAIN', '2026-06-28 08:00:00'),
(25.20, 60.50, 'K1_MAIN', '2026-06-28 10:00:00'),
(26.30, 58.00, 'K1_MAIN', '2026-06-28 12:00:00'),
(25.80, 60.00, 'K1_MAIN', '2026-06-28 14:00:00'),
(24.80, 63.00, 'K1_MAIN', '2026-06-28 16:00:00');

SELECT '今日测试数据插入完成' AS status;

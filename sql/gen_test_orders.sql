-- 生成测试订单数据
USE intelligent_weight_db;
SET NAMES utf8mb4;

-- 确保商品表有数据
INSERT IGNORE INTO goods (id, name, price, category, unit, barcode, status) VALUES
(1, '苹果', 8.50, '水果', 'kg', '6901234567001', 1),
(2, '香蕉', 5.80, '水果', 'kg', '6901234567002', 1),
(3, '橙子', 7.80, '水果', 'kg', '6901234567003', 1),
(4, '梨', 6.50, '水果', 'kg', '6901234567004', 1),
(5, '葡萄', 12.80, '水果', 'kg', '6901234567005', 1),
(6, '西红柿', 6.20, '蔬菜', 'kg', '6901234567006', 1),
(7, '土豆', 3.50, '蔬菜', 'kg', '6901234567007', 1),
(8, '西瓜', 2.80, '水果', 'kg', '6901234567008', 1),
(9, '草莓', 18.00, '水果', 'kg', '6901234567009', 1),
(10, '猕猴桃', 15.00, '水果', 'kg', '6901234567010', 1);

-- 先检查现有订单数量
SELECT COUNT(*) AS before_count FROM orders;

-- 使用存储过程生成随机订单
DROP PROCEDURE IF EXISTS gen_test_orders;
DELIMITER //
CREATE PROCEDURE gen_test_orders()
BEGIN
    DECLARE i INT DEFAULT 0;
    DECLARE g_id INT DEFAULT 0;
    DECLARE g_name VARCHAR(100) DEFAULT '';
    DECLARE g_price DECIMAL(10,2) DEFAULT 0;
    DECLARE w DECIMAL(10,3) DEFAULT 0;
    DECLARE amt DECIMAL(10,2) DEFAULT 0;
    DECLARE ord_no VARCHAR(32) DEFAULT '';
    DECLARE pay_m VARCHAR(20) DEFAULT '';
    DECLARE hr INT DEFAULT 0;
    DECLARE mi INT DEFAULT 0;

    -- 生成20条称重商品订单（kg）
    WHILE i < 20 DO
        SET g_id = 1 + FLOOR(RAND() * 10);
        SELECT name, price INTO g_name, g_price FROM goods WHERE id = g_id;
        SET w = ROUND(0.2 + RAND() * 2.3, 3);
        SET amt = ROUND(w * g_price, 2);
        SET i = i + 1;
        SET ord_no = CONCAT('ORD20260707T', LPAD(i, 3, '0'));
        SET pay_m = ELT(1 + FLOOR(RAND() * 4), 'cash', 'wechat', 'alipay', 'card');
        SET hr = FLOOR(RAND() * 12);
        SET mi = FLOOR(RAND() * 60);

        INSERT INTO orders (order_no, goods_id, goods_name, weight, unit_price,
            total_amount, quantity, unit, checkout_status, payment_method, operator_id, remark, created_at)
        VALUES (ord_no, g_id, g_name, w, g_price, amt, 1, 'kg', 1, pay_m, 1, '',
            DATE_SUB(NOW(), INTERVAL (hr * 60 + mi) MINUTE));
    END WHILE;

    -- 生成计件商品订单（个）— 使用已有商品ID避免外键问题
    INSERT INTO orders (order_no, goods_id, goods_name, weight, unit_price, total_amount, quantity, unit, checkout_status, payment_method, operator_id, remark, created_at)
    VALUES
    ('ORD20260707P001', 6, '矿泉水', 1, 2.00, 2.00, 1, '个', 1, 'wechat', 1, '计件商品', DATE_SUB(NOW(), INTERVAL 30 MINUTE)),
    ('ORD20260707P002', 7, '塑料袋', 1, 0.20, 0.40, 2, '个', 1, 'cash', 1, '计件商品', DATE_SUB(NOW(), INTERVAL 25 MINUTE)),
    ('ORD20260707P003', 8, '口香糖', 1, 5.00, 5.00, 1, '个', 0, 'alipay', 1, '未结算订单', DATE_SUB(NOW(), INTERVAL 10 MINUTE)),
    ('ORD20260707P004', 9, '纸巾', 1, 3.50, 7.00, 2, '个', 1, 'card', 1, '', DATE_SUB(NOW(), INTERVAL 5 MINUTE));

    -- 生成退款订单
    INSERT INTO orders (order_no, goods_id, goods_name, weight, unit_price, total_amount, quantity, unit, checkout_status, payment_method, operator_id, remark, created_at)
    VALUES ('ORD20260707R001', 1, '苹果', 1.500, 8.50, 12.75, 1, 'kg', 2, 'wechat', 1, '客户退款-商品损坏', DATE_SUB(NOW(), INTERVAL 60 MINUTE));

END //
DELIMITER ;

CALL gen_test_orders();
DROP PROCEDURE IF EXISTS gen_test_orders;

-- 查看结果
SELECT COUNT(*) AS total_orders FROM orders;
SELECT id, order_no, goods_name, weight, unit, quantity, unit_price, total_amount, checkout_status, payment_method, remark, created_at FROM orders ORDER BY created_at DESC LIMIT 15;

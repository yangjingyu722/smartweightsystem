-- ============================================================
-- 刷新演示数据：删除旧数据并生成最近7天的订单和告警
-- 适用于图表展示验证
-- ============================================================
USE intelligent_weight_db;

-- 清空旧订单和告警
DELETE FROM orders;
DELETE FROM alarms;

-- 重置自增ID
ALTER TABLE orders AUTO_INCREMENT = 1;
ALTER TABLE alarms AUTO_INCREMENT = 1;

-- 生成最近7天数据
DROP PROCEDURE IF EXISTS seed_fresh_demo;
DELIMITER //
CREATE PROCEDURE seed_fresh_demo()
BEGIN
    DECLARE day_offset INT DEFAULT 6;
    DECLARE i INT DEFAULT 0;
    DECLARE order_count INT DEFAULT 0;
    DECLARE g_id INT DEFAULT 0;
    DECLARE g_name VARCHAR(100) DEFAULT '';
    DECLARE g_price DECIMAL(10,2) DEFAULT 0;
    DECLARE w DECIMAL(10,3) DEFAULT 0;
    DECLARE amt DECIMAL(10,2) DEFAULT 0;
    DECLARE hr INT DEFAULT 0;
    DECLARE mi INT DEFAULT 0;
    DECLARE se INT DEFAULT 0;
    DECLARE dt DATETIME;
    DECLARE ord_no VARCHAR(32) DEFAULT '';
    DECLARE pay_m VARCHAR(20) DEFAULT '';
    DECLARE time_rand INT DEFAULT 0;
    DECLARE a_type VARCHAR(50) DEFAULT '';
    DECLARE a_risk DECIMAL(5,2) DEFAULT 0;
    DECLARE a_desc VARCHAR(500) DEFAULT '';
    DECLARE a_cnt INT DEFAULT 0;
    DECLARE w_data DECIMAL(10,3) DEFAULT 0;
    DECLARE s_data TEXT;
    DECLARE total_orders INT DEFAULT 0;
    DECLARE total_alarms INT DEFAULT 0;
    DECLARE is_weekend INT DEFAULT 0;
    DECLARE base_orders INT DEFAULT 0;

    WHILE day_offset >= 0 DO
        SET dt = DATE_SUB(CURDATE(), INTERVAL day_offset DAY);
        SET is_weekend = DAYOFWEEK(dt);
        IF is_weekend = 1 OR is_weekend = 7 THEN
            SET base_orders = 35;
        ELSE
            SET base_orders = 25;
        END IF;
        SET order_count = base_orders + FLOOR(RAND() * 15);
        SET i = 0;

        WHILE i < order_count DO
            SET g_id = 1 + FLOOR(RAND() * 10);
            SELECT name, price INTO g_name, g_price FROM goods WHERE id = g_id;
            SET w = ROUND(0.2 + (RAND() * 2.3), 3);
            SET amt = ROUND(w * g_price, 2);

            SET time_rand = FLOOR(RAND() * 100);
            IF time_rand < 30 THEN SET hr = 10 + FLOOR(RAND() * 3);
            ELSEIF time_rand < 55 THEN SET hr = 16 + FLOOR(RAND() * 3);
            ELSEIF time_rand < 70 THEN SET hr = 8 + FLOOR(RAND() * 2);
            ELSEIF time_rand < 85 THEN SET hr = 13 + FLOOR(RAND() * 3);
            ELSE SET hr = 18 + FLOOR(RAND() * 2);
            END IF;
            SET mi = FLOOR(RAND() * 60);
            SET se = FLOOR(RAND() * 60);
            SET dt = DATE_ADD(DATE_SUB(CURDATE(), INTERVAL day_offset DAY), INTERVAL hr HOUR);
            SET dt = DATE_ADD(dt, INTERVAL mi MINUTE);
            SET dt = DATE_ADD(dt, INTERVAL se SECOND);

            IF day_offset > 0 OR dt <= NOW() THEN
                SET total_orders = total_orders + 1;
                SET ord_no = CONCAT('ORD', DATE_FORMAT(DATE_SUB(CURDATE(), INTERVAL day_offset DAY), '%Y%m%d'), LPAD(total_orders, 4, '0'));
                SET pay_m = ELT(1 + FLOOR(RAND() * 4), 'cash', 'wechat', 'alipay', 'card');

                INSERT INTO orders (order_no, goods_id, goods_name, weight, unit_price,
                    total_amount, quantity, unit, checkout_status, payment_method, operator_id, created_at)
                VALUES (ord_no, g_id, g_name, w, g_price, amt, 1, 'kg', 1, pay_m, 1, dt);
            END IF;

            SET i = i + 1;
        END WHILE;

        SET a_cnt = 2 + FLOOR(RAND() * 4);
        SET i = 0;
        WHILE i < a_cnt DO
            SET time_rand = FLOOR(RAND() * 5);
            SET a_type = ELT(time_rand + 1, 'weight_anomaly', 'hand_cover', 'underweight', 'multi_modal', 'distance_anomaly');
            SET a_risk = ELT(time_rand + 1, 75.0, 82.0, 68.0, 91.0, 60.0);
            SET a_desc = ELT(time_rand + 1, '重量异常：实测重量与视觉估计偏差超过30%', '手部遮挡：检测到手部覆盖商品区域', '重量不足：疑似称重不完整', '多模态不一致：视觉与重量数据冲突', '测距异常：商品距离传感器超出预期');

            SET hr = 9 + FLOOR(RAND() * 11);
            SET mi = FLOOR(RAND() * 60);
            SET se = FLOOR(RAND() * 60);
            SET dt = DATE_ADD(DATE_SUB(CURDATE(), INTERVAL day_offset DAY), INTERVAL hr HOUR);
            SET dt = DATE_ADD(dt, INTERVAL mi MINUTE);
            SET dt = DATE_ADD(dt, INTERVAL se SECOND);

            IF day_offset > 0 OR dt <= NOW() THEN
                SET w_data = ROUND(0.3 + (RAND() * 2.0), 3);
                SET s_data = CONCAT('{"weight":', ROUND(0.5 + RAND() * 2.0, 3),
                    ',"vision":"', ELT(1 + FLOOR(RAND() * 5), '苹果', '香蕉', '橙子', '梨', '葡萄'),
                    '","distance":', 15 + FLOOR(RAND() * 30),
                    ',"weight_score":', 60 + FLOOR(RAND() * 40),
                    ',"vision_score":', 55 + FLOOR(RAND() * 45),
                    ',"distance_score":', 50 + FLOOR(RAND() * 50),
                    ',"motion_score":', 65 + FLOOR(RAND() * 35),
                    ',"rfid_score":', 70 + FLOOR(RAND() * 30), '}');

                INSERT INTO alarms (alarm_type, risk_score, weight_data, sensor_data, description, status, created_at)
                VALUES (a_type, a_risk, w_data, s_data, a_desc, 1, dt);
                SET total_alarms = total_alarms + 1;
            END IF;

            SET i = i + 1;
        END WHILE;

        SET day_offset = day_offset - 1;
    END WHILE;

    SELECT CONCAT('刷新完成: ', total_orders, '条订单, ', total_alarms, '条告警') AS status;
END //
DELIMITER ;

CALL seed_fresh_demo();
DROP PROCEDURE IF EXISTS seed_fresh_demo;

-- 验证结果
SELECT DATE(created_at) AS d, COUNT(1) AS orders FROM orders GROUP BY DATE(created_at) ORDER BY d DESC;

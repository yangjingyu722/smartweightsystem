-- ============================================================
-- SmartRetail-AI 智能称重收银系统 数据库初始化脚本
-- 数据库: MySQL 5.7+ / 8.0+
-- 字符集: utf8mb4
-- 适配: 进迭时空 K1 Muse Pi Pro (嵌入式Linux)
-- ============================================================

-- 创建数据库（如不存在）
CREATE DATABASE IF NOT EXISTS intelligent_weight_db
    DEFAULT CHARACTER SET utf8mb4
    DEFAULT COLLATE utf8mb4_unicode_ci;

USE intelligent_weight_db;

-- ============================================================
-- 1. 商品信息表 goods
-- ============================================================
CREATE TABLE IF NOT EXISTS goods (
    id          INT AUTO_INCREMENT PRIMARY KEY COMMENT '商品ID',
    name        VARCHAR(100)    NOT NULL COMMENT '商品名称',
    price       DECIMAL(10,2)   NOT NULL COMMENT '单价(元/kg)',
    category    VARCHAR(50)     DEFAULT '' COMMENT '分类',
    unit        VARCHAR(20)     DEFAULT 'kg' COMMENT '计量单位',
    image_path  VARCHAR(255)    DEFAULT '' COMMENT '商品图片路径',
    barcode     VARCHAR(50)     DEFAULT '' COMMENT '条形码',
    stock       DECIMAL(10,3)   DEFAULT 0 COMMENT '库存数量',
    status      TINYINT         DEFAULT 1 COMMENT '状态 1-上架 0-下架',
    created_at  DATETIME        DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
    updated_at  DATETIME        DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '更新时间',
    INDEX idx_name (name),
    INDEX idx_category (category),
    INDEX idx_barcode (barcode)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='商品信息表';

-- ============================================================
-- 2. 交易订单表 orders
-- ============================================================
CREATE TABLE IF NOT EXISTS orders (
    id              INT AUTO_INCREMENT PRIMARY KEY COMMENT '订单ID',
    order_no        VARCHAR(32)     NOT NULL COMMENT '订单编号',
    goods_id        INT             NOT NULL COMMENT '商品ID',
    goods_name      VARCHAR(100)    DEFAULT '' COMMENT '商品名称(冗余)',
    weight          DECIMAL(10,3)   NOT NULL COMMENT '重量(kg)或数量(个)',
    unit_price      DECIMAL(10,2)   NOT NULL COMMENT '单价(元/kg或元/个)',
    total_amount    DECIMAL(10,2)   NOT NULL COMMENT '总价(元)',
    quantity        INT             DEFAULT 1 COMMENT '数量(计件商品=个数, 称重商品=称重次数)',
    unit            VARCHAR(10)     DEFAULT 'kg' COMMENT '计价单位: kg=称重, 个=计件',
    checkout_status TINYINT         DEFAULT 0 COMMENT '结算状态 0-未结算 1-已结算 2-已退款',
    payment_method  VARCHAR(20)     DEFAULT 'cash' COMMENT '支付方式',
    operator_id     INT             DEFAULT 0 COMMENT '操作员ID',
    remark          VARCHAR(255)    DEFAULT '' COMMENT '备注',
    created_at      DATETIME        DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
    updated_at      DATETIME        DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '更新时间',
    FOREIGN KEY (goods_id) REFERENCES goods(id),
    INDEX idx_order_no (order_no),
    INDEX idx_goods_id (goods_id),
    INDEX idx_checkout_status (checkout_status),
    INDEX idx_created_at (created_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='交易订单表';

-- ============================================================
-- 3. 异常告警表 alarms
-- ============================================================
CREATE TABLE IF NOT EXISTS alarms (
    id              INT AUTO_INCREMENT PRIMARY KEY COMMENT '告警ID',
    alarm_type      VARCHAR(50)     NOT NULL COMMENT '异常类型: overweight/underweight/hand_cover/foreign_object/rfid_mismatch/multi_modal/weight_anomaly/model_disconnect/distance_anomaly',
    risk_score      DECIMAL(5,2)    DEFAULT 0.00 COMMENT '风险分数(0~100)',
    weight_data     DECIMAL(10,3)   DEFAULT NULL COMMENT '异常重量值',
    capture_img     VARCHAR(255)    DEFAULT '' COMMENT '抓拍图片路径',
    sensor_data     TEXT            DEFAULT NULL COMMENT '传感器原始数据(JSON)',
    description     VARCHAR(500)    DEFAULT '' COMMENT '异常描述',
    alarm_uuid      VARCHAR(128)    DEFAULT NULL COMMENT '告警唯一标识(终端alarm_id+device_id)，用于去重',
    status          TINYINT         DEFAULT 0 COMMENT '处理状态 0-未处理 1-已处理 2-已忽略',
    operator_id     INT             DEFAULT 0 COMMENT '处理操作员ID',
    created_at      DATETIME        DEFAULT CURRENT_TIMESTAMP COMMENT '告警时间',
    updated_at      DATETIME        DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '更新时间',
    UNIQUE INDEX idx_alarm_uuid (alarm_uuid),
    INDEX idx_alarm_type (alarm_type),
    INDEX idx_risk_score (risk_score),
    INDEX idx_status (status),
    INDEX idx_created_at (created_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='异常告警表';

-- ============================================================
-- 4. 环境监测表 environment
-- ============================================================
CREATE TABLE IF NOT EXISTS environment (
    id          INT AUTO_INCREMENT PRIMARY KEY COMMENT '记录ID',
    temperature DECIMAL(5,2)    DEFAULT NULL COMMENT '温度(℃)',
    humidity    DECIMAL(5,2)    DEFAULT NULL COMMENT '湿度(%RH)',
    device_id   VARCHAR(50)     DEFAULT 'K1_MAIN' COMMENT '设备编号',
    created_at  DATETIME        DEFAULT CURRENT_TIMESTAMP COMMENT '采集时间',
    INDEX idx_created_at (created_at),
    INDEX idx_device_id (device_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='环境监测表';

-- ============================================================
-- 5. 操作员表 users
-- ============================================================
CREATE TABLE IF NOT EXISTS users (
    id          INT AUTO_INCREMENT PRIMARY KEY COMMENT '操作员ID',
    username    VARCHAR(50)     NOT NULL COMMENT '用户名',
    password    VARCHAR(128)    NOT NULL COMMENT '密码(SHA256)',
    real_name   VARCHAR(50)     DEFAULT '' COMMENT '真实姓名',
    role        VARCHAR(20)     DEFAULT 'operator' COMMENT '角色: admin/operator',
    phone       VARCHAR(20)     DEFAULT '' COMMENT '手机号',
    status      TINYINT         DEFAULT 1 COMMENT '状态 1-启用 0-禁用',
    last_login  DATETIME        DEFAULT NULL COMMENT '最后登录时间',
    created_at  DATETIME        DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
    updated_at  DATETIME        DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '更新时间',
    UNIQUE INDEX idx_username (username)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='操作员表';

-- ============================================================
-- 初始化测试数据
-- ============================================================

-- 商品测试数据（10条，与 AI 模型 class_id → goods_id 映射一致）
-- 模型识别: 0=apple(苹果) 1=banana(香蕉) 2=orange(橙子) 3=pear(梨) 4=purple(葡萄)
INSERT IGNORE INTO goods (id, name, price, category, unit, image_path, barcode) VALUES
(1, '苹果', 8.50, '水果', 'kg', '/res/images/apple.png', '6901234567001'),
(2, '香蕉', 5.80, '水果', 'kg', '/res/images/banana.png', '6901234567002'),
(3, '橙子', 7.80, '水果', 'kg', '/res/images/orange.png', '6901234567003'),
(4, '梨', 6.50, '水果', 'kg', '/res/images/pear.png', '6901234567004'),
(5, '葡萄', 12.80, '水果', 'kg', '/res/images/grape.png', '6901234567005'),
(6, '西红柿', 6.20, '蔬菜', 'kg', '/res/images/tomato.png', '6901234567006'),
(7, '土豆', 3.50, '蔬菜', 'kg', '/res/images/potato.png', '6901234567007'),
(8, '西瓜', 2.80, '水果', 'kg', '/res/images/watermelon.png', '6901234567008'),
(9, '草莓', 18.00, '水果', 'kg', '/res/images/strawberry.png', '6901234567009'),
(10, '猕猴桃', 15.00, '水果', 'kg', '/res/images/kiwi.png', '6901234567010');

-- 操作员测试数据（1条，默认管理员）
INSERT IGNORE INTO users (id, username, password, real_name, role, phone) VALUES
(1, 'admin', SHA2('admin123', 256), '系统管理员', 'admin', '13800000000');

-- ============================================================
-- 6. 初始化演示数据（7天历史订单+告警，用于图表展示）
-- ============================================================

-- 检查是否已有订单数据，若无则插入演示数据
DROP PROCEDURE IF EXISTS seed_demo_data;
DELIMITER //
CREATE PROCEDURE seed_demo_data()
BEGIN
    DECLARE order_cnt INT DEFAULT 0;
    DECLARE i INT DEFAULT 0;
    DECLARE day_offset INT DEFAULT 6;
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

    SELECT COUNT(*) INTO order_cnt FROM orders;
    IF order_cnt > 20 THEN
        SELECT '已有订单数据，跳过演示数据初始化' AS status;
    ELSE
        -- 7天数据（今天 + 前6天）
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
                -- 随机选商品
                SET g_id = 1 + FLOOR(RAND() * 10);
                SELECT name, price INTO g_name, g_price FROM goods WHERE id = g_id;

                -- 随机重量 0.2~2.5kg
                SET w = ROUND(0.2 + (RAND() * 2.3), 3);
                SET amt = ROUND(w * g_price, 2);

                -- 随机时间（高峰在10-12和16-18）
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

                -- 今天的订单只生成到当前时间之前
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

            -- 每天生成2~5条告警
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
                        ',"wvdmr":{"weight_score":', 60 + FLOOR(RAND() * 40),
                        ',"vision_score":', 55 + FLOOR(RAND() * 45),
                        ',"distance_score":', 50 + FLOOR(RAND() * 50),
                        ',"behavior_score":', 65 + FLOOR(RAND() * 35),
                        ',"rfid_score":', 70 + FLOOR(RAND() * 30), '}}');

                    INSERT INTO alarms (alarm_type, risk_score, weight_data, sensor_data, description, status, created_at)
                    VALUES (a_type, a_risk, w_data, s_data, a_desc, 1, dt);
                    SET total_alarms = total_alarms + 1;
                END IF;

                SET i = i + 1;
            END WHILE;

            SET day_offset = day_offset - 1;
        END WHILE;

        SELECT CONCAT('演示数据初始化完成: ', total_orders, '条订单, ', total_alarms, '条告警') AS status;
    END IF;
END //
DELIMITER ;

CALL seed_demo_data();
DROP PROCEDURE IF EXISTS seed_demo_data;

-- ============================================================
-- 初始化完成
-- ============================================================
SELECT 'SmartRetail-AI 数据库初始化完成' AS status;

-- ============================================================
-- 7. AI建议日志表 ai_advice_logs（AI决策页面依赖）
-- ============================================================
CREATE TABLE IF NOT EXISTS ai_advice_logs (
    id              INT AUTO_INCREMENT PRIMARY KEY COMMENT '日志ID',
    advice_type     VARCHAR(50)     DEFAULT 'general' COMMENT '建议类型: general/sales_forecast/inventory/chat',
    request_data    TEXT            DEFAULT NULL COMMENT '请求数据(JSON)',
    response_data   TEXT            DEFAULT NULL COMMENT '响应数据(JSON)',
    model           VARCHAR(50)     DEFAULT 'local-analysis' COMMENT 'AI模型',
    created_at      DATETIME        DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
    INDEX idx_advice_type (advice_type),
    INDEX idx_created_at (created_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='AI建议日志表';

-- ============================================================
-- 8. 经营日报表 daily_reports（AI决策页面依赖）
-- ============================================================
CREATE TABLE IF NOT EXISTS daily_reports (
    id              INT AUTO_INCREMENT PRIMARY KEY COMMENT '日报ID',
    report_date     DATE            NOT NULL COMMENT '报告日期',
    total_sales     DECIMAL(10,2)   DEFAULT 0 COMMENT '当日营业额',
    order_count     INT             DEFAULT 0 COMMENT '订单数',
    alarm_count     INT             DEFAULT 0 COMMENT '告警数',
    top_goods       VARCHAR(500)    DEFAULT '' COMMENT '热销商品(JSON)',
    peak_hour       VARCHAR(50)     DEFAULT '' COMMENT '高峰时段',
    ai_summary      TEXT            DEFAULT NULL COMMENT 'AI总结',
    created_at      DATETIME        DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
    UNIQUE INDEX idx_report_date (report_date)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='经营日报表';

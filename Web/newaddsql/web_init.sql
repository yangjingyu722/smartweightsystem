-- ============================================================
-- SmartRetail-AI Web管理端 新增表与初始化数据
-- 数据库: MySQL 8.0+
-- 字符集: utf8mb4
-- 说明: 与嵌入式终端共用 intelligent_weight_db 数据库
--       新增4张Web端专用表 + 丰富的测试数据
-- ============================================================

USE intelligent_weight_db;

-- ============================================================
-- 1. 登录日志表 login_logs
-- ============================================================
CREATE TABLE IF NOT EXISTS login_logs (
    id          INT AUTO_INCREMENT PRIMARY KEY COMMENT '日志ID',
    user_id     INT             DEFAULT 0 COMMENT '用户ID',
    username    VARCHAR(50)     DEFAULT '' COMMENT '用户名',
    login_ip    VARCHAR(50)     DEFAULT '' COMMENT '登录IP',
    login_time  DATETIME        DEFAULT CURRENT_TIMESTAMP COMMENT '登录时间',
    logout_time DATETIME        DEFAULT NULL COMMENT '注销时间',
    status      TINYINT         DEFAULT 1 COMMENT '1-成功 0-失败',
    INDEX idx_user_id (user_id),
    INDEX idx_login_time (login_time),
    INDEX idx_status (status)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='登录日志表';

-- ============================================================
-- 2. 操作日志表 operation_logs
-- ============================================================
CREATE TABLE IF NOT EXISTS operation_logs (
    id          INT AUTO_INCREMENT PRIMARY KEY COMMENT '日志ID',
    user_id     INT             DEFAULT 0 COMMENT '操作员ID',
    username    VARCHAR(50)     DEFAULT '' COMMENT '用户名',
    action      VARCHAR(100)    NOT NULL COMMENT '操作类型: add/edit/delete/export/generate',
    target      VARCHAR(100)    DEFAULT '' COMMENT '操作对象: goods/user/order/alarm/report',
    detail      TEXT            DEFAULT NULL COMMENT '操作详情',
    ip          VARCHAR(50)     DEFAULT '' COMMENT '操作IP',
    created_at  DATETIME        DEFAULT CURRENT_TIMESTAMP COMMENT '操作时间',
    INDEX idx_user_id (user_id),
    INDEX idx_action (action),
    INDEX idx_created_at (created_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='操作日志表';

-- ============================================================
-- 3. AI建议记录表 ai_advice_logs
-- ============================================================
CREATE TABLE IF NOT EXISTS ai_advice_logs (
    id              INT AUTO_INCREMENT PRIMARY KEY COMMENT '记录ID',
    advice_type     VARCHAR(50)     NOT NULL COMMENT '建议类型: sales_forecast/inventory/operation/general',
    request_data    TEXT            DEFAULT NULL COMMENT '请求数据(JSON)',
    response_data   TEXT            DEFAULT NULL COMMENT '返回建议(JSON)',
    model           VARCHAR(50)     DEFAULT 'deepseek-chat' COMMENT '使用模型',
    created_at      DATETIME        DEFAULT CURRENT_TIMESTAMP COMMENT '生成时间',
    INDEX idx_advice_type (advice_type),
    INDEX idx_created_at (created_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='AI建议记录表';

-- ============================================================
-- 4. 日报表 daily_reports
-- ============================================================
CREATE TABLE IF NOT EXISTS daily_reports (
    id              INT AUTO_INCREMENT PRIMARY KEY COMMENT '报表ID',
    report_date     DATE            NOT NULL COMMENT '报表日期',
    total_sales     DECIMAL(12,2)   DEFAULT 0.00 COMMENT '总营业额',
    order_count     INT             DEFAULT 0 COMMENT '订单数',
    alarm_count     INT             DEFAULT 0 COMMENT '告警数',
    top_goods       VARCHAR(255)    DEFAULT '' COMMENT '热销商品TOP3',
    peak_hour       VARCHAR(20)     DEFAULT '' COMMENT '高峰时段',
    avg_temperature DECIMAL(5,2)    DEFAULT NULL COMMENT '平均温度',
    avg_humidity    DECIMAL(5,2)    DEFAULT NULL COMMENT '平均湿度',
    ai_summary      TEXT            DEFAULT NULL COMMENT 'AI总结',
    created_at      DATETIME        DEFAULT CURRENT_TIMESTAMP COMMENT '生成时间',
    UNIQUE INDEX idx_report_date (report_date)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='日报表';

-- ============================================================
-- 测试数据初始化
-- ============================================================

-- 更多商品数据（扩充到20种生鲜商品）
INSERT IGNORE INTO goods (id, name, price, category, unit, image_path, barcode) VALUES
(5,  '黄瓜', 4.50, '蔬菜', 'kg', '/res/images/cucumber.png', '6901234567005'),
(6,  '胡萝卜', 3.80, '蔬菜', 'kg', '/res/images/carrot.png', '6901234567006'),
(7,  '白菜', 2.20, '蔬菜', 'kg', '/res/images/cabbage.png', '6901234567007'),
(8,  '青椒', 6.00, '蔬菜', 'kg', '/res/images/pepper.png', '6901234567008'),
(9,  '茄子', 5.50, '蔬菜', 'kg', '/res/images/eggplant.png', '6901234567009'),
(10, '橙子', 9.80, '水果', 'kg', '/res/images/orange.png', '6901234567010'),
(11, '葡萄', 15.00, '水果', 'kg', '/res/images/grape.png', '6901234567011'),
(12, '草莓', 25.00, '水果', 'kg', '/res/images/strawberry.png', '6901234567012'),
(13, '西瓜', 2.80, '水果', 'kg', '/res/images/watermelon.png', '6901234567013'),
(14, '芒果', 12.00, '水果', 'kg', '/res/images/mango.png', '6901234567014'),
(15, '猪肉', 28.00, '肉类', 'kg', '/res/images/pork.png', '6901234567015'),
(16, '牛肉', 65.00, '肉类', 'kg', '/res/images/beef.png', '6901234567016'),
(17, '鸡胸肉', 18.00, '肉类', 'kg', '/res/images/chicken.png', '6901234567017'),
(18, '草鱼', 14.00, '水产', 'kg', '/res/images/fish.png', '6901234567018'),
(19, '基围虾', 45.00, '水产', 'kg', '/res/images/shrimp.png', '6901234567019'),
(20, '鸡蛋', 12.00, '蛋奶', 'kg', '/res/images/egg.png', '6901234567020');

-- 更多操作员数据
INSERT IGNORE INTO users (id, username, password, real_name, role, phone) VALUES
(2, 'operator1', SHA2('op123456', 256), '张三', 'operator', '13800000001'),
(3, 'operator2', SHA2('op123456', 256), '李四', 'operator', '13800000002'),
(4, 'manager', SHA2('mgr123456', 256), '王五', 'admin', '13800000003');

-- 模拟近30天的订单数据（每天5-15单，覆盖不同时段）
INSERT INTO orders (order_no, goods_id, goods_name, weight, unit_price, total_amount, checkout_status, payment_method, operator_id, created_at) VALUES
-- 今天的数据
('ORD20260530001', 1, '苹果', 2.350, 8.50, 19.98, 1, 'wechat', 2, '2026-05-30 08:15:00'),
('ORD20260530002', 3, '西红柿', 1.820, 6.20, 11.28, 1, 'alipay', 2, '2026-05-30 09:30:00'),
('ORD20260530003', 15, '猪肉', 0.950, 28.00, 26.60, 1, 'cash', 3, '2026-05-30 10:45:00'),
('ORD20260530004', 11, '葡萄', 1.200, 15.00, 18.00, 1, 'wechat', 2, '2026-05-30 11:00:00'),
('ORD20260530005', 2, '香蕉', 3.100, 5.80, 17.98, 1, 'alipay', 3, '2026-05-30 11:30:00'),
('ORD20260530006', 16, '牛肉', 0.580, 65.00, 37.70, 1, 'wechat', 2, '2026-05-30 12:00:00'),
('ORD20260530007', 5, '黄瓜', 2.000, 4.50, 9.00, 1, 'cash', 3, '2026-05-30 14:15:00'),
('ORD20260530008', 12, '草莓', 0.800, 25.00, 20.00, 1, 'alipay', 2, '2026-05-30 15:30:00'),
('ORD20260530009', 19, '基围虾', 0.650, 45.00, 29.25, 0, 'wechat', 3, '2026-05-30 16:00:00'),
-- 昨天的数据
('ORD20260529001', 1, '苹果', 1.800, 8.50, 15.30, 1, 'wechat', 2, '2026-05-29 08:20:00'),
('ORD20260529002', 4, '土豆', 3.500, 3.50, 12.25, 1, 'cash', 3, '2026-05-29 09:00:00'),
('ORD20260529003', 10, '橙子', 2.100, 9.80, 20.58, 1, 'alipay', 2, '2026-05-29 10:30:00'),
('ORD20260529004', 17, '鸡胸肉', 1.200, 18.00, 21.60, 1, 'wechat', 3, '2026-05-29 11:15:00'),
('ORD20260529005', 6, '胡萝卜', 2.800, 3.80, 10.64, 1, 'cash', 2, '2026-05-29 13:00:00'),
('ORD20260529006', 13, '西瓜', 5.200, 2.80, 14.56, 1, 'alipay', 3, '2026-05-29 14:30:00'),
('ORD20260529007', 20, '鸡蛋', 1.500, 12.00, 18.00, 1, 'wechat', 2, '2026-05-29 16:00:00'),
('ORD20260529008', 8, '青椒', 1.000, 6.00, 6.00, 1, 'cash', 3, '2026-05-29 17:30:00'),
-- 前天
('ORD20260528001', 14, '芒果', 1.500, 12.00, 18.00, 1, 'wechat', 2, '2026-05-28 09:00:00'),
('ORD20260528002', 18, '草鱼', 1.800, 14.00, 25.20, 1, 'alipay', 3, '2026-05-28 10:30:00'),
('ORD20260528003', 9, '茄子', 2.200, 5.50, 12.10, 1, 'cash', 2, '2026-05-28 11:00:00'),
('ORD20260528004', 7, '白菜', 3.000, 2.20, 6.60, 1, 'wechat', 3, '2026-05-28 14:00:00'),
('ORD20260528005', 15, '猪肉', 1.100, 28.00, 30.80, 1, 'alipay', 2, '2026-05-28 15:30:00'),
('ORD20260528006', 1, '苹果', 2.500, 8.50, 21.25, 1, 'wechat', 3, '2026-05-28 16:00:00'),
-- 更早的数据（模拟7天趋势）
('ORD20260527001', 2, '香蕉', 2.800, 5.80, 16.24, 1, 'wechat', 2, '2026-05-27 09:00:00'),
('ORD20260527002', 16, '牛肉', 0.750, 65.00, 48.75, 1, 'alipay', 3, '2026-05-27 11:00:00'),
('ORD20260527003', 3, '西红柿', 2.000, 6.20, 12.40, 1, 'cash', 2, '2026-05-27 14:00:00'),
('ORD20260527004', 11, '葡萄', 0.900, 15.00, 13.50, 1, 'wechat', 3, '2026-05-27 16:00:00'),
('ORD20260526001', 5, '黄瓜', 1.800, 4.50, 8.10, 1, 'cash', 2, '2026-05-26 08:30:00'),
('ORD20260526002', 19, '基围虾', 0.500, 45.00, 22.50, 1, 'alipay', 3, '2026-05-26 10:00:00'),
('ORD20260526003', 12, '草莓', 1.000, 25.00, 25.00, 1, 'wechat', 2, '2026-05-26 13:00:00'),
('ORD20260526004', 4, '土豆', 4.000, 3.50, 14.00, 1, 'cash', 3, '2026-05-26 15:00:00'),
('ORD20260525001', 15, '猪肉', 1.500, 28.00, 42.00, 1, 'wechat', 2, '2026-05-25 09:00:00'),
('ORD20260525002', 10, '橙子', 3.000, 9.80, 29.40, 1, 'alipay', 3, '2026-05-25 11:00:00'),
('ORD20260525003', 20, '鸡蛋', 2.000, 12.00, 24.00, 1, 'cash', 2, '2026-05-25 14:00:00'),
('ORD20260524001', 1, '苹果', 3.200, 8.50, 27.20, 1, 'wechat', 3, '2026-05-24 08:00:00'),
('ORD20260524002', 17, '鸡胸肉', 1.800, 18.00, 32.40, 1, 'alipay', 2, '2026-05-24 10:00:00'),
('ORD20260524003', 6, '胡萝卜', 2.500, 3.80, 9.50, 1, 'cash', 3, '2026-05-24 13:00:00'),
('ORD20260524004', 13, '西瓜', 6.000, 2.80, 16.80, 1, 'wechat', 2, '2026-05-24 15:00:00'),
('ORD20260523001', 14, '芒果', 2.000, 12.00, 24.00, 1, 'alipay', 3, '2026-05-23 09:00:00'),
('ORD20260523002', 8, '青椒', 1.500, 6.00, 9.00, 1, 'cash', 2, '2026-05-23 11:00:00'),
('ORD20260523003', 18, '草鱼', 2.000, 14.00, 28.00, 1, 'wechat', 3, '2026-05-23 14:00:00');

-- 模拟告警数据（近7天，覆盖多种告警类型）
INSERT INTO alarms (alarm_type, risk_score, weight_data, capture_img, sensor_data, description, status, operator_id, created_at) VALUES
('underweight', 75.50, 0.850, '/captures/alarm_001.jpg', '{"w":0.85,"v":"apple","d":15,"m":1,"r":1}', '称重不足：苹果实际重量0.85kg低于预期', 1, 1, '2026-05-30 09:20:00'),
('hand_cover', 88.00, 1.200, '/captures/alarm_002.jpg', '{"w":1.20,"v":"unknown","d":5,"m":1,"r":0}', '遮挡秤盘：检测到手部遮挡行为', 0, 0, '2026-05-30 14:30:00'),
('rfid_mismatch', 92.30, 2.500, '/captures/alarm_003.jpg', '{"w":2.50,"v":"banana","d":20,"m":0,"r":0}', 'RFID不匹配：商品标签与识别结果不一致', 1, 1, '2026-05-29 10:15:00'),
('overweight', 65.00, 3.800, '/captures/alarm_004.jpg', '{"w":3.80,"v":"potato","d":18,"m":1,"r":1}', '超重异常：土豆重量超出合理范围', 2, 1, '2026-05-29 15:45:00'),
('foreign_object', 70.20, 1.500, '/captures/alarm_005.jpg', '{"w":1.50,"v":"tomato","d":12,"m":1,"r":1}', '异物检测：秤盘上检测到非商品物体', 1, 1, '2026-05-28 11:00:00'),
('multi_modal', 95.00, 0.500, '/captures/alarm_006.jpg', '{"w":0.50,"v":"grape","d":3,"m":1,"r":0}', '多模态告警：WVDMR五维融合检测到高风险作弊', 0, 0, '2026-05-28 16:30:00'),
('underweight', 60.00, 1.100, '/captures/alarm_007.jpg', '{"w":1.10,"v":"chicken","d":22,"m":1,"r":1}', '称重不足：鸡胸肉重量偏低', 1, 1, '2026-05-27 09:30:00'),
('hand_cover', 82.50, 2.000, '/captures/alarm_008.jpg', '{"w":2.00,"v":"unknown","d":8,"m":1,"r":0}', '遮挡秤盘：异常遮挡行为', 1, 1, '2026-05-27 14:00:00'),
('rfid_mismatch', 90.00, 1.800, '/captures/alarm_009.jpg', '{"w":1.80,"v":"orange","d":15,"m":0,"r":0}', 'RFID不匹配：标签与商品不符', 2, 1, '2026-05-26 10:00:00'),
('overweight', 55.00, 5.200, '/captures/alarm_010.jpg', '{"w":5.20,"v":"watermelon","d":25,"m":1,"r":1}', '超重异常：西瓜重量异常', 1, 1, '2026-05-26 15:00:00'),
('foreign_object', 78.00, 0.900, '/captures/alarm_011.jpg', '{"w":0.90,"v":"strawberry","d":10,"m":1,"r":1}', '异物检测：检测到异物', 0, 0, '2026-05-25 11:00:00'),
('multi_modal', 85.00, 1.300, '/captures/alarm_012.jpg', '{"w":1.30,"v":"fish","d":6,"m":1,"r":0}', '多模态告警：综合风险评分过高', 1, 1, '2026-05-25 16:00:00'),
('underweight', 72.00, 0.700, '/captures/alarm_013.jpg', '{"w":0.70,"v":"shrimp","d":20,"m":1,"r":1}', '称重不足：基围虾重量不足', 1, 1, '2026-05-24 09:00:00'),
('hand_cover', 86.00, 1.600, '/captures/alarm_014.jpg', '{"w":1.60,"v":"unknown","d":4,"m":1,"r":0}', '遮挡秤盘：持续遮挡行为', 0, 0, '2026-05-24 14:00:00'),
('rfid_mismatch', 88.50, 2.200, '/captures/alarm_015.jpg', '{"w":2.20,"v":"beef","d":12,"m":0,"r":0}', 'RFID不匹配：牛肉标签异常', 1, 1, '2026-05-23 10:00:00');

-- 模拟环境监测数据（近24小时，每小时一条）
INSERT INTO environment (temperature, humidity, device_id, created_at) VALUES
(22.50, 65.00, 'K1_MAIN', '2026-05-30 00:00:00'),
(22.30, 65.50, 'K1_MAIN', '2026-05-30 01:00:00'),
(22.10, 66.00, 'K1_MAIN', '2026-05-30 02:00:00'),
(21.90, 66.50, 'K1_MAIN', '2026-05-30 03:00:00'),
(21.80, 67.00, 'K1_MAIN', '2026-05-30 04:00:00'),
(22.00, 66.80, 'K1_MAIN', '2026-05-30 05:00:00'),
(22.50, 66.00, 'K1_MAIN', '2026-05-30 06:00:00'),
(23.00, 65.00, 'K1_MAIN', '2026-05-30 07:00:00'),
(23.80, 63.50, 'K1_MAIN', '2026-05-30 08:00:00'),
(24.50, 62.00, 'K1_MAIN', '2026-05-30 09:00:00'),
(25.20, 60.50, 'K1_MAIN', '2026-05-30 10:00:00'),
(25.80, 59.00, 'K1_MAIN', '2026-05-30 11:00:00'),
(26.30, 58.00, 'K1_MAIN', '2026-05-30 12:00:00'),
(26.50, 57.50, 'K1_MAIN', '2026-05-30 13:00:00'),
(26.20, 58.50, 'K1_MAIN', '2026-05-30 14:00:00'),
(25.80, 60.00, 'K1_MAIN', '2026-05-30 15:00:00'),
(25.30, 61.50, 'K1_MAIN', '2026-05-30 16:00:00'),
(24.80, 63.00, 'K1_MAIN', '2026-05-30 17:00:00');

-- 登录日志测试数据
INSERT INTO login_logs (user_id, username, login_ip, login_time, logout_time, status) VALUES
(1, 'admin', '192.168.1.100', '2026-05-30 08:00:00', NULL, 1),
(2, 'operator1', '192.168.1.101', '2026-05-30 08:05:00', NULL, 1),
(3, 'operator2', '192.168.1.102', '2026-05-30 08:10:00', NULL, 1),
(1, 'admin', '192.168.1.100', '2026-05-29 08:00:00', '2026-05-29 18:00:00', 1),
(2, 'operator1', '192.168.1.101', '2026-05-29 08:15:00', '2026-05-29 17:30:00', 1),
(0, 'hacker', '10.0.0.1', '2026-05-29 03:00:00', NULL, 0),
(1, 'admin', '192.168.1.100', '2026-05-28 08:00:00', '2026-05-28 18:00:00', 1),
(4, 'manager', '192.168.1.103', '2026-05-28 09:00:00', '2026-05-28 17:00:00', 1);

-- 操作日志测试数据
INSERT INTO operation_logs (user_id, username, action, target, detail, ip, created_at) VALUES
(1, 'admin', 'add', 'goods', '新增商品：草莓，单价25.00元/kg', '192.168.1.100', '2026-05-30 08:30:00'),
(1, 'admin', 'edit', 'goods', '修改商品：苹果 价格调整 8.00→8.50', '192.168.1.100', '2026-05-30 09:00:00'),
(1, 'admin', 'add', 'user', '新增操作员：operator2', '192.168.1.100', '2026-05-29 10:00:00'),
(1, 'admin', 'export', 'orders', '导出订单数据：2026-05-29', '192.168.1.100', '2026-05-29 18:00:00'),
(4, 'manager', 'generate', 'report', '生成日报：2026-05-28', '192.168.1.103', '2026-05-28 17:30:00'),
(1, 'admin', 'delete', 'goods', '下架商品：测试商品', '192.168.1.100', '2026-05-27 14:00:00');

-- 日报表测试数据
INSERT INTO daily_reports (report_date, total_sales, order_count, alarm_count, top_goods, peak_hour, avg_temperature, avg_humidity, ai_summary, created_at) VALUES
('2026-05-29', 203.47, 8, 2, '苹果,牛肉,鸡胸肉', '11:00-12:00', 24.50, 62.30, '今日营业额较昨日下降12%，水果类商品销量下滑明显，建议加大促销力度。', '2026-05-29 18:00:00'),
('2026-05-28', 132.95, 6, 2, '芒果,猪肉,草鱼', '15:00-16:00', 25.10, 60.80, '今日客流平稳，肉类商品表现突出，建议保持库存水平。', '2026-05-28 18:00:00'),
('2026-05-27', 90.89, 4, 2, '牛肉,香蕉,葡萄', '11:00-12:00', 23.80, 64.50, '今日订单量偏低，可能受天气影响，建议明日增加引流商品。', '2026-05-27 18:00:00'),
('2026-05-26', 69.60, 4, 2, '草莓,黄瓜,基围虾', '13:00-14:00', 24.20, 63.00, '今日客流较少，高端商品占比提升，客单价表现良好。', '2026-05-26 18:00:00'),
('2026-05-25', 95.40, 3, 2, '猪肉,橙子,鸡蛋', '09:00-10:00', 25.00, 61.50, '今日订单集中在上午，建议调整早间商品陈列。', '2026-05-25 18:00:00'),
('2026-05-24', 85.90, 4, 2, '苹果,鸡胸肉,西瓜', '08:00-09:00', 24.80, 62.00, '今日运营正常，无异常情况，商品结构合理。', '2026-05-24 18:00:00'),
('2026-05-23', 61.00, 3, 1, '芒果,青椒,草鱼', '14:00-15:00', 23.50, 65.00, '今日整体表现一般，水产类商品受欢迎，建议增加品种。', '2026-05-23 18:00:00');

-- ============================================================
-- 初始化完成
-- ============================================================
SELECT 'SmartRetail-AI Web管理端数据库初始化完成' AS status;

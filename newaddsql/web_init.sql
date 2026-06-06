-- ============================================================
-- SmartRetail-AI Web 管理端 新增表与初始化数据
-- 数据库: MySQL 5.7+ / 8.0+
-- 执行: mysql -u root -p intelligent_weight_db < web_init.sql
-- 说明: 与原有表(goods/orders/alarms/environment/users)共存
-- ============================================================

USE intelligent_weight_db;

-- ============================================================
-- 1. 登录日志表 login_logs
-- ============================================================
CREATE TABLE IF NOT EXISTS login_logs (
    id          INT AUTO_INCREMENT PRIMARY KEY COMMENT '日志ID',
    user_id     INT             NOT NULL COMMENT '用户ID',
    username    VARCHAR(50)     NOT NULL COMMENT '用户名',
    login_ip    VARCHAR(50)     DEFAULT '' COMMENT '登录IP',
    login_time  DATETIME        DEFAULT CURRENT_TIMESTAMP COMMENT '登录时间',
    logout_time DATETIME        DEFAULT NULL COMMENT '注销时间',
    status      TINYINT         DEFAULT 1 COMMENT '1-成功 0-失败',
    INDEX idx_user_id (user_id),
    INDEX idx_login_time (login_time)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='登录日志表';

-- ============================================================
-- 2. 操作日志表 operation_logs
-- ============================================================
CREATE TABLE IF NOT EXISTS operation_logs (
    id          INT AUTO_INCREMENT PRIMARY KEY COMMENT '日志ID',
    user_id     INT             NOT NULL COMMENT '操作员ID',
    username    VARCHAR(50)     NOT NULL COMMENT '用户名',
    action      VARCHAR(100)    NOT NULL COMMENT '操作类型',
    target      VARCHAR(100)    DEFAULT '' COMMENT '操作对象',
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
    advice_type     VARCHAR(50)     NOT NULL COMMENT '建议类型: full/sales/stock',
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
-- 初始化测试数据
-- ============================================================

-- 登录日志测试数据
INSERT INTO login_logs (user_id, username, login_ip, login_time, status) VALUES
(1, 'admin', '192.168.1.100', '2026-05-30 08:00:00', 1),
(1, 'admin', '192.168.1.100', '2026-05-29 09:15:00', 1),
(1, 'admin', '192.168.1.100', '2026-05-28 08:30:00', 1),
(1, 'admin', '192.168.1.101', '2026-05-27 10:00:00', 0);

-- 操作日志测试数据
INSERT INTO operation_logs (user_id, username, action, target, detail, ip, created_at) VALUES
(1, 'admin', '新增商品', 'goods', '新增商品: 苹果, 单价: 8.50元/kg', '192.168.1.100', '2026-05-30 08:05:00'),
(1, 'admin', '编辑商品', 'goods', '修改商品ID=1单价: 8.00 → 8.50', '192.168.1.100', '2026-05-30 08:10:00'),
(1, 'admin', '处理告警', 'alarms', '处理告警ID=1, 状态: 已处理', '192.168.1.100', '2026-05-30 09:30:00'),
(1, 'admin', '生成AI报告', 'ai', '生成经营分析报告', '192.168.1.100', '2026-05-30 10:00:00');

-- AI建议测试数据
INSERT INTO ai_advice_logs (advice_type, request_data, response_data, model, created_at) VALUES
('full', '{"sales_amount":12450,"order_count":86,"alarm_count":3}',
 '{"replenish":"西红柿库存不足建议补货","pricing":"下午香蕉降价促销","staffing":"晚高峰增派人手","risk_control":"早市加强巡查"}',
 'deepseek-chat', '2026-05-30 10:00:00'),
('full', '{"sales_amount":9800,"order_count":62,"alarm_count":5}',
 '{"replenish":"土豆库存充足无需补货","pricing":"苹果定价合理","staffing":"午间客流平稳","risk_control":"近期换货异常增多需关注"}',
 'deepseek-chat', '2026-05-29 10:00:00');

-- 日报测试数据
INSERT INTO daily_reports (report_date, total_sales, order_count, alarm_count, top_goods, peak_hour, avg_temperature, avg_humidity) VALUES
('2026-05-30', 12450.00, 86, 3, '苹果,香蕉,西红柿', '17:00-19:00', 26.5, 65.2),
('2026-05-29', 9800.00, 62, 5, '西红柿,苹果,土豆', '18:00-20:00', 25.8, 68.1),
('2026-05-28', 11200.00, 74, 2, '苹果,西红柿,香蕉', '17:00-19:00', 27.1, 62.5),
('2026-05-27', 10500.00, 68, 4, '香蕉,苹果,土豆', '16:00-18:00', 26.0, 64.8),
('2026-05-26', 13200.00, 92, 1, '苹果,西红柿,香蕉', '17:00-19:00', 25.5, 66.3),
('2026-05-25', 8900.00, 55, 6, '西红柿,土豆,苹果', '11:00-13:00', 28.2, 58.9),
('2026-05-24', 11800.00, 78, 3, '苹果,香蕉,西红柿', '17:00-19:00', 26.8, 63.7);

-- ============================================================
-- 初始化完成
-- ============================================================
SELECT 'Web管理端数据初始化完成' AS status;

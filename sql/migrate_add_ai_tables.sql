-- ============================================================
-- SmartRetail-AI 数据库迁移脚本
-- 用途：为已有数据库添加 AI 决策页面所需的表和字段
-- 执行方式：mysql -u root -p < migrate_add_ai_tables.sql
-- ============================================================

USE intelligent_weight_db;

-- 1. 给 goods 表添加 stock 列（如果不存在）
SET @col_exists = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS 
    WHERE TABLE_SCHEMA = 'intelligent_weight_db' AND TABLE_NAME = 'goods' AND COLUMN_NAME = 'stock');
SET @sql = IF(@col_exists = 0,
    'ALTER TABLE goods ADD COLUMN stock DECIMAL(10,3) DEFAULT 0 COMMENT ''库存数量'' AFTER barcode',
    'SELECT ''stock column already exists'' AS status');
PREPARE stmt FROM @sql;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

-- 2. 创建 AI 建议日志表（如果不存在）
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

-- 3. 创建经营日报表（如果不存在）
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

-- 4. 插入手动商品占位记录（id=0），解决 orders 表外键约束问题
-- 先删除可能存在的 id=0 记录，再插入
INSERT IGNORE INTO goods (id, name, price, category, unit, barcode, stock, status) 
VALUES (0, '手动添加商品', 0.00, '其他', 'kg', '', 0, 1);

-- 确认迁移结果
SELECT '迁移完成：ai_advice_logs + daily_reports + goods.stock' AS status;

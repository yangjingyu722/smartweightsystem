-- ============================================================
-- 数据库迁移: 为 orders 表添加 quantity 和 unit 列
-- 适用于已存在的数据库，不会影响已有数据
-- ============================================================

USE intelligent_weight_db;

-- 检查并添加 quantity 列
SET @col_exists = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS 
    WHERE TABLE_SCHEMA = 'intelligent_weight_db' AND TABLE_NAME = 'orders' AND COLUMN_NAME = 'quantity');
SET @sql = IF(@col_exists = 0, 
    'ALTER TABLE orders ADD COLUMN quantity INT DEFAULT 1 COMMENT ''数量(计件商品=个数, 称重商品=称重次数)''',
    'SELECT ''quantity 列已存在'' AS msg');
PREPARE stmt FROM @sql;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

-- 检查并添加 unit 列
SET @col_exists = (SELECT COUNT(*) FROM INFORMATION_SCHEMA.COLUMNS 
    WHERE TABLE_SCHEMA = 'intelligent_weight_db' AND TABLE_NAME = 'orders' AND COLUMN_NAME = 'unit');
SET @sql = IF(@col_exists = 0, 
    'ALTER TABLE orders ADD COLUMN unit VARCHAR(10) DEFAULT ''kg'' COMMENT ''计价单位: kg=称重, 个=计件''',
    'SELECT ''unit 列已存在'' AS msg');
PREPARE stmt FROM @sql;
EXECUTE stmt;
DEALLOCATE PREPARE stmt;

SELECT 'orders 表迁移完成' AS status;

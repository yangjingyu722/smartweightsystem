-- ============================================================
-- 更新所有数据以匹配 AI 模型识别的水果
-- 模型可识别: apple, banana, orange, pear, grape
-- ============================================================

USE intelligent_weight_db;

-- ============================================================
-- 1. 更新商品表
-- ============================================================

-- 查看当前商品数据
SELECT '=== 当前商品数据 ===' AS info;
SELECT id, name, price, category FROM goods;

-- 更新 ID=3 的西红柿为橙子
UPDATE goods SET
    name = '橙子',
    price = 7.80,
    category = '水果',
    image_path = '/res/images/orange.png',
    barcode = '6901234567003'
WHERE id = 3;

-- 更新 ID=4 的土豆为梨
UPDATE goods SET
    name = '梨',
    price = 6.50,
    category = '水果',
    image_path = '/res/images/pear.png',
    barcode = '6901234567004'
WHERE id = 4;

-- 添加葡萄（ID=5）
INSERT IGNORE INTO goods (id, name, price, category, unit, image_path, barcode) VALUES
(5, '葡萄', 12.80, '水果', 'kg', '/res/images/grape.png', '6901234567005');

-- ============================================================
-- 2. 更新日报表中的商品名称引用
-- ============================================================

-- 更新日报表中的热销商品（将西红柿改为橙子，土豆改为梨）
UPDATE daily_reports SET
    top_goods = REPLACE(top_goods, '西红柿', '橙子')
WHERE top_goods LIKE '%西红柿%';

UPDATE daily_reports SET
    top_goods = REPLACE(top_goods, '土豆', '梨')
WHERE top_goods LIKE '%土豆%';

-- ============================================================
-- 3. 更新 AI 建议日志中的商品名称引用
-- ============================================================

UPDATE ai_advice_logs SET
    request_data = REPLACE(request_data, '西红柿', '橙子')
WHERE request_data LIKE '%西红柿%';

UPDATE ai_advice_logs SET
    response_data = REPLACE(response_data, '西红柿', '橙子')
WHERE response_data LIKE '%西红柿%';

UPDATE ai_advice_logs SET
    request_data = REPLACE(request_data, '土豆', '梨')
WHERE request_data LIKE '%土豆%';

UPDATE ai_advice_logs SET
    response_data = REPLACE(response_data, '土豆', '梨')
WHERE response_data LIKE '%土豆%';

-- ============================================================
-- 4. 更新操作日志中的商品名称引用
-- ============================================================

UPDATE operation_logs SET
    detail = REPLACE(detail, '西红柿', '橙子')
WHERE detail LIKE '%西红柿%';

UPDATE operation_logs SET
    detail = REPLACE(detail, '土豆', '梨')
WHERE detail LIKE '%土豆%';

-- ============================================================
-- 5. 验证更新结果
-- ============================================================

SELECT '=== 更新后的商品数据 ===' AS info;
SELECT id, name, price, category, image_path FROM goods ORDER BY id;

SELECT '=== 模型与数据库映射关系 ===' AS info;
SELECT 'apple (class_id=0) -> goods_id=1 苹果 ¥8.50/kg' AS mapping
UNION ALL
SELECT 'banana (class_id=1) -> goods_id=2 香蕉 ¥5.80/kg'
UNION ALL
SELECT 'orange (class_id=2) -> goods_id=3 橙子 ¥7.80/kg'
UNION ALL
SELECT 'pear (class_id=3) -> goods_id=4 梨 ¥6.50/kg'
UNION ALL
SELECT 'grape (class_id=4) -> goods_id=5 葡萄 ¥12.80/kg';

-- 验证日报表更新
SELECT '=== 更新后的日报表 ===' AS info;
SELECT report_date, top_goods FROM daily_reports ORDER BY report_date DESC LIMIT 3;

SELECT '=== 数据更新完成 ===' AS status;

-- ============================================================
-- 更新商品数据以匹配 AI 模型识别的水果
-- 模型可识别: apple, banana, orange, pear, grape
-- ============================================================

USE intelligent_weight_db;

-- 查看当前商品数据
SELECT '当前商品数据:' AS info;
SELECT id, name, price, category FROM goods;

-- ============================================================
-- 方案1: 更新现有商品，将西红柿改为橙子，土豆改为梨
-- ============================================================

-- 将 ID=3 的西红柿改为橙子
UPDATE goods SET
    name = '橙子',
    price = 7.80,
    category = '水果',
    image_path = '/res/images/orange.png',
    barcode = '6901234567003'
WHERE id = 3;

-- 将 ID=4 的土豆改为梨
UPDATE goods SET
    name = '梨',
    price = 6.50,
    category = '水果',
    image_path = '/res/images/pear.png',
    barcode = '6901234567004'
WHERE id = 4;

-- ============================================================
-- 添加葡萄（模型可识别的第5种水果）
-- ============================================================
INSERT IGNORE INTO goods (id, name, price, category, unit, image_path, barcode) VALUES
(5, '葡萄', 12.80, '水果', 'kg', '/res/images/grape.png', '6901234567005');

-- ============================================================
-- 验证更新后的商品数据
-- ============================================================
SELECT '更新后的商品数据:' AS info;
SELECT id, name, price, category FROM goods ORDER BY id;

-- ============================================================
-- 映射关系确认
-- ============================================================
SELECT '模型与数据库映射关系:' AS info;
SELECT '模型 apple (id=0) -> 数据库 id=1 苹果' AS mapping
UNION ALL
SELECT '模型 banana (id=1) -> 数据库 id=2 香蕉'
UNION ALL
SELECT '模型 orange (id=2) -> 数据库 id=3 橙子'
UNION ALL
SELECT '模型 pear (id=3) -> 数据库 id=4 梨'
UNION ALL
SELECT '模型 grape (id=4) -> 数据库 id=5 葡萄';

SELECT '商品数据更新完成' AS status;

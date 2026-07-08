-- 修复商品表数据（编码问题 + 与AI模型映射对齐）
USE intelligent_weight_db;

-- 更新商品名称和价格（使用 UPDATE 避免外键冲突）
UPDATE goods SET name='苹果', price=8.50, category='水果', barcode='6901234567001' WHERE id=1;
UPDATE goods SET name='香蕉', price=5.80, category='水果', barcode='6901234567002' WHERE id=2;
UPDATE goods SET name='橙子', price=7.80, category='水果', barcode='6901234567003' WHERE id=3;
UPDATE goods SET name='梨', price=6.50, category='水果', barcode='6901234567004' WHERE id=4;
UPDATE goods SET name='葡萄', price=12.80, category='水果', barcode='6901234567005' WHERE id=5;
UPDATE goods SET name='西红柿', price=6.20, category='蔬菜', barcode='6901234567006' WHERE id=6;
UPDATE goods SET name='土豆', price=3.50, category='蔬菜', barcode='6901234567007' WHERE id=7;
UPDATE goods SET name='西瓜', price=2.80, category='水果', barcode='6901234567008' WHERE id=8;
UPDATE goods SET name='草莓', price=18.00, category='水果', barcode='6901234567009' WHERE id=9;
UPDATE goods SET name='猕猴桃', price=15.00, category='水果', barcode='6901234567010' WHERE id=10;

-- 更新订单中的商品名（使用 JOIN 更新冗余字段）
UPDATE orders o JOIN goods g ON o.goods_id = g.id SET o.goods_name = g.name;

-- 验证
SELECT id, name, price FROM goods ORDER BY id;

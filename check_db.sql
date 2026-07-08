-- 检查是否有订单引用 id>10 的商品
SELECT COUNT(1) AS cnt FROM orders WHERE goods_id > 10;
-- 删除多余的乱码商品（无外键引用）
DELETE FROM goods WHERE id > 10;
-- 验证
SELECT id, name, price FROM goods ORDER BY id;

# 水果映射更新总结

## 问题描述

原来数据库中的商品与模型识别的水果不一致：
- 数据库：苹果、香蕉、**西红柿**、**土豆**
- 模型识别：苹果、香蕉、**橙子**、**梨**、**葡萄**

导致识别橙子时显示西红柿，识别梨时显示土豆。

## 解决方案

### 1. 更新数据库商品数据

将西红柿改为橙子，土豆改为梨，添加葡萄。

### 2. 更新模型映射

修改 `ai_models/fruit_classifier.py` 中的 GOODS_IDS：

```python
GOODS_IDS = {
    0: 1,   # apple -> 苹果 (id=1)
    1: 2,   # banana -> 香蕉 (id=2)
    2: 3,   # orange -> 橙子 (id=3)
    3: 4,   # pear -> 梨 (id=4)
    4: 5    # grape -> 葡萄 (id=5)
}
```

## 更新后的映射关系

| Class ID | 英文名称 | 中文名称 | 商品 ID | 价格 (元/kg) |
|----------|----------|----------|---------|-------------|
| 0 | apple | 苹果 | 1 | 8.50 |
| 1 | banana | 香蕉 | 2 | 5.80 |
| 2 | orange | 橙子 | 3 | 7.80 |
| 3 | pear | 梨 | 4 | 6.50 |
| 4 | grape | 葡萄 | 5 | 12.80 |

## 在开发板上执行

### 步骤 1: 同步文件

将以下文件复制到开发板：
- `ai_models/fruit_classifier.py`
- `sql/update_all_for_model.sql`

### 步骤 2: 更新数据库

```bash
# 连接到 MySQL
mysql -u root -p intelligent_weight_db

# 执行更新脚本
source sql/update_all_for_model.sql

# 或者手动执行：
UPDATE goods SET name = '橙子', price = 7.80, category = '水果' WHERE id = 3;
UPDATE goods SET name = '梨', price = 6.50, category = '水果' WHERE id = 4;
INSERT INTO goods (id, name, price, category, unit, image_path, barcode) VALUES
(5, '葡萄', 12.80, '水果', 'kg', '/res/images/grape.png', '6901234567005');

# 验证更新
SELECT id, name, price, category FROM goods ORDER BY id;
```

### 步骤 3: 重新编译 Qt 应用

```bash
cd /path/to/IntelligentWeighingSystem
qmake IntelligentWeighingSystem.pro
make clean
make
```

### 步骤 4: 验证映射

```bash
# 验证模型映射
python verify_mapping.py

# 测试识别功能
python test_full_flow.py
```

## 验证结果

运行 `verify_mapping.py` 的输出：

```
[SUCCESS] 所有检查通过!

模型与数据库映射关系:
  apple (class_id=0) -> goods_id=1 苹果 8.50/kg
  banana (class_id=1) -> goods_id=2 香蕉 5.80/kg
  orange (class_id=2) -> goods_id=3 橙子 7.80/kg
  pear (class_id=3) -> goods_id=4 梨 6.50/kg
  grape (class_id=4) -> goods_id=5 葡萄 12.80/kg
```

## 预期效果

### 识别苹果
- 模型识别：apple (class_id=0)
- 数据库查询：goods_id=1
- 显示结果：苹果 ¥8.50/kg

### 识别橙子
- 模型识别：orange (class_id=2)
- 数据库查询：goods_id=3
- 显示结果：橙子 ¥7.80/kg

### 识别梨
- 模型识别：pear (class_id=3)
- 数据库查询：goods_id=4
- 显示结果：梨 ¥6.50/kg

### 识别葡萄
- 模型识别：grape (class_id=4)
- 数据库查询：goods_id=5
- 显示结果：葡萄 ¥12.80/kg

## 修改的文件

| 文件 | 修改内容 |
|------|----------|
| `ai_models/fruit_classifier.py` | 更新 GOODS_IDS 映射 |
| `sql/update_all_for_model.sql` | 新增：更新数据库的 SQL 脚本 |
| `newaddsql/web_init.sql` | 更新测试数据中的商品名称 |
| `verify_mapping.py` | 新增：验证映射的脚本 |
| `MODEL_DATABASE_MAPPING.md` | 新增：映射说明文档 |

## 故障排除

### 问题：识别橙子但显示西红柿

**原因**：数据库未更新

**解决**：
```sql
UPDATE goods SET name = '橙子', price = 7.80 WHERE id = 3;
```

### 问题：识别葡萄但显示未知

**原因**：数据库中没有葡萄

**解决**：
```sql
INSERT INTO goods (id, name, price, category) VALUES (5, '葡萄', 12.80, '水果');
```

### 问题：价格显示不正确

**解决**：
```sql
SELECT id, name, price FROM goods;
UPDATE goods SET price = 新价格 WHERE id = 对应ID;
```

---

**更新状态**: ✅ 完成
**验证状态**: ✅ 通过
**最后更新**: 2026-06-30

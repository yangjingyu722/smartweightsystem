# 模型与数据库映射说明

## 概述

本文档说明 AI 模型识别的水果与数据库商品的对应关系，确保识别结果能正确显示。

## 模型识别的水果

水果分类模型 (`ai-models/fruit-classifier/new_by.onnx`) 可以识别以下 5 种水果：

| Class ID | 英文名称 | 中文名称 |
|----------|----------|----------|
| 0 | apple | 苹果 |
| 1 | banana | 香蕉 |
| 2 | orange | 橙子 |
| 3 | pear | 梨 |
| 4 | grape | 葡萄 |

## 数据库商品表 (goods)

| ID | 名称 | 单价 (元/kg) | 分类 | 条形码 |
|----|------|-------------|------|--------|
| 1 | 苹果 | 8.50 | 水果 | 6901234567001 |
| 2 | 香蕉 | 5.80 | 水果 | 6901234567002 |
| 3 | 橙子 | 7.80 | 水果 | 6901234567003 |
| 4 | 梨 | 6.50 | 水果 | 6901234567004 |
| 5 | 葡萄 | 12.80 | 水果 | 6901234567005 |

## 映射关系

在 `ai_models/fruit_classifier.py` 中定义了映射关系：

```python
# 商品ID映射（与数据库 goods 表 id 对应）
GOODS_IDS = {
    0: 1,   # apple -> 苹果 (id=1)
    1: 2,   # banana -> 香蕉 (id=2)
    2: 3,   # orange -> 橙子 (id=3)
    3: 4,   # pear -> 梨 (id=4)
    4: 5    # grape -> 葡萄 (id=5)
}
```

## 识别流程

```
摄像头捕获帧
     ↓
vision_daemon 推理
     ↓
返回识别结果 (JSON)
{
    "goods_id": 3,        # 对应数据库 goods.id
    "goods_name": "orange",
    "goods_name_cn": "橙子",
    "confidence": 0.95,
    "category": "fruit"
}
     ↓
CheckoutService 根据 goods_id 查询数据库
     ↓
显示商品名称和价格
```

## 更新数据库

如果数据库中的商品与模型不一致，需要执行更新脚本：

```bash
# 连接到 MySQL
mysql -u root -p intelligent_weight_db

# 执行更新脚本
source sql/update_all_for_model.sql
```

或者手动更新：

```sql
-- 更新西红柿为橙子
UPDATE goods SET
    name = '橙子',
    price = 7.80,
    category = '水果',
    image_path = '/res/images/orange.png',
    barcode = '6901234567003'
WHERE id = 3;

-- 更新土豆为梨
UPDATE goods SET
    name = '梨',
    price = 6.50,
    category = '水果',
    image_path = '/res/images/pear.png',
    barcode = '6901234567004'
WHERE id = 4;

-- 添加葡萄
INSERT INTO goods (id, name, price, category, unit, image_path, barcode) VALUES
(5, '葡萄', 12.80, '水果', 'kg', '/res/images/grape.png', '6901234567005');
```

## 验证映射

运行以下命令验证映射是否正确：

```bash
# 测试 vision_daemon 识别
python test_full_flow.py

# 检查数据库
mysql -u root -p intelligent_weight_db -e "SELECT id, name, price FROM goods ORDER BY id;"
```

## 价格配置

如需调整水果价格，修改数据库：

```sql
-- 更新苹果价格
UPDATE goods SET price = 9.00 WHERE id = 1;

-- 更新香蕉价格
UPDATE goods SET price = 6.00 WHERE id = 2;

-- 更新橙子价格
UPDATE goods SET price = 8.00 WHERE id = 3;

-- 更新梨价格
UPDATE goods SET price = 7.00 WHERE id = 4;

-- 更新葡萄价格
UPDATE goods SET price = 15.00 WHERE id = 5;
```

## 添加新水果

如果需要添加新的水果类别：

1. **训练新模型**：收集新水果的图片，训练分类模型
2. **更新 fruit_classifier.py**：
   - 添加新的 CLASS_NAMES
   - 添加新的 CLASS_NAMES_CN
   - 添加新的 GOODS_IDS
3. **更新数据库**：
   - INSERT 新的商品记录
4. **更新 vision_daemon.py**：如果需要特殊的标注逻辑

## 故障排除

### 问题：识别橙子但显示西红柿

**原因**：数据库中 ID=3 的商品是西红柿，不是橙子

**解决**：
```sql
UPDATE goods SET name = '橙子', price = 7.80 WHERE id = 3;
```

### 问题：识别葡萄但显示未知

**原因**：数据库中没有 ID=5 的商品

**解决**：
```sql
INSERT INTO goods (id, name, price, category) VALUES (5, '葡萄', 12.80, '水果');
```

### 问题：价格显示不正确

**原因**：数据库中的价格与预期不符

**解决**：
```sql
SELECT id, name, price FROM goods;
-- 根据需要更新价格
UPDATE goods SET price = 新价格 WHERE id = 对应ID;
```

## 测试数据

### 测试用例

| 测试输入 | 预期识别 | 预期显示 | 预期价格 |
|----------|----------|----------|----------|
| 苹果图片 | apple | 苹果 | ¥8.50/kg |
| 香蕉图片 | banana | 香蕉 | ¥5.80/kg |
| 橙子图片 | orange | 橙子 | ¥7.80/kg |
| 梨图片 | pear | 梨 | ¥6.50/kg |
| 葡萄图片 | grape | 葡萄 | ¥12.80/kg |

### 验证命令

```bash
# 1. 验证模型
python verify_deployment.py

# 2. 测试识别
python test_full_flow.py

# 3. 检查数据库
mysql -u root -p intelligent_weight_db -e "
    SELECT
        g.id,
        g.name,
        g.price,
        g.category
    FROM goods g
    WHERE g.category = '水果'
    ORDER BY g.id;
"
```

---

**最后更新**: 2026-06-30
**版本**: v1.0

#!/usr/bin/env python3
"""
验证模型与数据库的映射关系
"""

import sys
import os

# 添加项目路径
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

def check_model_mapping():
    """检查模型映射配置"""
    print("=" * 60)
    print("1. 检查模型映射配置")
    print("=" * 60)

    try:
        from ai_models.fruit_classifier import FruitClassifier

        print("\n模型类别名称 (CLASS_NAMES):")
        for class_id, name in FruitClassifier.CLASS_NAMES.items():
            name_cn = FruitClassifier.CLASS_NAMES_CN.get(class_id, '未知')
            goods_id = FruitClassifier.GOODS_IDS.get(class_id, 0)
            print(f"  class_id={class_id}: {name} ({name_cn}) -> goods_id={goods_id}")

        return True
    except Exception as e:
        print(f"  [FAIL] 加载失败: {e}")
        return False

def check_expected_mapping():
    """检查预期映射"""
    print("\n" + "=" * 60)
    print("2. 预期映射关系")
    print("=" * 60)

    expected = [
        (0, "apple", "苹果", 1, 8.50),
        (1, "banana", "香蕉", 2, 5.80),
        (2, "orange", "橙子", 3, 7.80),
        (3, "pear", "梨", 4, 6.50),
        (4, "grape", "葡萄", 5, 12.80),
    ]

    print("\nClass ID | 英文名称 | 中文名称 | 商品ID | 价格 (元/kg)")
    print("-" * 60)
    for class_id, name_en, name_cn, goods_id, price in expected:
        print(f"    {class_id}    | {name_en:8s} | {name_cn:4s} |   {goods_id}    |   {price:.2f}")

    return expected

def check_fruit_classifier_mapping():
    """检查 FruitClassifier 的 GOODS_IDS 映射"""
    print("\n" + "=" * 60)
    print("3. 检查 FruitClassifier GOODS_IDS 映射")
    print("=" * 60)

    try:
        from ai_models.fruit_classifier import FruitClassifier

        expected_goods_ids = {
            0: 1,   # apple -> 苹果 (id=1)
            1: 2,   # banana -> 香蕉 (id=2)
            2: 3,   # orange -> 橙子 (id=3)
            3: 4,   # pear -> 梨 (id=4)
            4: 5    # grape -> 葡萄 (id=5)
        }

        actual_goods_ids = FruitClassifier.GOODS_IDS

        print("\n检查 GOODS_IDS 映射:")
        all_correct = True
        for class_id in range(5):
            expected_id = expected_goods_ids.get(class_id)
            actual_id = actual_goods_ids.get(class_id)
            status = "[OK]" if expected_id == actual_id else "[FAIL]"
            if expected_id != actual_id:
                all_correct = False
            print(f"  class_id={class_id}: expected goods_id={expected_id}, actual goods_id={actual_id} {status}")

        if all_correct:
            print("\n[OK] GOODS_IDS 映射正确!")
        else:
            print("\n[FAIL] GOODS_IDS 映射不正确!")

        return all_correct
    except Exception as e:
        print(f"  [FAIL] 检查失败: {e}")
        return False

def main():
    print("\n" + "=" * 60)
    print("模型与数据库映射验证")
    print("=" * 60)

    results = []

    # 检查模型映射配置
    results.append(check_model_mapping())

    # 检查预期映射
    expected = check_expected_mapping()

    # 检查 FruitClassifier GOODS_IDS 映射
    results.append(check_fruit_classifier_mapping())

    # 总结
    print("\n" + "=" * 60)
    print("验证结果总结")
    print("=" * 60)

    if all(results):
        print("\n[SUCCESS] 所有检查通过!")
        print("\n模型与数据库映射关系:")
        print("  apple (class_id=0) -> goods_id=1 苹果 8.50/kg")
        print("  banana (class_id=1) -> goods_id=2 香蕉 5.80/kg")
        print("  orange (class_id=2) -> goods_id=3 橙子 7.80/kg")
        print("  pear (class_id=3) -> goods_id=4 梨 6.50/kg")
        print("  grape (class_id=4) -> goods_id=5 葡萄 12.80/kg")
        print("\n下一步:")
        print("  1. 执行数据库更新脚本: sql/update_all_for_model.sql")
        print("  2. 重新编译 Qt 应用: make clean && make")
        print("  3. 运行测试: python test_full_flow.py")
    else:
        print("\n[FAIL] 部分检查失败!")
        print("\n请检查:")
        print("  1. ai_models/fruit_classifier.py 中的 GOODS_IDS 映射")
        print("  2. 数据库中的商品数据")

    print("=" * 60)

    return 0 if all(results) else 1

if __name__ == "__main__":
    sys.exit(main())

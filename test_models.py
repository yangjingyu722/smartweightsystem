#!/usr/bin/env python3
"""
测试 AI 模型是否正常工作
"""

import sys
import numpy as np
import cv2
from pathlib import Path

# 添加项目路径
sys.path.insert(0, str(Path(__file__).parent))

from ai_models.hand_detector import HandDetector
from ai_models.fruit_classifier import FruitClassifier

def test_models():
    print("=" * 50)
    print("AI 模型测试")
    print("=" * 50)

    # 1. 测试手部检测模型
    print("\n--- 手部检测模型 ---")
    hand_detector = HandDetector()
    print(f"模型路径: {hand_detector.model_path}")
    print(f"模拟模式: {hand_detector.mock_mode}")
    print(f"置信度阈值: {hand_detector.conf_threshold}")

    # 测试黑色图像
    black_img = np.zeros((480, 640, 3), dtype=np.uint8)
    result = hand_detector.detect(black_img)
    print(f"黑色图像检测: {len(result)} 个结果")

    # 测试白色图像
    white_img = np.ones((480, 640, 3), dtype=np.uint8) * 255
    result = hand_detector.detect(white_img)
    print(f"白色图像检测: {len(result)} 个结果")

    # 测试随机噪声图像
    noise_img = np.random.randint(0, 255, (480, 640, 3), dtype=np.uint8)
    result = hand_detector.detect(noise_img)
    print(f"噪声图像检测: {len(result)} 个结果")
    for r in result:
        print(f"  - {r['name']}: conf={r['conf']:.4f}, bbox={r['bbox']}")

    # 2. 测试水果分类模型
    print("\n--- 水果分类模型 ---")
    fruit_classifier = FruitClassifier()
    print(f"模型路径: {fruit_classifier.model_path}")
    print(f"模拟模式: {fruit_classifier.mock_mode}")

    # 测试黑色图像
    result = fruit_classifier.classify(black_img)
    print(f"黑色图像分类: {result['name_cn']} ({result['confidence']:.4f})")

    # 测试白色图像
    result = fruit_classifier.classify(white_img)
    print(f"白色图像分类: {result['name_cn']} ({result['confidence']:.4f})")

    # 测试随机噪声图像
    result = fruit_classifier.classify(noise_img)
    print(f"噪声图像分类: {result['name_cn']} ({result['confidence']:.4f})")

    # 3. 测试摄像头（如果可用）
    print("\n--- 摄像头测试 ---")
    cap = cv2.VideoCapture(0)
    if cap.isOpened():
        ret, frame = cap.read()
        if ret:
            print(f"摄像头读取成功: {frame.shape}")

            # 测试手部检测
            hands = hand_detector.detect(frame)
            print(f"手部检测: {len(hands)} 个结果")

            # 测试水果分类
            fruit = fruit_classifier.classify(frame)
            print(f"水果分类: {fruit['name_cn']} ({fruit['confidence']:.4f})")

            # 保存测试图像
            cv2.imwrite("test_camera.jpg", frame)
            print("摄像头图像已保存: test_camera.jpg")
        else:
            print("摄像头读取失败")
        cap.release()
    else:
        print("摄像头未打开")

    print("\n" + "=" * 50)
    print("测试完成")
    print("=" * 50)

if __name__ == "__main__":
    test_models()

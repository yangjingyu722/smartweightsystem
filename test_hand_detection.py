#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
测试手部检测模型
"""

import sys
import cv2
import numpy as np
from pathlib import Path

# 添加项目路径
sys.path.insert(0, str(Path(__file__).parent))

from ai_models.hand_detector import HandDetector

def test_hand_detection():
    """测试手部检测"""
    print("=" * 60)
    print("手部检测测试")
    print("=" * 60)

    # 初始化检测器
    print("\n1. 初始化手部检测器...")
    detector = HandDetector(conf_threshold=0.3)
    print(f"   模拟模式: {detector.mock_mode}")
    print(f"   置信度阈值: {detector.conf_threshold}")
    print(f"   模型路径: {detector.model_path}")

    if detector.mock_mode:
        print("   警告: 模型未加载，使用模拟模式")
        return

    # 打开摄像头
    print("\n2. 打开摄像头...")
    cap = cv2.VideoCapture(0)
    if not cap.isOpened():
        print("   错误: 无法打开摄像头")
        return

    print("   摄像头已打开")
    print("\n3. 开始检测（按 q 退出）...")
    print("-" * 60)

    frame_count = 0
    detect_count = 0

    while True:
        ret, frame = cap.read()
        if not ret:
            break

        frame_count += 1

        # 检测手部
        hands = detector.detect(frame)

        if hands:
            detect_count += 1
            for hand in hands:
                x1, y1, x2, y2 = hand["bbox"]
                conf = hand["conf"]

                # 绘制检测框
                cv2.rectangle(frame, (x1, y1), (x2, y2), (0, 0, 255), 2)
                label = f"Hand: {conf:.2f}"
                cv2.putText(frame, label, (x1, y1 - 10),
                           cv2.FONT_HERSHEY_SIMPLEX, 0.6, (0, 0, 255), 2)

        # 显示状态
        status = f"Frame: {frame_count} | Detected: {detect_count} | Hands: {len(hands)}"
        cv2.putText(frame, status, (10, 30),
                   cv2.FONT_HERSHEY_SIMPLEX, 0.7, (0, 255, 0), 2)

        cv2.imshow("Hand Detection Test", frame)

        # 按 q 退出
        if cv2.waitKey(1) & 0xFF == ord('q'):
            break

    cap.release()
    cv2.destroyAllWindows()

    print(f"\n测试完成:")
    print(f"  总帧数: {frame_count}")
    print(f"  检测到手的帧数: {detect_count}")
    print(f"  检测率: {detect_count/frame_count*100:.1f}%" if frame_count > 0 else "")

if __name__ == "__main__":
    test_hand_detection()

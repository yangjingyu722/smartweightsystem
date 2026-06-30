#!/usr/bin/env python3
"""
测试完整流程：
1. 启动 vision_daemon
2. 发送测试帧
3. 验证识别结果
"""

import socket
import struct
import json
import cv2
import numpy as np
import time
import subprocess
import sys

def create_test_frame(fruit_type="apple"):
    """创建测试帧"""
    frame = np.zeros((480, 640, 3), dtype=np.uint8)

    colors = {
        "apple": (0, 0, 255),
        "banana": (0, 255, 255),
        "orange": (0, 165, 255),
        "pear": (0, 255, 0),
        "grape": (128, 0, 128),
    }

    color = colors.get(fruit_type, (0, 0, 255))
    cv2.circle(frame, (320, 240), 100, color, -1)
    cv2.putText(frame, fruit_type, (250, 400), cv2.FONT_HERSHEY_SIMPLEX, 1, (255, 255, 255), 2)

    return frame

def send_and_receive(frame, host="127.0.0.1", port=12346):
    """发送帧并接收结果"""
    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(5)
        sock.connect((host, port))

        _, jpeg_data = cv2.imencode('.jpg', frame)
        jpeg_bytes = jpeg_data.tobytes()

        length = len(jpeg_bytes)
        packet = struct.pack('!I', length) + jpeg_bytes
        sock.sendall(packet)

        response_data = b''
        while len(response_data) < 4:
            chunk = sock.recv(4096)
            if not chunk:
                raise Exception("连接关闭")
            response_data += chunk

        result_len = struct.unpack('!I', response_data[:4])[0]
        response_data = response_data[4:]

        while len(response_data) < result_len:
            chunk = sock.recv(4096)
            if not chunk:
                raise Exception("连接关闭")
            response_data += chunk

        result_json = response_data[:result_len]
        result = json.loads(result_json.decode('utf-8'))

        sock.close()
        return result

    except Exception as e:
        print(f"错误: {e}")
        return None

def main():
    print("=" * 60)
    print("完整流程测试")
    print("=" * 60)

    # 检查 vision_daemon 是否运行
    print("\n1. 检查 vision_daemon...")
    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(2)
        result = sock.connect_ex(('127.0.0.1', 12346))
        sock.close()
        if result == 0:
            print("   [OK] vision_daemon 正在运行")
        else:
            print("   [FAIL] vision_daemon 未运行")
            print("\n请先启动 vision_daemon:")
            print("   python vision_daemon.py --port 12346 --http-port 8089")
            return
    except Exception as e:
        print(f"   [FAIL] 检查失败: {e}")
        return

    # 测试不同水果
    fruits = ["apple", "banana", "orange", "pear", "grape"]

    print("\n2. 测试识别功能...")
    print("-" * 60)

    success_count = 0
    for fruit in fruits:
        print(f"\n测试 {fruit}:")
        frame = create_test_frame(fruit)

        result = send_and_receive(frame)
        if result:
            goods_name = result.get('goods_name', 'unknown')
            confidence = result.get('confidence', 0)
            hand_detected = result.get('hand_detected', False)

            print(f"   识别结果: {goods_name}")
            print(f"   置信度: {confidence:.2%}")
            print(f"   手部检测: {hand_detected}")

            # 验证结果
            if goods_name == fruit and confidence > 0.3:
                print("   [OK] 识别正确!")
                success_count += 1
            else:
                print("   [WARN] 识别结果不匹配")
        else:
            print("   [FAIL] 识别失败")

        time.sleep(0.5)

    print("\n" + "=" * 60)
    print(f"测试结果: {success_count}/{len(fruits)} 成功")
    print("=" * 60)

    if success_count == len(fruits):
        print("\n[SUCCESS] vision_daemon 工作正常!")
        print("\n如果 Qt 应用仍然显示 'Waiting for item'，请检查:")
        print("  1. 摄像头是否正常工作")
        print("  2. Qt 应用日志输出")
        print("  3. VisionComm 是否发送帧")
        print("\n请运行 Qt 应用并查看日志:")
        print("  ./IntelligentWeighingSystem")
    else:
        print("\n[WARN] 部分测试失败，请检查 vision_daemon")

if __name__ == "__main__":
    main()

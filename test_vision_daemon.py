#!/usr/bin/env python3
"""
测试 vision_daemon 是否正常工作
"""

import socket
import struct
import json
import cv2
import numpy as np
import time

def test_vision_daemon():
    """测试 vision_daemon"""
    print("=" * 60)
    print("测试 vision_daemon")
    print("=" * 60)

    # 创建测试帧
    print("\n1. 创建测试帧...")
    frame = np.zeros((480, 640, 3), dtype=np.uint8)
    cv2.circle(frame, (320, 240), 100, (0, 0, 255), -1)
    cv2.putText(frame, "Test", (280, 260), cv2.FONT_HERSHEY_SIMPLEX, 1, (255, 255, 255), 2)
    print(f"   帧大小: {frame.shape}")

    # 编码为 JPEG
    print("\n2. 编码帧为 JPEG...")
    _, jpeg_data = cv2.imencode('.jpg', frame)
    jpeg_bytes = jpeg_data.tobytes()
    print(f"   JPEG 大小: {len(jpeg_bytes)} 字节")

    # 连接到 vision_daemon
    print("\n3. 连接到 vision_daemon (127.0.0.1:12346)...")
    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(5)
        sock.connect(('127.0.0.1', 12346))
        print("   连接成功!")
    except Exception as e:
        print(f"   连接失败: {e}")
        return False

    # 发送帧
    print("\n4. 发送帧...")
    length = len(jpeg_bytes)
    packet = struct.pack('!I', length) + jpeg_bytes
    try:
        sock.sendall(packet)
        print(f"   发送成功: {length} 字节")
    except Exception as e:
        print(f"   发送失败: {e}")
        sock.close()
        return False

    # 接收响应
    print("\n5. 接收响应...")
    try:
        response_data = b''
        while len(response_data) < 4:
            chunk = sock.recv(4096)
            if not chunk:
                raise Exception("连接关闭")
            response_data += chunk

        result_len = struct.unpack('!I', response_data[:4])[0]
        print(f"   响应长度: {result_len} 字节")

        response_data = response_data[4:]
        while len(response_data) < result_len:
            chunk = sock.recv(4096)
            if not chunk:
                raise Exception("连接关闭")
            response_data += chunk

        result_json = response_data[:result_len]
        result = json.loads(result_json.decode('utf-8'))

        print(f"\n6. 识别结果:")
        print(f"   商品名称: {result.get('goods_name', '无')}")
        print(f"   中文名称: {result.get('goods_name_cn', '无')}")
        print(f"   置信度: {result.get('confidence', 0):.2%}")
        print(f"   手部检测: {result.get('hand_detected', False)}")
        print(f"   商品ID: {result.get('goods_id', 0)}")

        sock.close()
        return True

    except Exception as e:
        print(f"   接收失败: {e}")
        sock.close()
        return False

def main():
    print("Vision Daemon 功能测试")
    print("=" * 60)

    # 检查 vision_daemon 是否运行
    print("\n检查 vision_daemon 是否运行...")
    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(2)
        result = sock.connect_ex(('127.0.0.1', 12346))
        sock.close()
        if result == 0:
            print("[OK] vision_daemon 正在运行")
        else:
            print("[FAIL] vision_daemon 未运行")
            print("\n请先启动 vision_daemon:")
            print("  python vision_daemon.py --port 12346 --http-port 8089")
            return
    except Exception as e:
        print(f"[FAIL] 检查失败: {e}")
        return

    # 测试 5 次
    print("\n" + "=" * 60)
    print("开始测试 (5 次)")
    print("=" * 60)

    success_count = 0
    for i in range(5):
        print(f"\n测试 #{i+1}:")
        if test_vision_daemon():
            success_count += 1
        time.sleep(1)

    print("\n" + "=" * 60)
    print(f"测试结果: {success_count}/5 成功")
    print("=" * 60)

    if success_count == 5:
        print("\n[OK] vision_daemon 工作正常!")
        print("\n如果 Qt 应用仍然显示 'Waiting for item'，请检查:")
        print("  1. 摄像头是否正常工作")
        print("  2. Qt 应用日志输出")
        print("  3. VisionComm 是否发送帧")
    else:
        print("\n[FAIL] vision_daemon 有问题，请检查日志")

if __name__ == "__main__":
    main()

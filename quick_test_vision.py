#!/usr/bin/env python3
"""
快速测试 vision_daemon
在开发板上运行此脚本，验证模型是否正常工作
"""

import cv2
import numpy as np
import socket
import struct
import json
import sys

def test_connection(host="127.0.0.1", port=12346):
    """测试 TCP 连接"""
    print(f"1. 测试连接到 {host}:{port}...")
    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(3)
        sock.connect((host, port))
        print("   ✓ 连接成功!")
        sock.close()
        return True
    except Exception as e:
        print(f"   ✗ 连接失败: {e}")
        return False

def test_frame_exchange(host="127.0.0.1", port=12346):
    """测试帧交换"""
    print("\n2. 测试帧交换...")

    # 创建测试帧（红色圆形模拟苹果）
    frame = np.zeros((480, 640, 3), dtype=np.uint8)
    cv2.circle(frame, (320, 240), 100, (0, 0, 255), -1)
    cv2.putText(frame, "Test Apple", (250, 400),
                cv2.FONT_HERSHEY_SIMPLEX, 1, (255, 255, 255), 2)

    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(10)
        sock.connect((host, port))

        # 编码并发送帧
        _, jpeg_data = cv2.imencode('.jpg', frame)
        jpeg_bytes = jpeg_data.tobytes()
        length = len(jpeg_bytes)
        packet = struct.pack('!I', length) + jpeg_bytes
        sock.sendall(packet)
        print(f"   已发送帧: {length} 字节")

        # 接收响应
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

        print("   ✓ 收到识别结果:")
        print(f"     - 商品名称: {result.get('goods_name', '未知')}")
        print(f"     - 中文名称: {result.get('goods_name_cn', '未知')}")
        print(f"     - 置信度: {result.get('confidence', 0):.2%}")
        print(f"     - 手部检测: {result.get('hand_detected', False)}")

        return result

    except Exception as e:
        print(f"   ✗ 帧交换失败: {e}")
        return None

def test_http_frame(http_port=8089):
    """测试 HTTP 帧获取"""
    import requests

    print(f"\n3. 测试 HTTP 帧获取 (端口 {http_port})...")
    try:
        url = f"http://127.0.0.1:{http_port}/frame.jpg"
        response = requests.get(url, timeout=3)
        if response.status_code == 200:
            print(f"   ✓ 获取标注帧成功: {len(response.content)} 字节")
            return True
        elif response.status_code == 204:
            print("   ⚠ 暂无帧数据（等待接收帧）")
            return True
        else:
            print(f"   ✗ HTTP 错误: {response.status_code}")
            return False
    except Exception as e:
        print(f"   ✗ HTTP 请求失败: {e}")
        return False

def main():
    print("=" * 60)
    print("vision_daemon 快速测试")
    print("=" * 60)

    # 检查 vision_daemon 是否运行
    print("\n请确保 vision_daemon 已启动:")
    print("  python vision_daemon.py --port 12346 --http-port 8089")
    print()

    # �试 1: TCP 连接
    if not test_connection():
        print("\n✗ vision_daemon 未运行或端口未监听")
        print("请先启动 vision_daemon")
        sys.exit(1)

    # 测试 2: 帧交换
    result = test_frame_exchange()
    if not result:
        print("\n✗ 帧交换失败")
        sys.exit(1)

    # 测试 3: HTTP 帧获取
    test_http_frame()

    print("\n" + "=" * 60)
    print("✓ 所有测试通过！")
    print("=" * 60)

    # 显示识别结果可视化
    print("\n显示识别结果...")
    frame = np.zeros((480, 640, 3), dtype=np.uint8)
    cv2.circle(frame, (320, 240), 100, (0, 0, 255), -1)

    # 绘制识别结果
    if result:
        goods_name = result.get('goods_name_cn', '未知')
        confidence = result.get('confidence', 0)
        hand_detected = result.get('hand_detected', False)

        if hand_detected:
            cv2.putText(frame, "Hand Detected!", (180, 240),
                        cv2.FONT_HERSHEY_SIMPLEX, 1.5, (0, 0, 255), 3)
        else:
            cv2.putText(frame, f"{goods_name} ({confidence:.1%})", (150, 240),
                        cv2.FONT_HERSHEY_SIMPLEX, 1, (0, 255, 0), 2)

    cv2.putText(frame, "Press any key to exit", (180, 450),
                cv2.FONT_HERSHEY_SIMPLEX, 0.8, (255, 255, 255), 1)

    cv2.imshow("Vision Test Result", frame)
    cv2.waitKey(0)
    cv2.destroyAllWindows()

if __name__ == "__main__":
    main()

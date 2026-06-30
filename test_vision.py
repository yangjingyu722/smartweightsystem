#!/usr/bin/env python3
"""
测试视觉识别服务
连接到 vision_daemon 并显示带标注的图像帧
"""

import json
import socket
import struct
import sys
import time
import cv2
import numpy as np


def test_result_connection(host='127.0.0.1', port=12346, duration=10):
    """测试识别结果连接"""
    print(f"\n=== 测试识别结果连接 ({host}:{port}) ===")

    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(5)
        sock.connect((host, port))
        print(f"已连接到结果服务器")

        start = time.time()
        count = 0

        while time.time() - start < duration:
            try:
                data = sock.recv(4096)
                if not data:
                    break

                # 解析 JSON 消息
                messages = data.decode('utf-8').strip().split('\n')
                for msg in messages:
                    if msg:
                        try:
                            result = json.loads(msg)
                            count += 1
                            print(f"[{count}] 识别结果:")
                            print(f"  商品: {result.get('goods_name', 'N/A')}")
                            print(f"  置信度: {result.get('confidence', 0):.2f}")
                            print(f"  手部检测: {result.get('hand_detected', False)}")
                            if result.get('bounding_boxes'):
                                print(f"  边界框: {len(result['bounding_boxes'])} 个")
                        except json.JSONDecodeError:
                            pass
            except socket.timeout:
                continue
            except Exception as e:
                print(f"接收错误: {e}")
                break

        sock.close()
        print(f"\n测试完成: 收到 {count} 条消息")

    except ConnectionRefusedError:
        print(f"连接失败: 请确保 vision_daemon 正在运行")
        return False
    except Exception as e:
        print(f"测试失败: {e}")
        return False

    return True


def test_display_connection(host='127.0.0.1', port=12347, duration=10):
    """测试图像帧连接"""
    print(f"\n=== 测试图像帧连接 ({host}:{port}) ===")

    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(5)
        sock.connect((host, port))
        print(f"已连接到显示服务器")

        start = time.time()
        count = 0

        while time.time() - start < duration:
            try:
                # 读取长度 (4 字节)
                length_data = b''
                while len(length_data) < 4:
                    chunk = sock.recv(4 - len(length_data))
                    if not chunk:
                        raise ConnectionError("连接关闭")
                    length_data += chunk

                length = struct.unpack('!I', length_data)[0]

                # 读取 JPEG 数据
                jpeg_data = b''
                while len(jpeg_data) < length:
                    chunk = sock.recv(min(length - len(jpeg_data), 65536))
                    if not chunk:
                        raise ConnectionError("连接关闭")
                    jpeg_data += chunk

                # 解码 JPEG
                frame = cv2.imdecode(np.frombuffer(jpeg_data, np.uint8), cv2.IMREAD_COLOR)

                if frame is not None:
                    count += 1
                    h, w = frame.shape[:2]

                    # 显示帧
                    cv2.imshow('Vision Daemon Test', frame)

                    # 按 'q' 退出
                    if cv2.waitKey(1) & 0xFF == ord('q'):
                        break

                    if count % 30 == 0:
                        print(f"已接收 {count} 帧 ({w}x{h})")

            except socket.timeout:
                continue
            except Exception as e:
                print(f"接收错误: {e}")
                break

        sock.close()
        cv2.destroyAllWindows()
        print(f"\n测试完成: 收到 {count} 帧")

    except ConnectionRefusedError:
        print(f"连接失败: 请确保 vision_daemon 正在运行")
        return False
    except Exception as e:
        print(f"测试失败: {e}")
        return False

    return True


def main():
    import argparse

    parser = argparse.ArgumentParser(description='测试视觉识别服务')
    parser.add_argument('--host', type=str, default='127.0.0.1',
                        help='服务器地址 (默认: 127.0.0.1)')
    parser.add_argument('--port', type=int, default=12346,
                        help='结果端口 (默认: 12346)')
    parser.add_argument('--display-port', type=int, default=12347,
                        help='显示端口 (默认: 12347)')
    parser.add_argument('--duration', type=int, default=10,
                        help='测试时长 (秒)')
    parser.add_argument('--mode', type=str, choices=['result', 'display', 'both'], default='both',
                        help='测试模式')

    args = parser.parse_args()

    print("=" * 50)
    print("SmartRetail-AI 视觉识别服务测试")
    print("=" * 50)
    print(f"服务器: {args.host}")
    print(f"结果端口: {args.port}")
    print(f"显示端口: {args.display_port}")
    print(f"测试时长: {args.duration} 秒")
    print(f"测试模式: {args.mode}")

    success = True

    if args.mode in ['result', 'both']:
        if not test_result_connection(args.host, args.port, args.duration):
            success = False

    if args.mode in ['display', 'both']:
        if not test_display_connection(args.host, args.display_port, args.duration):
            success = False

    print("\n" + "=" * 50)
    print(f"测试结果: {'通过' if success else '失败'}")
    print("=" * 50)

    return 0 if success else 1


if __name__ == "__main__":
    sys.exit(main())

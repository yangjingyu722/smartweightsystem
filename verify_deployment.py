#!/usr/bin/env python3
"""
验证 vision_daemon 模型部署状态
运行此脚本检查所有组件是否正常工作
"""

import sys
import os
import socket
import json
import time

def check_1_model_files():
    """检查模型文件是否存在"""
    print("=" * 60)
    print("1. 检查模型文件")
    print("=" * 60)

    files = {
        "hand_model/outputs/hand_full_v1/weights/best.onnx": "手部检测模型",
        "ai-models/fruit-classifier/new_by.onnx": "水果分类模型",
    }

    all_ok = True
    for filepath, name in files.items():
        if os.path.exists(filepath):
            size = os.path.getsize(filepath)
            print(f"  [OK] {name}: {filepath} ({size/1024/1024:.1f} MB)")
        else:
            print(f"  [FAIL] {name}: {filepath} 不存在!")
            all_ok = False

    return all_ok

def check_2_python_packages():
    """检查 Python 依赖包"""
    print("\n" + "=" * 60)
    print("2. 检查 Python 依赖包")
    print("=" * 60)

    packages = {
        "cv2": "opencv-python",
        "numpy": "numpy",
        "onnxruntime": "onnxruntime",
    }

    all_ok = True
    for module, name in packages.items():
        try:
            mod = __import__(module)
            version = getattr(mod, '__version__', 'unknown')
            print(f"  [OK] {name}: {version}")
        except ImportError:
            print(f"  [FAIL] {name}: 未安装!")
            all_ok = False

    return all_ok

def check_3_model_loading():
    """检查模型是否能正常加载"""
    print("\n" + "=" * 60)
    print("3. 检查模型加载")
    print("=" * 60)

    try:
        sys.path.insert(0, '.')
        from ai_models.hand_detector import HandDetector
        from ai_models.fruit_classifier import FruitClassifier

        print("  加载手部检测模型...")
        hand_detector = HandDetector()
        if hand_detector.mock_mode:
            print("  [FAIL] 手部模型: 使用模拟模式（模型加载失败）")
            return False
        else:
            print(f"  [OK] 手部模型: 加载成功")
            print(f"    - 输入尺寸: {hand_detector.input_size}")
            print(f"    - 置信度阈值: {hand_detector.conf_threshold}")

        print("  加载水果分类模型...")
        fruit_classifier = FruitClassifier()
        if fruit_classifier.mock_mode:
            print("  [FAIL] 水果模型: 使用模拟模式（模型加载失败）")
            return False
        else:
            print(f"  [OK] 水果模型: 加载成功")
            print(f"    - 输入尺寸: {fruit_classifier.input_size}")

        return True

    except Exception as e:
        print(f"  [FAIL] 模型加载失败: {e}")
        return False

def check_4_vision_daemon():
    """检查 vision_daemon 是否运行"""
    print("\n" + "=" * 60)
    print("4. 检查 vision_daemon 服务")
    print("=" * 60)

    # 检查 TCP 端口
    tcp_port = 12346
    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(2)
        result = sock.connect_ex(('127.0.0.1', tcp_port))
        sock.close()
        if result == 0:
            print(f"  [OK] TCP 端口 {tcp_port}: 正在监听")
        else:
            print(f"  [FAIL] TCP 端口 {tcp_port}: 未监听")
            return False
    except Exception as e:
        print(f"  [FAIL] TCP 端口 {tcp_port}: 检查失败 - {e}")
        return False

    # 检查 HTTP 端口
    http_port = 8089
    try:
        import requests
        response = requests.get(f"http://127.0.0.1:{http_port}/result", timeout=2)
        if response.status_code == 200:
            print(f"  [OK] HTTP 端口 {http_port}: 正常响应")
            result = response.json()
            if result:
                print(f"    - 最近识别: {result.get('goods_name', '无')}")
        else:
            print(f"  [FAIL] HTTP 端口 {http_port}: 响应异常 {response.status_code}")
    except ImportError:
        print(f"  [!] HTTP 端口 {http_port}: 无法检查（需要 requests 库）")
    except Exception as e:
        print(f"  [FAIL] HTTP 端口 {http_port}: 检查失败 - {e}")

    return True

def check_5_inference():
    """测试推理功能"""
    print("\n" + "=" * 60)
    print("5. 测试推理功能")
    print("=" * 60)

    try:
        import cv2
        import numpy as np
        import struct

        # 创建测试帧
        print("  创建测试帧...")
        frame = np.zeros((480, 640, 3), dtype=np.uint8)
        cv2.circle(frame, (320, 240), 100, (0, 0, 255), -1)  # 红色圆形

        # 编码为 JPEG
        _, jpeg_data = cv2.imencode('.jpg', frame)
        jpeg_bytes = jpeg_data.tobytes()

        # 连接到 vision_daemon
        print("  连接到 vision_daemon...")
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(5)
        sock.connect(('127.0.0.1', 12346))

        # 发送帧
        length = len(jpeg_bytes)
        packet = struct.pack('!I', length) + jpeg_bytes
        sock.sendall(packet)
        print(f"  发送帧: {length} 字节")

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

        print(f"  [OK] 推理成功!")
        print(f"    - 识别结果: {result.get('goods_name', '无')}")
        print(f"    - 中文名称: {result.get('goods_name_cn', '无')}")
        print(f"    - 置信度: {result.get('confidence', 0):.2%}")
        print(f"    - 手部检测: {result.get('hand_detected', False)}")

        return True

    except Exception as e:
        print(f"  [FAIL] 推理测试失败: {e}")
        return False

def main():
    print("\n" + "=" * 60)
    print("Vision Daemon 模型部署验证")
    print("=" * 60 + "\n")

    results = {
        "模型文件": check_1_model_files(),
        "Python 依赖": check_2_python_packages(),
        "模型加载": check_3_model_loading(),
        "Vision Daemon": check_4_vision_daemon(),
        "推理功能": check_5_inference(),
    }

    print("\n" + "=" * 60)
    print("验证结果汇总")
    print("=" * 60)

    all_ok = True
    for name, ok in results.items():
        status = "[OK] 通过" if ok else "[FAIL] 失败"
        print(f"  {name}: {status}")
        if not ok:
            all_ok = False

    print("\n" + "=" * 60)
    if all_ok:
        print("[SUCCESS] 所有检查通过！模型已正确部署。")
        print("\n下一步:")
        print("  1. 重新编译 Qt 应用: make clean && make")
        print("  2. 运行 Qt 应用: ./IntelligentWeighingSystem")
        print("  3. 将水果放在摄像头前测试识别")
    else:
        print("[WARNING] 部分检查失败，请修复后重试。")
        print("\n常见问题:")
        print("  1. 模型文件不存在: 请检查 hand_model/ 和 ai-models/ 目录")
        print("  2. Python 依赖缺失: pip install onnxruntime opencv-python numpy")
        print("  3. vision_daemon 未运行: python vision_daemon.py")
    print("=" * 60)

    return 0 if all_ok else 1

if __name__ == "__main__":
    sys.exit(main())

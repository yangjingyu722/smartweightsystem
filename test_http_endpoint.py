#!/usr/bin/env python3
"""
测试 vision_daemon 的 HTTP 端点
验证标注帧是否能正确获取
"""

import socket
import struct
import json
import cv2
import numpy as np
import requests
import time

def send_frame(frame, host="127.0.0.1", port=12346):
    """发送帧到 vision_daemon"""
    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(5)
        sock.connect((host, port))

        _, jpeg_data = cv2.imencode('.jpg', frame)
        jpeg_bytes = jpeg_data.tobytes()

        length = len(jpeg_bytes)
        packet = struct.pack('!I', length) + jpeg_bytes
        sock.sendall(packet)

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
        return result

    except Exception as e:
        print(f"发送帧失败: {e}")
        return None

def get_annotated_frame(http_port=8089):
    """从 HTTP 端点获取标注帧"""
    try:
        url = f"http://127.0.0.1:{http_port}/frame.jpg"
        response = requests.get(url, timeout=2)

        if response.status_code == 200:
            # 解码 JPEG
            nparr = np.frombuffer(response.content, np.uint8)
            frame = cv2.imdecode(nparr, cv2.IMREAD_COLOR)
            return frame
        else:
            print(f"HTTP 错误: {response.status_code}")
            return None

    except Exception as e:
        print(f"获取标注帧失败: {e}")
        return None

def main():
    print("=" * 60)
    print("测试 vision_daemon HTTP 端点")
    print("=" * 60)

    # 检查 vision_daemon 是否运行
    print("\n1. 检查 vision_daemon...")
    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(2)
        result = sock.connect_ex(('127.0.0.1', 12346))
        sock.close()
        if result == 0:
            print("   [OK] vision_daemon TCP 端口 12346 正在监听")
        else:
            print("   [FAIL] vision_daemon 未运行")
            return
    except Exception as e:
        print(f"   [FAIL] 检查失败: {e}")
        return

    # 检查 HTTP 端口
    print("\n2. 检查 HTTP 端口...")
    try:
        response = requests.get("http://127.0.0.1:8089/result", timeout=2)
        if response.status_code == 200:
            print("   [OK] HTTP 端口 8089 正常响应")
        else:
            print(f"   [FAIL] HTTP 响应异常: {response.status_code}")
            return
    except Exception as e:
        print(f"   [FAIL] HTTP 端口检查失败: {e}")
        return

    # 发送测试帧
    print("\n3. 发送测试帧...")
    frame = np.zeros((480, 640, 3), dtype=np.uint8)
    cv2.circle(frame, (320, 240), 100, (0, 0, 255), -1)
    cv2.putText(frame, "Test", (280, 260), cv2.FONT_HERSHEY_SIMPLEX, 1, (255, 255, 255), 2)

    result = send_frame(frame)
    if result:
        print(f"   [OK] 识别结果: {result.get('goods_name', 'unknown')}")
        print(f"        置信度: {result.get('confidence', 0):.2%}")
    else:
        print("   [FAIL] 发送帧失败")
        return

    # 等待一下让 vision_daemon 处理
    time.sleep(0.5)

    # 获取标注帧
    print("\n4. 获取标注帧...")
    annotated = get_annotated_frame()
    if annotated is not None:
        print(f"   [OK] 获取标注帧成功: {annotated.shape}")

        # 保存标注帧
        cv2.imwrite("test_annotated_frame.jpg", annotated)
        print("   [OK] 标注帧已保存到: test_annotated_frame.jpg")

        # 显示标注帧
        cv2.imshow("Annotated Frame", annotated)
        print("\n按任意键关闭窗口...")
        cv2.waitKey(0)
        cv2.destroyAllWindows()
    else:
        print("   [FAIL] 获取标注帧失败")

    # 获取识别结果
    print("\n5. 获取识别结果...")
    try:
        response = requests.get("http://127.0.0.1:8089/result", timeout=2)
        if response.status_code == 200:
            result = response.json()
            if result:
                print(f"   [OK] 识别结果:")
                print(f"        商品: {result.get('goods_name', 'unknown')}")
                print(f"        中文: {result.get('goods_name_cn', 'unknown')}")
                print(f"        置信度: {result.get('confidence', 0):.2%}")
                print(f"        手部检测: {result.get('hand_detected', False)}")
            else:
                print("   [WARN] 结果为空")
        else:
            print(f"   [FAIL] HTTP 错误: {response.status_code}")
    except Exception as e:
        print(f"   [FAIL] 获取结果失败: {e}")

    print("\n" + "=" * 60)
    print("测试完成")
    print("=" * 60)

if __name__ == "__main__":
    main()

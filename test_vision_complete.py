#!/usr/bin/env python3
"""
完整测试 vision_daemon 功能
1. 连接到 vision_daemon TCP 端口
2. 发送测试帧
3. 接收识别结果
4. 显示带标注的帧
"""

import cv2
import numpy as np
import socket
import struct
import json
import time
import requests

def create_test_frame(fruit_type="apple"):
    """创建一个模拟水果的测试帧"""
    frame = np.zeros((480, 640, 3), dtype=np.uint8)

    # 根据水果类型绘制不同颜色的圆形
    colors = {
        "apple": (0, 0, 255),      # 红色
        "banana": (0, 255, 255),   # 黄色
        "orange": (0, 165, 255),   # 橙色
        "pear": (0, 255, 0),       # 绿色
        "grape": (128, 0, 128),    # 紫色
    }

    color = colors.get(fruit_type, (0, 0, 255))

    # 绘制水果形状
    cv2.circle(frame, (320, 240), 100, color, -1)  # 主体
    cv2.circle(frame, (320, 240), 100, (255, 255, 255), 2)  # 边框

    # 添加茎
    cv2.line(frame, (320, 140), (320, 100), (0, 128, 0), 3)

    # 添加叶子
    pts = np.array([[320, 100], [350, 80], [340, 110]], np.int32)
    cv2.fillPoly(frame, [pts], (0, 200, 0))

    # 添加文字
    cv2.putText(frame, fruit_type, (250, 400),
                cv2.FONT_HERSHEY_SIMPLEX, 1, (255, 255, 255), 2)

    return frame

def send_frame_to_daemon(frame, host="127.0.0.1", port=12346):
    """发送帧到 vision_daemon 并接收结果"""
    try:
        # 连接到 vision_daemon
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(5)
        sock.connect((host, port))
        print(f"已连接到 {host}:{port}")

        # 编码帧为 JPEG
        _, jpeg_data = cv2.imencode('.jpg', frame, [cv2.IMWRITE_JPEG_QUALITY, 80])
        jpeg_bytes = jpeg_data.tobytes()

        # 发送: 长度(4字节) + JPEG数据
        length = len(jpeg_bytes)
        packet = struct.pack('!I', length) + jpeg_bytes
        sock.sendall(packet)
        print(f"已发送帧: {length} 字节")

        # 接收响应
        # 响应格式: 长度(4字节) + JSON数据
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

def fetch_annotated_frame(http_port=8089):
    """从 vision_daemon HTTP 端口获取带标注的帧"""
    try:
        url = f"http://127.0.0.1:{http_port}/frame.jpg"
        response = requests.get(url, timeout=2)
        if response.status_code == 200:
            nparr = np.frombuffer(response.content, np.uint8)
            frame = cv2.imdecode(nparr, cv2.IMREAD_COLOR)
            return frame
    except Exception as e:
        print(f"获取标注帧失败: {e}")
    return None

def main():
    print("=" * 60)
    print("vision_daemon 完整功能测试")
    print("=" * 60)

    # 测试不同水果
    fruits = ["apple", "banana", "orange", "pear", "grape"]

    for fruit in fruits:
        print(f"\n{'='*40}")
        print(f"测试水果: {fruit}")
        print(f"{'='*40}")

        # 创建测试帧
        test_frame = create_test_frame(fruit)

        # 发送到 vision_daemon
        print("发送帧到 vision_daemon...")
        result = send_frame_to_daemon(test_frame)

        if result:
            print(f"\n识别结果:")
            print(f"  商品名称: {result.get('goods_name', '未知')}")
            print(f"  中文名称: {result.get('goods_name_cn', '未知')}")
            print(f"  置信度: {result.get('confidence', 0):.2%}")
            print(f"  手部检测: {result.get('hand_detected', False)}")

            # 获取带标注的帧
            print("\n获取带标注的帧...")
            annotated_frame = fetch_annotated_frame()

            if annotated_frame is not None:
                # 显示原始帧和标注帧
                cv2.imshow(f"Original - {fruit}", test_frame)
                cv2.imshow(f"Annotated - {fruit}", annotated_frame)

                print(f"标注帧形状: {annotated_frame.shape}")
                print("按任意键继续下一个水果...")
                cv2.waitKey(0)
            else:
                print("无法获取标注帧")
        else:
            print("识别失败")

        time.sleep(1)

    cv2.destroyAllWindows()

    # 测试手部检测
    print(f"\n{'='*40}")
    print("测试手部检测")
    print(f"{'='*40}")

    # 创建一个模拟手部的帧
    hand_frame = np.zeros((480, 640, 3), dtype=np.uint8)
    # 绘制手部形状
    cv2.rectangle(hand_frame, (200, 150), (450, 350), (0, 0, 200), -1)
    cv2.putText(hand_frame, "Hand", (280, 260),
                cv2.FONT_HERSHEY_SIMPLEX, 1, (255, 255, 255), 2)

    print("发送手部帧...")
    result = send_frame_to_daemon(hand_frame)

    if result:
        print(f"\n识别结果:")
        print(f"  手部检测: {result.get('hand_detected', False)}")
        print(f"  消息: {result.get('goods_name_cn', '未知')}")

        annotated_frame = fetch_annotated_frame()
        if annotated_frame is not None:
            cv2.imshow("Hand Detection", annotated_frame)
            print("按任意键退出...")
            cv2.waitKey(0)

    cv2.destroyAllWindows()
    print("\n测试完成!")

if __name__ == "__main__":
    main()

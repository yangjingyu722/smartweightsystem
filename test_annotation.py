#!/usr/bin/env python3
"""
测试标注效果
显示 vision_daemon 的标注结果
"""

import cv2
import numpy as np
import socket
import struct
import json
import time

def create_test_frame(fruit_type="apple"):
    """创建测试帧"""
    frame = np.zeros((480, 640, 3), dtype=np.uint8)

    # 绘制水果形状
    colors = {
        "apple": (0, 0, 255),      # 红色
        "banana": (0, 255, 255),   # 黄色
        "orange": (0, 165, 255),   # 橙色
        "pear": (0, 255, 0),       # 绿色
        "grape": (128, 0, 128),    # 紫色
    }

    color = colors.get(fruit_type, (0, 0, 255))

    # 绘制圆形水果
    cv2.circle(frame, (320, 240), 100, color, -1)
    cv2.circle(frame, (320, 240), 100, (255, 255, 255), 2)

    # 添加茎和叶子
    cv2.line(frame, (320, 140), (320, 100), (0, 128, 0), 3)
    pts = np.array([[320, 100], [350, 80], [340, 110]], np.int32)
    cv2.fillPoly(frame, [pts], (0, 200, 0))

    # 添加文字
    cv2.putText(frame, f"Test: {fruit_type}", (220, 400),
                cv2.FONT_HERSHEY_SIMPLEX, 1, (255, 255, 255), 2)

    return frame

def send_and_receive(frame, host="127.0.0.1", port=12346):
    """发送帧并接收结果"""
    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(5)
        sock.connect((host, port))

        # 编码帧为 JPEG
        _, jpeg_data = cv2.imencode('.jpg', frame)
        jpeg_bytes = jpeg_data.tobytes()

        # 发送帧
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
        print(f"错误: {e}")
        return None

def draw_annotation(frame, result):
    """在帧上绘制标注"""
    annotated = frame.copy()
    h, w = annotated.shape[:2]

    if not result:
        return annotated

    hand_detected = result.get('hand_detected', False)
    goods_name = result.get('goods_name', '')
    confidence = result.get('confidence', 0)

    if hand_detected:
        # 手部检测 - 红色边框
        cv2.rectangle(annotated, (50, 50), (w-50, h-50), (0, 0, 255), 3)

        # 中央大字提示
        text = "Please remove hands!"
        (tw, th), _ = cv2.getTextSize(text, cv2.FONT_HERSHEY_SIMPLEX, 1.2, 3)
        cv2.rectangle(annotated, (w//2 - tw//2 - 10, h//2 - th - 10),
                     (w//2 + tw//2 + 10, h//2 + 10), (0, 0, 255), -1)
        cv2.putText(annotated, text, (w//2 - tw//2, h//2),
                    cv2.FONT_HERSHEY_SIMPLEX, 1.2, (255, 255, 255), 3)

        # 左上角标签
        label = "Hand Detected"
        cv2.rectangle(annotated, (10, 10), (250, 50), (0, 0, 255), -1)
        cv2.putText(annotated, label, (20, 35),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.8, (255, 255, 255), 2)

    elif goods_name:
        # 水果识别 - 绿色边框
        cv2.rectangle(annotated, (15, 15), (w-15, h-15), (0, 255, 0), 3)

        # 左上角标签（绿色背景）
        label = f"{goods_name} ({confidence*100:.1f}%)"
        (tw, th), _ = cv2.getTextSize(label, cv2.FONT_HERSHEY_SIMPLEX, 0.9, 2)
        cv2.rectangle(annotated, (15, 15), (15 + tw + 20, 15 + th + 20), (0, 255, 0), -1)
        cv2.putText(annotated, label, (25, 15 + th + 10),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.9, (0, 0, 0), 2)

        # 中央大字显示识别结果（绿色）
        text = goods_name
        (tw, th), _ = cv2.getTextSize(text, cv2.FONT_HERSHEY_SIMPLEX, 2.0, 4)
        cv2.putText(annotated, text, (w//2 - tw//2, h//2 + th//2),
                    cv2.FONT_HERSHEY_SIMPLEX, 2.0, (0, 255, 0), 4)

        # 置信度显示（绿色）
        conf_text = f"Confidence: {confidence*100:.1f}%"
        (tw2, th2), _ = cv2.getTextSize(conf_text, cv2.FONT_HERSHEY_SIMPLEX, 0.8, 2)
        cv2.putText(annotated, conf_text, (w//2 - tw2//2, h//2 + th//2 + th + 20),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 255, 0), 2)

    # FPS 显示
    cv2.putText(annotated, "Vision Daemon Test", (10, h - 10),
                cv2.FONT_HERSHEY_SIMPLEX, 0.5, (0, 255, 0), 1)

    return annotated

def main():
    print("=" * 60)
    print("Vision Daemon 标注测试")
    print("=" * 60)

    # 测试不同水果
    fruits = ["apple", "banana", "orange", "pear", "grape"]

    # 创建窗口
    cv2.namedWindow("Original", cv2.WINDOW_NORMAL)
    cv2.namedWindow("Annotated", cv2.WINDOW_NORMAL)
    cv2.resizeWindow("Original", 640, 480)
    cv2.resizeWindow("Annotated", 640, 480)

    for fruit in fruits:
        print(f"\n{'='*40}")
        print(f"测试: {fruit}")
        print(f"{'='*40}")

        # 创建测试帧
        test_frame = create_test_frame(fruit)

        # 发送到 vision_daemon
        print("发送帧...")
        result = send_and_receive(test_frame)

        if result:
            print(f"识别结果:")
            print(f"  商品名称: {result.get('goods_name', '未知')}")
            print(f"  置信度: {result.get('confidence', 0):.2%}")
            print(f"  手部检测: {result.get('hand_detected', False)}")

            # 绘制标注
            annotated = draw_annotation(test_frame, result)

            # 显示
            cv2.imshow("Original", test_frame)
            cv2.imshow("Annotated", annotated)

            print("按任意键继续...")
            cv2.waitKey(0)
        else:
            print("识别失败")

    # 测试手部检测
    print(f"\n{'='*40}")
    print("测试手部检测")
    print(f"{'='*40}")

    # 创建手部帧
    hand_frame = np.zeros((480, 640, 3), dtype=np.uint8)
    cv2.rectangle(hand_frame, (200, 150), (450, 350), (0, 0, 200), -1)
    cv2.putText(hand_frame, "Hand", (280, 260),
                cv2.FONT_HERSHEY_SIMPLEX, 1, (255, 255, 255), 2)

    print("发送手部帧...")
    result = send_and_receive(hand_frame)

    if result:
        print(f"识别结果:")
        print(f"  手部检测: {result.get('hand_detected', False)}")
        print(f"  消息: {result.get('goods_name_cn', '未知')}")

        annotated = draw_annotation(hand_frame, result)
        cv2.imshow("Original", hand_frame)
        cv2.imshow("Annotated", annotated)

        print("按任意键退出...")
        cv2.waitKey(0)

    cv2.destroyAllWindows()
    print("\n测试完成!")

if __name__ == "__main__":
    main()

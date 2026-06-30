#!/usr/bin/env python3
"""
SmartRetail-AI 视觉识别服务 (vision_daemon)
接收 Qt 终端发送的摄像头帧，运行 AI 推理，返回带标注的帧和识别结果

用法：
    python3 vision_daemon.py [--port 12346] [--http-port 8089]
"""

import json
import socket
import threading
import time
import argparse
import signal
import sys
import struct
import io
from datetime import datetime
from pathlib import Path
from http.server import HTTPServer, BaseHTTPRequestHandler

import cv2
import numpy as np

# 添加项目路径
sys.path.insert(0, str(Path(__file__).parent))

from ai_models.hand_detector import HandDetector
from ai_models.fruit_classifier import FruitClassifier


class VisionDaemon:
    """视觉识别推理服务"""

    def __init__(self, port=12346, http_port=8089,
                 hand_model_path=None, fruit_model_path=None):
        self.port = port
        self.http_port = http_port
        self.running = False

        # 当前帧和结果
        self.current_frame = None
        self.annotated_frame = None
        self.current_result = None
        self.frame_lock = threading.Lock()

        # 加载 AI 模型
        print("[VisionDaemon] 加载手部检测模型...")
        self.hand_detector = HandDetector(hand_model_path)

        print("[VisionDaemon] 加载水果分类模型...")
        self.fruit_classifier = FruitClassifier(fruit_model_path)

        # 统计信息
        self.frame_count = 0
        self.last_fps = 0
        self.fps_timer = time.time()

        print(f"[VisionDaemon] 初始化完成")
        print(f"  推理端口: {port}")
        print(f"  HTTP端口: {http_port}")
        print(f"  手部模型: {'模拟' if self.hand_detector.mock_mode else 'ONNX'}")
        print(f"  水果模型: {'模拟' if self.fruit_classifier.mock_mode else 'ONNX'}")

    def start(self):
        """启动服务"""
        self.running = True

        # 启动 TCP 推理服务器
        threading.Thread(target=self._inference_server, daemon=True).start()

        # 启动 HTTP 服务器（提供标注帧和结果）
        threading.Thread(target=self._http_server, daemon=True).start()

        print(f"[VisionDaemon] 服务已启动")
        print(f"  等待 Qt 终端发送帧到端口 {self.port}...")
        print(f"  图像访问: http://localhost:{self.http_port}/frame.jpg")
        print(f"  结果访问: http://localhost:{self.http_port}/result")

        return True

    def stop(self):
        """停止服务"""
        self.running = False
        print("[VisionDaemon] 服务已停止")

    def _has_likely_fruit_target(self, frame):
        """判断中央区域是否存在明显目标，避免空背景被强行分类为水果。"""
        h, w = frame.shape[:2]
        x1, y1 = int(w * 0.2), int(h * 0.2)
        x2, y2 = int(w * 0.8), int(h * 0.8)
        roi = frame[y1:y2, x1:x2]

        if roi.size == 0:
            return False, {"sat_mean": 0.0, "gray_std": 0.0, "edge_density": 0.0}

        hsv = cv2.cvtColor(roi, cv2.COLOR_BGR2HSV)
        gray = cv2.cvtColor(roi, cv2.COLOR_BGR2GRAY)
        sat_mean = float(hsv[:, :, 1].mean())
        gray_std = float(gray.std())
        edge_density = float((cv2.Canny(gray, 60, 160) > 0).mean())

        likely_target = (
            sat_mean > 20.0 or
            gray_std > 18.0 or
            edge_density > 0.01
        )

        return likely_target, {
            "sat_mean": sat_mean,
            "gray_std": gray_std,
            "edge_density": edge_density
        }

    def _inference_server(self):
        """TCP 推理服务器 - 接收帧，返回带标注的帧"""
        server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        server.bind(('0.0.0.0', self.port))
        server.listen(1)
        server.settimeout(1)

        print(f"[VisionDaemon] 推理服务器监听端口 {self.port}")

        while self.running:
            try:
                client, addr = server.accept()
                print(f"[VisionDaemon] Qt 终端连接: {addr}")
                self._handle_client(client)
            except socket.timeout:
                continue
            except Exception as e:
                if self.running:
                    print(f"[VisionDaemon] 服务器错误: {e}")

        server.close()

    def _handle_client(self, client):
        """处理 Qt 终端连接"""
        client.settimeout(10)
        buffer = b''
        frame_count = 0

        print("[VisionDaemon] 开始处理 Qt 终端帧流")

        try:
            while self.running:
                # 读取长度 (4 字节)
                while len(buffer) < 4:
                    chunk = client.recv(4096)
                    if not chunk:
                        print("[VisionDaemon] 连接关闭")
                        return
                    buffer += chunk

                length = struct.unpack('!I', buffer[:4])[0]
                buffer = buffer[4:]

                # 读取 JPEG 数据
                while len(buffer) < length:
                    chunk = client.recv(min(length - len(buffer), 65536))
                    if not chunk:
                        return
                    buffer += chunk

                jpeg_data = buffer[:length]
                buffer = buffer[length:]

                # 解码帧
                frame = cv2.imdecode(np.frombuffer(jpeg_data, np.uint8), cv2.IMREAD_COLOR)

                if frame is not None:
                    frame_count += 1

                    # 运行推理
                    start_time = time.time()
                    result, annotated = self._run_inference(frame)
                    inference_time = time.time() - start_time
                    print(f"[VisionDaemon] 帧 #{frame_count} 推理: {inference_time:.3f}s - {result.get('goods_name_cn', '无结果')}")

                    # 保存当前状态（用于 HTTP 访问）
                    with self.frame_lock:
                        self.current_frame = frame
                        self.annotated_frame = annotated
                        self.current_result = result

                    # 只发送 JSON 结果（不发送帧，减少延迟）
                    result_json = json.dumps(result, ensure_ascii=False).encode('utf-8')
                    response = struct.pack('!I', len(result_json)) + result_json

                    try:
                        client.sendall(response)
                    except Exception as e:
                        print(f"[VisionDaemon] 发送失败: {e}")
                        break

                    # 更新统计
                    self.frame_count += 1
                    if time.time() - self.fps_timer >= 1.0:
                        self.last_fps = self.frame_count
                        self.frame_count = 0
                        self.fps_timer = time.time()

        except Exception as e:
            print(f"[VisionDaemon] 客户端处理错误: {e}")
        finally:
            client.close()
            print(f"[VisionDaemon] Qt 终端断开, 共处理 {frame_count} 帧")

    def _run_inference(self, frame):
        """运行 AI 推理"""
        h, w = frame.shape[:2]
        annotated = frame.copy()

        result = {
            "goods_id": 0,
            "goods_name": "",
            "goods_name_cn": "",
            "confidence": 0.0,
            "category": "",
            "hand_detected": False,
            "bounding_boxes": []
        }

        # ===== 逻辑：先检测手，没有手才识别水果 =====

        # 1. 手部检测（缩小图像加速检测）
        small_frame = cv2.resize(frame, (320, 240))
        hands = self.hand_detector.detect(small_frame)

        # 坐标缩放回原始尺寸
        scale_x = w / 320
        scale_y = h / 240
        for det in hands:
            det["bbox"] = [
                int(det["bbox"][0] * scale_x),
                int(det["bbox"][1] * scale_y),
                int(det["bbox"][2] * scale_x),
                int(det["bbox"][3] * scale_y)
            ]

        # 过滤掉太小的检测结果（可能是误检）
        valid_hands = []
        min_hand_size = min(h, w) * 0.10  # 手部至少占画面 10%
        for det in hands:
            x1, y1, x2, y2 = det["bbox"]
            hand_w = x2 - x1
            hand_h = y2 - y1
            if hand_w > min_hand_size and hand_h > min_hand_size:
                valid_hands.append(det)

        print(f"[VisionDaemon] 手部检测: {len(hands)} 个原始结果, {len(valid_hands)} 个有效结果")

        # 决策逻辑
        hand_conf = valid_hands[0]["conf"] if valid_hands else 0

        if valid_hands and hand_conf > 0.5:
            # ===== 检测到手 → 显示"请移开手" =====
            result["hand_detected"] = True
            result["goods_name"] = "hand"
            result["goods_name_cn"] = "Please remove hands"
            result["confidence"] = hand_conf

            # 绘制手部检测框（红色）
            for det in valid_hands:
                x1, y1, x2, y2 = det["bbox"]
                cv2.rectangle(annotated, (x1, y1), (x2, y2), (0, 0, 255), 3)
                label = f"Hand: {det['conf']:.2f}"
                (tw, th), _ = cv2.getTextSize(label, cv2.FONT_HERSHEY_SIMPLEX, 0.7, 2)
                cv2.rectangle(annotated, (x1, y1 - th - 10), (x1 + tw, y1), (0, 0, 255), -1)
                cv2.putText(annotated, label, (x1, y1 - 5),
                            cv2.FONT_HERSHEY_SIMPLEX, 0.7, (255, 255, 255), 2)
                result["bounding_boxes"].append({
                    "x": x1, "y": y1, "w": x2-x1, "h": y2-y1,
                    "label": "hand", "conf": det["conf"]
                })

            # 中央大字提示
            text = "Please remove hands!"
            (tw, th), _ = cv2.getTextSize(text, cv2.FONT_HERSHEY_SIMPLEX, 1.2, 3)
            cv2.rectangle(annotated, (w//2 - tw//2 - 10, h//2 - th - 10),
                         (w//2 + tw//2 + 10, h//2 + 10), (0, 0, 255), -1)
            cv2.putText(annotated, text, (w//2 - tw//2, h//2),
                        cv2.FONT_HERSHEY_SIMPLEX, 1.2, (255, 255, 255), 3)

        else:
            # ===== 没有检测到手 → 进行水果识别 =====
            has_target, target_metrics = self._has_likely_fruit_target(frame)
            print("[VisionDaemon] 目标检测:"
                  f" sat={target_metrics['sat_mean']:.1f}"
                  f" std={target_metrics['gray_std']:.1f}"
                  f" edge={target_metrics['edge_density']:.4f}"
                  f" likely={has_target}")

            if not has_target:
                print("[VisionDaemon] 中央区域无明显水果目标，跳过分类")
                guide_x1, guide_y1 = int(w * 0.2), int(h * 0.2)
                guide_x2, guide_y2 = int(w * 0.8), int(h * 0.8)
                cv2.rectangle(annotated, (guide_x1, guide_y1), (guide_x2, guide_y2), (120, 120, 120), 1)
                cv2.putText(annotated, "Place fruit in center", (guide_x1 + 10, guide_y1 + 30),
                            cv2.FONT_HERSHEY_SIMPLEX, 0.7, (180, 180, 180), 2)
            else:
                fruit = self.fruit_classifier.classify(frame)
                print(f"[VisionDaemon] 水果分类: {fruit['name_cn']} 置信度: {fruit['confidence']:.3f}")

                min_confidence = 0.60
                if fruit["confidence"] >= min_confidence:
                    # 识别到水果 → 显示结果
                    result["goods_id"] = fruit["goods_id"]
                    result["goods_name"] = fruit["name"]
                    result["goods_name_cn"] = fruit["name_cn"]
                    result["confidence"] = fruit["confidence"]
                    result["category"] = "fruit"

                    # 绘制绿色边框
                    cv2.rectangle(annotated, (15, 15), (w-15, h-15), (0, 255, 0), 3)

                    # 标签背景
                    label = f"{fruit['name']} ({fruit['confidence']*100:.1f}%)"
                    (tw, th), _ = cv2.getTextSize(label, cv2.FONT_HERSHEY_SIMPLEX, 0.9, 2)
                    cv2.rectangle(annotated, (15, 15), (15 + tw + 20, 15 + th + 20), (0, 255, 0), -1)

                    # 标签文字
                    cv2.putText(annotated, label, (25, 15 + th + 10),
                                cv2.FONT_HERSHEY_SIMPLEX, 0.9, (0, 0, 0), 2)

                    # 中央大字显示水果名称
                    text = fruit['name']
                    (tw, th), _ = cv2.getTextSize(text, cv2.FONT_HERSHEY_SIMPLEX, 2.0, 4)
                    cv2.putText(annotated, text, (w//2 - tw//2, h//2 + th//2),
                                cv2.FONT_HERSHEY_SIMPLEX, 2.0, (0, 255, 0), 4)

                    # 置信度显示
                    conf_text = f"Confidence: {fruit['confidence']*100:.1f}%"
                    (tw2, th2), _ = cv2.getTextSize(conf_text, cv2.FONT_HERSHEY_SIMPLEX, 0.8, 2)
                    cv2.putText(annotated, conf_text, (w//2 - tw2//2, h//2 + th//2 + th + 20),
                                cv2.FONT_HERSHEY_SIMPLEX, 0.8, (0, 255, 0), 2)

                    result["bounding_boxes"].append({
                        "x": 15, "y": 15, "w": w-30, "h": h-30,
                        "label": fruit["name"], "conf": fruit["confidence"]
                    })
                else:
                    print(f"[VisionDaemon] 置信度不足，忽略结果: {fruit['confidence']:.3f} < {min_confidence:.2f}")

        # FPS 显示
        cv2.putText(annotated, f"FPS: {self.last_fps}", (10, h - 10),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.5, (0, 255, 0), 1)

        return result, annotated

    def _http_server(self):
        """HTTP 服务器 - 提供标注帧和结果"""
        daemon = self

        class Handler(BaseHTTPRequestHandler):
            def do_GET(self):
                if self.path == '/frame.jpg' or self.path == '/':
                    with daemon.frame_lock:
                        frame = daemon.annotated_frame

                    if frame is not None:
                        _, buf = cv2.imencode('.jpg', frame, [cv2.IMWRITE_JPEG_QUALITY, 85])
                        data = buf.tobytes()
                        self.send_response(200)
                        self.send_header('Content-Type', 'image/jpeg')
                        self.send_header('Content-Length', str(len(data)))
                        self.send_header('Cache-Control', 'no-cache')
                        self.send_header('Access-Control-Allow-Origin', '*')
                        self.end_headers()
                        self.wfile.write(data)
                    else:
                        self.send_response(204)
                        self.end_headers()

                elif self.path == '/result':
                    with daemon.frame_lock:
                        result = daemon.current_result

                    if result:
                        data = json.dumps(result, ensure_ascii=False).encode('utf-8')
                        self.send_response(200)
                        self.send_header('Content-Type', 'application/json')
                        self.send_header('Content-Length', str(len(data)))
                        self.send_header('Access-Control-Allow-Origin', '*')
                        self.end_headers()
                        self.wfile.write(data)
                    else:
                        self.send_response(200)
                        self.send_header('Content-Type', 'application/json')
                        self.end_headers()
                        self.wfile.write(b'{}')

                else:
                    self.send_response(404)
                    self.end_headers()

            def log_message(self, format, *args):
                pass

        server = HTTPServer(('0.0.0.0', self.http_port), Handler)
        print(f"[VisionDaemon] HTTP 服务器监听端口 {self.http_port}")

        while self.running:
            server.handle_request()

        server.server_close()


def main():
    parser = argparse.ArgumentParser(description='SmartRetail-AI 视觉识别服务')
    parser.add_argument('--port', type=int, default=12346,
                        help='推理端口 (默认: 12346)')
    parser.add_argument('--http-port', type=int, default=8089,
                        help='HTTP 端口 (默认: 8089)')
    parser.add_argument('--hand-model', type=str, default=None,
                        help='手部检测模型路径')
    parser.add_argument('--fruit-model', type=str, default=None,
                        help='水果分类模型路径')

    args = parser.parse_args()

    daemon = VisionDaemon(
        port=args.port,
        http_port=args.http_port,
        hand_model_path=args.hand_model,
        fruit_model_path=args.fruit_model
    )

    def signal_handler(sig, frame):
        print("\n[VisionDaemon] 停止中...")
        daemon.stop()
        sys.exit(0)

    signal.signal(signal.SIGINT, signal_handler)
    signal.signal(signal.SIGTERM, signal_handler)

    if daemon.start():
        print("\n[VisionDaemon] 按 Ctrl+C 停止\n")
        try:
            while daemon.running:
                time.sleep(1)
        except KeyboardInterrupt:
            pass
        finally:
            daemon.stop()
    else:
        sys.exit(1)


if __name__ == "__main__":
    main()

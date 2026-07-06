#!/usr/bin/env python3
"""
SmartRetail-AI Vision Daemon - Simplified & Robust
运行于 K1 开发板 (RISC-V Linux) 或 PC 开发环境
"""

import argparse
import json
import socket
import struct
import threading
import time
import sys
from pathlib import Path

# ===== 依赖检测：cv2 / numpy 缺失时仍能启动（返回错误信息而非崩溃）=====
cv2 = None
np = None
ort = None

try:
    import cv2
except ImportError:
    print("[WARNING] opencv-python 未安装！视觉识别功能不可用。", flush=True)
    print("[WARNING] 请安装: pip3 install opencv-python-headless", flush=True)
except Exception as e:
    print(f"[WARNING] opencv 导入异常: {e}", flush=True)

try:
    import numpy as np
except ImportError:
    print("[WARNING] numpy 未安装！视觉识别功能不可用。", flush=True)
    print("[WARNING] 请安装: pip3 install numpy", flush=True)
except Exception as e:
    print(f"[WARNING] numpy 导入异常: {e}", flush=True)

try:
    import onnxruntime as ort
except ImportError:
    print("[INFO] onnxruntime 未安装，使用 mock 模式", flush=True)
except Exception as e:
    print(f"[WARNING] onnxruntime 导入异常: {e}", flush=True)

# 依赖是否就绪
DEPS_OK = cv2 is not None and np is not None

BASE_DIR = Path(__file__).parent


class HandDetector:
    def __init__(self, model_path=None):
        self.conf_threshold = 0.40
        self.iou_threshold = 0.45
        self.input_size = 640  # 必须与 ONNX 模型导出时的输入尺寸一致
        self.session = None
        self.mock_mode = True

        if not DEPS_OK:
            print("[HandDetector] cv2/numpy 不可用, mock mode", flush=True)
            return

        if ort is None:
            print("[HandDetector] onnxruntime not installed, mock mode")
            return

        if model_path is None:
            model_path = BASE_DIR / "hand_model" / "outputs" / "hand_full_v1" / "weights" / "best.onnx"

        if not Path(model_path).exists():
            print(f"[HandDetector] model not found: {model_path}, mock mode")
            return

        try:
            self.session = ort.InferenceSession(str(model_path), providers=['CPUExecutionProvider'])
            self.input_name = self.session.get_inputs()[0].name
            self.output_names = [o.name for o in self.session.get_outputs()]
            self.mock_mode = False
            # 打印模型输入/输出信息，方便调试
            input_shape = self.session.get_inputs()[0].shape
            print(f"[HandDetector] loaded {model_path}", flush=True)
            print(f"[HandDetector] input: {self.input_name} shape={input_shape}", flush=True)
            print(f"[HandDetector] output_names: {self.output_names}", flush=True)
            # 如果模型输入维度是固定的，自动适配 input_size
            if len(input_shape) == 4 and isinstance(input_shape[2], int) and input_shape[2] > 0:
                self.input_size = input_shape[2]
                print(f"[HandDetector] auto-adapted input_size={self.input_size}", flush=True)
        except Exception as e:
            print(f"[HandDetector] load failed: {e}, mock mode")

    def detect(self, frame):
        if self.mock_mode:
            return self._mock(frame)

        h, w = frame.shape[:2]
        img = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
        scale = self.input_size / max(h, w)
        nw, nh = int(w * scale), int(h * scale)
        img = cv2.resize(img, (nw, nh))
        top, left = (self.input_size - nh) // 2, (self.input_size - nw) // 2
        img = cv2.copyMakeBorder(img, top, self.input_size - nh - top,
                                 left, self.input_size - nw - left,
                                 cv2.BORDER_CONSTANT, value=(114, 114, 114))
        img = img.astype(np.float32) / 255.0
        img = img.transpose(2, 0, 1)
        img = np.expand_dims(img, axis=0)

        outputs = self.session.run(self.output_names, {self.input_name: img})

        predictions = outputs[0]
        if len(predictions.shape) == 3:
            predictions = predictions[0]
        if predictions.shape[0] == 5 and predictions.shape[1] != 5:
            predictions = predictions.T

        if predictions.size == 0:
            return []

        scores = predictions[:, 4]
        if scores.min() < 0 or scores.max() > 1:
            scores = 1 / (1 + np.exp(-np.clip(scores, -20, 20)))

        mask = scores > self.conf_threshold
        predictions = predictions[mask]
        scores = scores[mask]

        if len(predictions) == 0:
            return []

        boxes = predictions[:, :4].copy()
        boxes[:, 0] -= boxes[:, 2] / 2
        boxes[:, 1] -= boxes[:, 3] / 2
        boxes[:, 2] = boxes[:, 0] + boxes[:, 2]
        boxes[:, 3] = boxes[:, 1] + boxes[:, 3]

        boxes[:, [0, 2]] -= left
        boxes[:, [1, 3]] -= top
        boxes /= scale

        boxes[:, [0, 2]] = np.clip(boxes[:, [0, 2]], 0, w)
        boxes[:, [1, 3]] = np.clip(boxes[:, [1, 3]], 0, h)

        indices = cv2.dnn.NMSBoxes(boxes.tolist(), scores.tolist(),
                                     self.conf_threshold, self.iou_threshold)

        results = []
        if len(indices) > 0:
            for i in indices.flatten():
                x1, y1, x2, y2 = boxes[i].astype(int).tolist()
                results.append({
                    "bbox": [x1, y1, x2, y2],
                    "conf": float(scores[i])
                })
        return results

    def _mock(self, frame):
        return []


class FruitClassifier:
    CLASS_NAMES = {0: "apple", 1: "banana", 2: "orange", 3: "pear", 4: "purple"}
    CLASS_NAMES_CN = {0: "苹果", 1: "香蕉", 2: "橙子", 3: "梨", 4: "葡萄"}
    GOODS_IDS = {0: 1, 1: 2, 2: 3, 3: 4, 4: 5}

    # 置信度阈值：低于此值时触发第二次验证推理
    RECONFIRM_THRESHOLD = 0.65

    def __init__(self, model_path=None):
        self.input_size = 112
        self.session = None
        self.mock_mode = True
        self._mean = None
        self._std = None
        self._clahe = None

        if not DEPS_OK:
            print("[FruitClassifier] cv2/numpy 不可用, mock mode", flush=True)
            return

        # 预计算均值和标准差数组，避免每帧重复创建
        self._mean = np.array([0.485, 0.456, 0.406], dtype=np.float32)
        self._std = np.array([0.229, 0.224, 0.225], dtype=np.float32)
        # 预创建 CLAHE 对象，避免每帧重建
        self._clahe = cv2.createCLAHE(clipLimit=2.0, tileGridSize=(4, 4))

        if ort is None:
            print("[FruitClassifier] onnxruntime not installed, mock mode")
            return

        if model_path is None:
            model_path = BASE_DIR / "ai-models" / "fruit-classifier" / "new_by.onnx"

        if not Path(model_path).exists():
            print(f"[FruitClassifier] model not found: {model_path}, mock mode")
            return

        try:
            self.session = ort.InferenceSession(str(model_path), providers=['CPUExecutionProvider'])
            self.input_name = self.session.get_inputs()[0].name
            self.output_names = [o.name for o in self.session.get_outputs()]
            self.mock_mode = False
            # 打印模型输入/输出信息，方便调试
            input_shape = self.session.get_inputs()[0].shape
            print(f"[FruitClassifier] loaded {model_path}", flush=True)
            print(f"[FruitClassifier] input: {self.input_name} shape={input_shape}", flush=True)
            # 如果模型输入维度是固定的，自动适配 input_size
            if len(input_shape) == 4 and isinstance(input_shape[2], int) and input_shape[2] > 0:
                self.input_size = input_shape[2]
                print(f"[FruitClassifier] auto-adapted input_size={self.input_size}", flush=True)
        except Exception as e:
            print(f"[FruitClassifier] load failed: {e}, mock mode")

    def _enhance(self, image):
        lab = cv2.cvtColor(image, cv2.COLOR_BGR2LAB)
        l, a, b = cv2.split(lab)
        l = self._clahe.apply(l)
        lab = cv2.merge([l, a, b])
        enhanced = cv2.cvtColor(lab, cv2.COLOR_LAB2BGR)
        return enhanced

    def _preprocess(self, image):
        """预处理：BGR→RGB→resize→归一化→标准化→CHW"""
        img = cv2.cvtColor(image, cv2.COLOR_BGR2RGB)
        if img.shape[0] != self.input_size or img.shape[1] != self.input_size:
            img = cv2.resize(img, (self.input_size, self.input_size))
        img = img.astype(np.float32) / 255.0
        img = (img - self._mean) / self._std
        img = img.transpose(2, 0, 1)
        img = np.expand_dims(img, axis=0)
        return img

    def _is_blurry(self, image, threshold=80):
        gray = cv2.cvtColor(image, cv2.COLOR_BGR2GRAY)
        laplacian_var = cv2.Laplacian(gray, cv2.CV_64F).var()
        return laplacian_var < threshold, laplacian_var

    def _run_inference(self, tensor):
        """执行一次 ONNX 推理并返回 softmax 概率"""
        out = self.session.run(self.output_names, {self.input_name: tensor})
        logits = out[0][0]
        exp_l = np.exp(logits - np.max(logits))
        return exp_l / exp_l.sum()

    def classify(self, image, already_enhanced=False):
        """优化版分类：默认单次推理，低置信度时追加一次中心偏移裁剪验证
        
        Args:
            image: BGR 格式的 numpy 数组
            already_enhanced: 若为 True 则跳过 CLAHE 增强（避免双重增强）
        """
        if self.mock_mode:
            return self._mock_classify()

        is_blurry, lap_var = self._is_blurry(image)
        if is_blurry:
            return {
                "class_id": -1, "name": "blurry", "name_cn": "画面模糊",
                "confidence": 0.0, "goods_id": 0, "lap_var": float(lap_var)
            }

        # 修复：如果传入的图像已经增强过，则不再重复增强
        enhanced = image if already_enhanced else self._enhance(image)
        h, w = enhanced.shape[:2]
        # 中心裁剪 80% 区域，去除边缘干扰
        ch, cw = int(h * 0.8), int(w * 0.8)
        y1, x1 = (h - ch) // 2, (w - cw) // 2
        center = enhanced[y1:y1+ch, x1:x1+cw]

        # 第一轮：中心区域直接推理
        patch_r = cv2.resize(center, (self.input_size, self.input_size))
        tensor = self._preprocess(patch_r)
        probs = self._run_inference(tensor)

        class_id = int(np.argmax(probs))
        confidence = float(probs[class_id])

        # 第二轮：仅当置信度不足时，用偏移裁剪做验证（最多追加1次推理）
        if confidence < self.RECONFIRM_THRESHOLD:
            ph, pw = int(ch * 0.8), int(cw * 0.8)
            if ph >= self.input_size and pw >= self.input_size:
                sy = max(0, (ch - ph) // 2 - (ch - ph) // 6)
                sx = max(0, (cw - pw) // 2 - (cw - pw) // 6)
                patch2 = center[sy:sy+ph, sx:sx+pw]
                if patch2.shape[0] >= self.input_size and patch2.shape[1] >= self.input_size:
                    patch2_r = cv2.resize(patch2, (self.input_size, self.input_size))
                    tensor2 = self._preprocess(patch2_r)
                    probs2 = self._run_inference(tensor2)
                    # 加权平均：中心裁剪权重 0.7，偏移裁剪权重 0.3
                    probs = probs * 0.7 + probs2 * 0.3
                    class_id = int(np.argmax(probs))
                    confidence = float(probs[class_id])

        return {
            "class_id": class_id,
            "name": self.CLASS_NAMES.get(class_id, "unknown"),
            "name_cn": self.CLASS_NAMES_CN.get(class_id, "未知"),
            "confidence": confidence,
            "goods_id": self.GOODS_IDS.get(class_id, 0)
        }

    def _mock_classify(self):
        import random
        cid = random.randint(0, 4)
        conf = 0.55 + random.random() * 0.35
        return {
            "class_id": cid,
            "name": self.CLASS_NAMES[cid],
            "name_cn": self.CLASS_NAMES_CN[cid],
            "confidence": conf,
            "goods_id": self.GOODS_IDS[cid]
        }


class VisionDaemon:
    def __init__(self, port=12346, http_port=8089):
        self.port = port
        self.http_port = http_port
        self.running = False
        self.hand_detector = HandDetector()
        self.fruit_classifier = FruitClassifier()
        self.current_result = {"goods_id": 0}
        self.result_lock = threading.Lock()
        self.history = []
        self.history_len = 5

    def process_frame(self, frame):
        # 依赖缺失时返回错误信息（而不是崩溃，让 Qt 端能看到具体原因）
        if not DEPS_OK:
            return {
                "goods_id": 0, "goods_name": "error",
                "goods_name_cn": "Python依赖缺失(cv2/numpy)",
                "confidence": 0.0, "category": "error",
                "hand_detected": False, "bounding_boxes": []
            }

        h, w = frame.shape[:2]

        result = {
            "goods_id": 0,
            "goods_name": "",
            "goods_name_cn": "",
            "confidence": 0.0,
            "category": "",
            "hand_detected": False,
            "bounding_boxes": []
        }

        # ===== 手部检测：置信度 >= 0.68 才认为有手 =====
        HAND_CONF_THRESHOLD = 0.68
        hands = self.hand_detector.detect(frame)
        valid_hands = [d for d in hands if d["conf"] >= HAND_CONF_THRESHOLD]

        if valid_hands:
            result["hand_detected"] = True
            result["goods_name_cn"] = "请移开手"
            result["bounding_boxes"] = [
                {"x": d["bbox"][0], "y": d["bbox"][1],
                 "w": d["bbox"][2]-d["bbox"][0], "h": d["bbox"][3]-d["bbox"][1],
                 "label": "hand", "conf": d["conf"]}
                for d in valid_hands[:3]
            ]
        else:
            # 无手部（或置信度不足）：直接传给水果分类模型
            enhanced_frame = self.fruit_classifier._enhance(frame)
            fruit = self.fruit_classifier.classify(enhanced_frame, already_enhanced=True)
            if fruit["confidence"] >= 0.45:
                result["class_id"] = fruit["class_id"]
                result["goods_id"] = fruit["goods_id"]
                result["goods_name"] = fruit["name"]
                result["goods_name_cn"] = fruit["name_cn"]
                result["confidence"] = fruit["confidence"]
                result["category"] = "fruit"
                result["bounding_boxes"] = [
                    {"x": 10, "y": 10, "w": w-20, "h": h-20,
                     "label": fruit["name"], "conf": fruit["confidence"]}
                ]

        if result["category"] == "fruit" and result.get("class_id", -1) >= 0:
            self.history.append((result["class_id"], result["confidence"]))
            if len(self.history) > self.history_len:
                self.history.pop(0)
            votes = {}
            for cid, conf in self.history:
                if cid >= 0 and cid not in votes:
                    votes[cid] = []
                if cid >= 0:
                    votes[cid].append(conf)
            if votes:
                best_cid = max(votes, key=lambda k: (len(votes[k]), np.mean(votes[k])))
                avg_conf = np.mean(votes[best_cid])
                result["goods_id"] = self.fruit_classifier.GOODS_IDS.get(best_cid, 0)
                result["goods_name"] = self.fruit_classifier.CLASS_NAMES.get(best_cid, "unknown")
                result["goods_name_cn"] = self.fruit_classifier.CLASS_NAMES_CN.get(best_cid, "未知")
                result["confidence"] = float(avg_conf)
                result["bounding_boxes"][0]["label"] = result["goods_name"]
                result["bounding_boxes"][0]["conf"] = result["confidence"]
        else:
            self.history.clear()

        with self.result_lock:
            self.current_result = result
        return result

    def _send_json(self, client, obj):
        """安全发送 JSON 响应，不关闭连接"""
        try:
            resp = json.dumps(obj, ensure_ascii=False).encode('utf-8')
            client.sendall(struct.pack('!I', len(resp)) + resp)
        except Exception as e:
            print(f"[VisionDaemon] send error: {e}", flush=True)

    def handle_client(self, client, addr):
        print(f"[VisionDaemon] Client connected: {addr}", flush=True)
        buf = b''
        try:
            while self.running:
                # ===== 读取 4 字节长度头 =====
                while len(buf) < 4:
                    chunk = client.recv(4096)
                    if not chunk:
                        return  # 客户端主动断开
                    buf += chunk

                length = struct.unpack('!I', buf[:4])[0]
                buf = buf[4:]

                # 长度异常：重置缓冲区，发送错误响应，不关闭连接
                if length == 0 or length > 3 * 1024 * 1024:
                    print(f"[VisionDaemon] invalid payload length: {length}, resetting buffer", flush=True)
                    buf = b''
                    self._send_json(client, {
                        "goods_id": 0, "goods_name": "error",
                        "goods_name_cn": "数据长度异常",
                        "confidence": 0.0, "category": "error",
                        "hand_detected": False, "bounding_boxes": []
                    })
                    continue

                # ===== 读取 JPEG 数据 =====
                while len(buf) < length:
                    chunk = client.recv(min(length - len(buf), 65536))
                    if not chunk:
                        return  # 客户端主动断开
                    buf += chunk

                jpeg_data = buf[:length]
                buf = buf[length:]

                # ===== 依赖缺失：返回错误信息，不关闭连接 =====
                if not DEPS_OK:
                    self._send_json(client, {
                        "goods_id": 0, "goods_name": "error",
                        "goods_name_cn": "Python依赖缺失(cv2/numpy)",
                        "confidence": 0.0, "category": "error",
                        "hand_detected": False, "bounding_boxes": []
                    })
                    continue

                # ===== JPEG 解码 =====
                frame = cv2.imdecode(np.frombuffer(jpeg_data, np.uint8), cv2.IMREAD_COLOR)
                if frame is None:
                    # 解码失败：发送错误响应，不关闭连接
                    self._send_json(client, {
                        "goods_id": 0, "goods_name": "error",
                        "goods_name_cn": "图像解码失败",
                        "confidence": 0.0, "category": "error",
                        "hand_detected": False, "bounding_boxes": []
                    })
                    continue

                # ===== 推理（关键修复：捕获异常，不关闭连接）=====
                try:
                    result = self.process_frame(frame)
                except Exception as e:
                    print(f"[VisionDaemon] process_frame error: {e}", flush=True)
                    result = {
                        "goods_id": 0, "goods_name": "error",
                        "goods_name_cn": f"推理异常: {str(e)[:50]}",
                        "confidence": 0.0, "category": "error",
                        "hand_detected": False, "bounding_boxes": []
                    }

                # 调试日志：每 10 帧打印一次推理结果摘要
                self._frame_count = getattr(self, '_frame_count', 0) + 1
                if self._frame_count % 10 == 1:
                    print(f"[VisionDaemon] 帧#{self._frame_count} "
                          f"size={frame.shape[:2]} "
                          f"goods={result.get('goods_name_cn','')} "
                          f"conf={result.get('confidence',0):.2f} "
                          f"hand={result.get('hand_detected',False)} "
                          f"boxes={len(result.get('bounding_boxes',[]))} "
                          f"cat={result.get('category','')}", flush=True)

                self._send_json(client, result)

        except Exception as e:
            print(f"[VisionDaemon] Client error: {e}", flush=True)
        finally:
            client.close()
            print(f"[VisionDaemon] Client disconnected: {addr}", flush=True)

    def start(self):
        self.running = True

        def server_loop():
            srv = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            srv.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
            srv.bind(('0.0.0.0', self.port))
            srv.listen(5)
            srv.settimeout(1)
            print(f"[VisionDaemon] Inference server on port {self.port}")

            while self.running:
                try:
                    client, addr = srv.accept()
                    # 修复：移除 30 秒超时，改为无限等待
                    # Qt 端通过 visionTimer 控制发送频率，无数据时 daemon 应保持连接
                    # 之前的 30 秒超时会导致无摄像头时连接被关闭
                    client.settimeout(None)
                    t = threading.Thread(target=self.handle_client, args=(client, addr), daemon=True)
                    t.start()
                except socket.timeout:
                    continue
                except Exception as e:
                    if self.running:
                        print(f"[VisionDaemon] Server error: {e}")
            srv.close()

        threading.Thread(target=server_loop, daemon=True).start()

        def http_loop():
            from http.server import HTTPServer, BaseHTTPRequestHandler
            daemon = self

            class Handler(BaseHTTPRequestHandler):
                def do_GET(self):
                    if self.path == '/result':
                        with daemon.result_lock:
                            data = json.dumps(daemon.current_result, ensure_ascii=False).encode()
                        self.send_response(200)
                        self.send_header('Content-Type', 'application/json')
                        self.send_header('Access-Control-Allow-Origin', '*')
                        self.end_headers()
                        self.wfile.write(data)
                    else:
                        self.send_response(404)
                        self.end_headers()

                def log_message(self, format, *args):
                    pass

            httpd = HTTPServer(('0.0.0.0', self.http_port), Handler)
            print(f"[VisionDaemon] HTTP server on port {self.http_port}")
            while self.running:
                httpd.handle_request()
            httpd.server_close()

        threading.Thread(target=http_loop, daemon=True).start()
        print("[VisionDaemon] Started")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--port', type=int, default=12346)
    parser.add_argument('--http-port', type=int, default=8089)
    args = parser.parse_args()

    print("=" * 50, flush=True)
    print("SmartRetail-AI Vision Daemon", flush=True)
    print(f"  Python: {sys.version.split()[0]}", flush=True)
    print(f"  Platform: {sys.platform}", flush=True)
    print(f"  cv2: {'OK ' + cv2.__version__ if cv2 else 'MISSING'}", flush=True)
    print(f"  numpy: {'OK ' + np.__version__ if np else 'MISSING'}", flush=True)
    print(f"  onnxruntime: {'OK ' + ort.__version__ if ort else 'MISSING (mock mode)'}", flush=True)
    print(f"  BASE_DIR: {BASE_DIR}", flush=True)
    print("=" * 50, flush=True)

    daemon = VisionDaemon(port=args.port, http_port=args.http_port)

    def sig_handler(sig, frame):
        daemon.running = False
        sys.exit(0)

    import signal
    signal.signal(signal.SIGINT, sig_handler)
    signal.signal(signal.SIGTERM, sig_handler)

    daemon.start()

    while daemon.running:
        time.sleep(1)


if __name__ == "__main__":
    main()

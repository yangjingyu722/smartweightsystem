#!/usr/bin/env python3
"""
SmartRetail-AI 异常防损服务 (antifraud_daemon)
实现 WVDMR 多模态融合防损检测

WVDMR 五维度：
- W (Weight): 重量时序异常检测
- V (Vision): 视觉异常检测
- D (Distance): ToF 测距异常
- M (Motion): 运动检测
- R (RFID): RFID 标签匹配

用法：
    python3 antifraud_daemon.py [--port 12347]
"""

import json
import socket
import threading
import time
import argparse
import signal
import sys
import random
from datetime import datetime
from collections import deque

class AnomalyDetector:
    """WVDMR 多模态异常检测器"""

    def __init__(self):
        # 重量历史（滑动窗口）
        self.weight_history = deque(maxlen=100)
        self.last_weight = 0.0
        self.weight_stable_time = 0

        # 检测阈值
        self.thresholds = {
            "weight_drop": 0.1,        # 重量突降阈值 (kg)
            "weight_spike": 0.5,       # 重量突增阈值 (kg)
            "weight_zero_time": 3.0,   # 重量归零持续时间 (秒)
            "risk_score_warn": 50.0,   # 警告阈值
            "risk_score_alarm": 75.0,  # 告警阈值
        }

        # 告警历史
        self.alarm_history = deque(maxlen=1000)
        self.last_alarm_time = 0
        self.alarm_cooldown = 5.0  # 告警冷却时间（秒）

    def update_weight(self, weight):
        """更新重量数据"""
        self.weight_history.append({
            "weight": weight,
            "timestamp": time.time()
        })
        self.last_weight = weight

    def detect_anomaly(self, weight=None, vision_result=None, rfid_match=None):
        """
        检测异常

        Args:
            weight: 当前重量
            vision_result: 视觉识别结果
            rfid_match: RFID 匹配结果

        Returns:
            WVDMR 分析结果
        """
        result = {
            "risk_score": 0.0,
            "alarm_type": "",
            "weight_score": 0.0,
            "vision_score": 0.0,
            "distance_score": 0.0,
            "motion_score": 0.0,
            "rfid_score": 0.0,
            "is_fraud": False,
            "description": "",
            "capture_image": ""
        }

        # W 维度：重量异常检测
        result["weight_score"] = self._detect_weight_anomaly(weight)

        # V 维度：视觉异常检测
        result["vision_score"] = self._detect_vision_anomaly(vision_result)

        # D 维度：ToF 测距（模拟）
        result["distance_score"] = self._detect_distance_anomaly()

        # M 维度：运动检测（模拟）
        result["motion_score"] = self._detect_motion_anomaly()

        # R 维度：RFID 匹配
        result["rfid_score"] = self._detect_rfid_anomaly(rfid_match)

        # 综合风险评分（加权平均）
        weights = {"w": 0.3, "v": 0.25, "d": 0.15, "m": 0.15, "r": 0.15}
        result["risk_score"] = (
            result["weight_score"] * weights["w"] +
            result["vision_score"] * weights["v"] +
            result["distance_score"] * weights["d"] +
            result["motion_score"] * weights["m"] +
            result["rfid_score"] * weights["r"]
        ) * 100

        # 判定是否异常
        if result["risk_score"] >= self.thresholds["risk_score_alarm"]:
            result["is_fraud"] = True
            result["alarm_type"] = self._determine_alarm_type(result)
            result["description"] = self._generate_description(result)

        return result

    def _detect_weight_anomaly(self, weight):
        """重量异常检测"""
        if weight is None:
            return 0.0

        score = 0.0
        self.update_weight(weight)

        if len(self.weight_history) < 2:
            return 0.0

        # 获取上一次重量
        prev_weight = self.weight_history[-2]["weight"] if len(self.weight_history) >= 2 else weight
        weight_diff = weight - prev_weight

        # 检测重量突降（可能有人拿走商品）
        if weight_diff < -self.thresholds["weight_drop"]:
            score = min(1.0, abs(weight_diff) / self.thresholds["weight_spike"])

        # 检测重量归零（可能秤盘被清空）
        if weight < 0.01 and prev_weight > 0.1:
            score = 0.8

        # 检测重量异常增加（可能放了其他东西）
        if weight_diff > self.thresholds["weight_spike"]:
            score = min(0.6, weight_diff / 1.0)

        return score

    def _detect_vision_anomaly(self, vision_result):
        """视觉异常检测"""
        if vision_result is None:
            return 0.0

        score = 0.0

        # 检测手部遮挡
        if vision_result.get("hand_detected", False):
            score = max(score, 0.9)

        # 检测异物
        if vision_result.get("foreign_object", False):
            score = max(score, 0.8)

        # 检测遮挡
        if vision_result.get("occlusion", False):
            score = max(score, 0.7)

        return score

    def _detect_distance_anomaly(self):
        """ToF 测距异常检测（模拟）"""
        # 模拟 ToF 传感器数据
        # 正常情况：商品在秤盘上，距离较近
        # 异常情况：手伸入，距离变化
        return random.uniform(0.0, 0.3)

    def _detect_motion_anomaly(self):
        """运动检测（模拟）"""
        # 模拟运动传感器
        # 正常情况：无异常运动
        # 异常情况：快速移动、遮挡
        return random.uniform(0.0, 0.2)

    def _detect_rfid_anomaly(self, rfid_match):
        """RFID 匹配检测"""
        if rfid_match is None:
            return 0.0

        # RFID 不匹配
        if not rfid_match.get("matched", True):
            return 0.9

        # RFID 信号弱
        if rfid_match.get("signal_strength", 100) < 50:
            return 0.3

        return 0.0

    def _determine_alarm_type(self, result):
        """根据各维度得分确定告警类型"""
        scores = {
            "underweight": result["weight_score"],
            "hand_cover": result["vision_score"] if result["vision_score"] > 0.5 else 0,
            "foreign_object": result["vision_score"] if result["vision_score"] > 0.5 else 0,
            "rfid_mismatch": result["rfid_score"],
            "multi_modal": result["risk_score"] / 100.0
        }

        # 选择得分最高的类型
        max_type = max(scores, key=scores.get)

        # 特殊规则
        if result["weight_score"] > 0.7 and result["vision_score"] > 0.5:
            return "multi_modal"

        return max_type

    def _generate_description(self, result):
        """生成告警描述"""
        descriptions = {
            "underweight": f"称重异常：重量变化异常，风险评分 {result['risk_score']:.1f}",
            "overweight": f"超重异常：商品重量超出预期，风险评分 {result['risk_score']:.1f}",
            "hand_cover": f"遮挡检测：检测到手部遮挡，视觉得分 {result['vision_score']:.2f}",
            "foreign_object": f"异物检测：秤盘上检测到异物，视觉得分 {result['vision_score']:.2f}",
            "rfid_mismatch": f"RFID不匹配：商品标签与识别结果不一致，RFID得分 {result['rfid_score']:.2f}",
            "multi_modal": f"多模态告警：WVDMR综合评分过高 {result['risk_score']:.1f}"
        }

        return descriptions.get(result["alarm_type"], f"未知异常，风险评分 {result['risk_score']:.1f}")

    def should_report_alarm(self):
        """检查是否应该上报告警（冷却时间）"""
        now = time.time()
        if now - self.last_alarm_time >= self.alarm_cooldown:
            self.last_alarm_time = now
            return True
        return False


class AntiFraudDaemon:
    """异常防损服务"""

    def __init__(self, port=12347):
        self.port = port
        self.running = False
        self.detector = AnomalyDetector()
        self.clients = []
        self.clients_lock = threading.Lock()

        # 传感器数据
        self.current_weight = 0.0
        self.current_vision = None
        self.current_rfid = None

        print(f"[AntiFraudDaemon] 初始化完成")
        print(f"  端口: {port}")
        print(f"  告警阈值: {self.detector.thresholds['risk_score_alarm']}")

    def start(self):
        """启动服务"""
        self.running = True

        # 启动 TCP 服务器
        threading.Thread(target=self._server, daemon=True).start()

        # 启动检测循环
        threading.Thread(target=self._detection_loop, daemon=True).start()

        print(f"[AntiFraudDaemon] 服务已启动")
        print(f"  等待 Qt 终端连接到端口 {self.port}...")

        return True

    def stop(self):
        """停止服务"""
        self.running = False
        with self.clients_lock:
            for client in self.clients:
                try:
                    client.close()
                except:
                    pass
            self.clients.clear()
        print("[AntiFraudDaemon] 服务已停止")

    def _server(self):
        """TCP 服务器"""
        server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        server.bind(('0.0.0.0', self.port))
        server.listen(5)
        server.settimeout(1)

        print(f"[AntiFraudDaemon] TCP 服务器监听端口 {self.port}")

        while self.running:
            try:
                client, addr = server.accept()
                print(f"[AntiFraudDaemon] Qt 终端连接: {addr}")
                with self.clients_lock:
                    self.clients.append(client)

                # 启动客户端处理线程
                threading.Thread(target=self._handle_client, args=(client,), daemon=True).start()
            except socket.timeout:
                continue
            except Exception as e:
                if self.running:
                    print(f"[AntiFraudDaemon] 服务器错误: {e}")

        server.close()

    def _handle_client(self, client):
        """处理客户端连接（接收传感器数据）"""
        client.settimeout(5)
        buffer = b''

        try:
            while self.running:
                data = client.recv(4096)
                if not data:
                    break

                buffer += data
                while b'\n' in buffer:
                    line, buffer = buffer.split(b'\n', 1)
                    if line:
                        self._process_sensor_data(line)
        except Exception as e:
            print(f"[AntiFraudDaemon] 客户端错误: {e}")
        finally:
            with self.clients_lock:
                if client in self.clients:
                    self.clients.remove(client)
            client.close()

    def _process_sensor_data(self, data):
        """处理传感器数据"""
        try:
            msg = json.loads(data.decode('utf-8'))
            data_type = msg.get("type", "")

            if data_type == "weight":
                self.current_weight = msg.get("weight", 0.0)
            elif data_type == "vision":
                self.current_vision = msg
            elif data_type == "rfid":
                self.current_rfid = msg

        except Exception as e:
            print(f"[AntiFraudDaemon] 数据解析错误: {e}")

    def _detection_loop(self):
        """异常检测循环"""
        print("[AntiFraudDaemon] 检测循环已启动")

        while self.running:
            try:
                # 运行异常检测
                result = self.detector.detect_anomaly(
                    weight=self.current_weight,
                    vision_result=self.current_vision,
                    rfid_match=self.current_rfid
                )

                # 如果检测到异常且超过冷却时间
                if result["is_fraud"] and self.detector.should_report_alarm():
                    print(f"[AntiFraudDaemon] 检测到异常: {result['alarm_type']} "
                          f"风险: {result['risk_score']:.1f}")

                    # 发送给所有客户端
                    self._broadcast_result(result)

                # 即使没有异常，也定期发送状态更新
                elif int(time.time()) % 2 == 0:  # 每2秒发送一次
                    self._broadcast_result(result)

                time.sleep(0.5)  # 500ms 检测一次

            except Exception as e:
                print(f"[AntiFraudDaemon] 检测错误: {e}")
                time.sleep(1)

    def _broadcast_result(self, result):
        """广播结果给所有客户端"""
        message = json.dumps(result, ensure_ascii=False) + "\n"
        data = message.encode('utf-8')

        with self.clients_lock:
            disconnected = []
            for client in self.clients:
                try:
                    client.sendall(data)
                except:
                    disconnected.append(client)

            for client in disconnected:
                self.clients.remove(client)
                try:
                    client.close()
                except:
                    pass


def main():
    parser = argparse.ArgumentParser(description='SmartRetail-AI 异常防损服务')
    parser.add_argument('--port', type=int, default=12347,
                        help='TCP 端口 (默认: 12347)')

    args = parser.parse_args()

    daemon = AntiFraudDaemon(port=args.port)

    def signal_handler(sig, frame):
        print("\n[AntiFraudDaemon] 停止中...")
        daemon.stop()
        sys.exit(0)

    signal.signal(signal.SIGINT, signal_handler)
    signal.signal(signal.SIGTERM, signal_handler)

    if daemon.start():
        print("\n[AntiFraudDaemon] 按 Ctrl+C 停止\n")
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

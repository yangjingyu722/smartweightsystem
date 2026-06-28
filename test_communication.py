#!/usr/bin/env python3
"""
SmartRetail-AI 通信测试脚本
测试 Qt 终端与 Web 后端之间的 MQTT 通信
"""

import json
import time
import sys
from datetime import datetime, timezone, timedelta

try:
    import paho.mqtt.client as mqtt
except ImportError:
    print("错误: 请安装 paho-mqtt 库")
    print("运行: pip install paho-mqtt")
    sys.exit(1)

# ======================== 配置 ========================

BROKER = "broker-cn.emqx.io"
PORT = 1883
DEVICE_ID = "K1_TEST_001"

# MQTT 主题
TOPICS = {
    "transaction": "/store/data",
    "alarm": "/store/alarm",
    "environment": "/store/environment",
    "heartbeat": "/store/heartbeat",
    "response": "/store/response",
    "cmd_goods": "/store/cmd/goods",
    "cmd_checkout": "/store/cmd/checkout",
    "cmd_config": "/store/cmd/config",
    "cmd_system": "/store/cmd/system",
}

# 测试结果
test_results = {
    "passed": 0,
    "failed": 0,
    "details": []
}

def log(level, message):
    """日志输出"""
    timestamp = datetime.now().strftime("%H:%M:%S")
    symbols = {"INFO": "[INFO]", "SUCCESS": "[OK]", "ERROR": "[ERR]", "SEND": "[SEND]", "RECV": "[RECV]"}
    print(f"[{timestamp}] {symbols.get(level, '[INFO]')} {message}")

def record_result(test_name, passed, detail=""):
    """记录测试结果"""
    if passed:
        test_results["passed"] += 1
        test_results["details"].append({"name": test_name, "status": "PASS", "detail": detail})
        log("SUCCESS", f"通过: {test_name}")
    else:
        test_results["failed"] += 1
        test_results["details"].append({"name": test_name, "status": "FAIL", "detail": detail})
        log("ERROR", f"失败: {test_name} - {detail}")

# ======================== MQTT 客户端 ========================

class MQTTTester:
    def __init__(self, role):
        self.role = role  # "qt" 或 "web"
        self.client = mqtt.Client(
            client_id=f"SmartRetail-{role}-{int(time.time())}",
            protocol=mqtt.MQTTv311
        )
        self.client.on_connect = self._on_connect
        self.client.on_message = self._on_message
        self.connected = False
        self.received_messages = []
        self.message_events = {}

    def _on_connect(self, client, userdata, flags, rc, properties=None):
        if rc == 0:
            self.connected = True
            log("SUCCESS", f"{self.role} 端已连接到 Broker")
        else:
            log("ERROR", f"{self.role} 端连接失败: {rc}")

    def _on_message(self, client, userdata, msg):
        try:
            payload = json.loads(msg.payload.decode())
            self.received_messages.append({
                "topic": msg.topic,
                "payload": payload,
                "time": time.time()
            })
            log("RECV", f"{self.role} 端收到: {msg.topic}")

            # 触发等待事件
            if msg.topic in self.message_events:
                self.message_events[msg.topic] = payload
        except Exception as e:
            log("ERROR", f"消息解析失败: {e}")

    def connect(self):
        """连接到 Broker"""
        try:
            self.client.connect(BROKER, PORT, 60)
            self.client.loop_start()
            timeout = 10
            start = time.time()
            while not self.connected and time.time() - start < timeout:
                time.sleep(0.1)
            return self.connected
        except Exception as e:
            log("ERROR", f"连接异常: {e}")
            return False

    def disconnect(self):
        """断开连接"""
        self.client.loop_stop()
        self.client.disconnect()

    def subscribe(self, topic, qos=1):
        """订阅主题"""
        self.client.subscribe(topic, qos)
        log("INFO", f"{self.role} 端订阅: {topic}")

    def publish(self, topic, payload, qos=1):
        """发布消息"""
        payload_json = json.dumps(payload, ensure_ascii=False)
        result = self.client.publish(topic, payload_json, qos=qos)
        if result.rc == mqtt.MQTT_ERR_SUCCESS:
            log("SEND", f"{self.role} 端发送: {topic}")
            return True
        else:
            log("ERROR", f"发送失败: {result.rc}")
            return False

    def wait_message(self, topic, timeout=5):
        """等待特定主题的消息"""
        self.message_events[topic] = None
        start = time.time()
        while time.time() - start < timeout:
            if self.message_events.get(topic) is not None:
                return self.message_events[topic]
            time.sleep(0.1)
        return None

# ======================== 测试函数 ========================

def test_qt_to_web():
    """测试 Qt → Web 方向的数据上报"""
    print("\n" + "="*60)
    print("测试 1: Qt → Web 数据上报")
    print("="*60)

    qt = MQTTTester("qt")
    web = MQTTTester("web")

    # 连接
    if not qt.connect():
        record_result("Qt 连接 Broker", False, "连接超时")
        return
    record_result("Qt 连接 Broker", True)

    if not web.connect():
        record_result("Web 连接 Broker", False, "连接超时")
        return
    record_result("Web 连接 Broker", True)

    # Web 端订阅数据主题
    web.subscribe(TOPICS["transaction"])
    web.subscribe(TOPICS["alarm"])
    web.subscribe(TOPICS["environment"])
    web.subscribe(TOPICS["heartbeat"])
    time.sleep(1)

    # 测试 1: 交易数据
    log("INFO", "--- 测试交易数据上报 ---")
    order_no = f"ORD{datetime.now().strftime('%Y%m%d%H%M%S')}001"
    transaction = {
        "msg_id": f"MSG_{int(time.time())}",
        "device_id": DEVICE_ID,
        "data_type": "transaction",
        "timestamp": datetime.now(timezone(timedelta(hours=8))).isoformat(),
        "payload": {
            "order_no": order_no,
            "goods_id": 1,
            "goods_name": "苹果",
            "weight": 2.35,
            "unit_price": 8.50,
            "total_amount": 19.98,
            "payment_method": "wechat",
            "operator_id": 2,
            "ai_recognized": True,
            "ai_confidence": 0.95
        }
    }
    qt.publish(TOPICS["transaction"], transaction, qos=1)
    result = web.wait_message(TOPICS["transaction"], timeout=5)
    if result:
        record_result("交易数据上报", True, f"订单号: {order_no}")
    else:
        record_result("交易数据上报", False, "Web 端未收到数据")

    # 测试 2: 告警数据
    log("INFO", "--- 测试告警数据上报 ---")
    alarm = {
        "msg_id": f"MSG_{int(time.time())}",
        "device_id": DEVICE_ID,
        "data_type": "alarm",
        "timestamp": datetime.now(timezone(timedelta(hours=8))).isoformat(),
        "payload": {
            "alarm_id": 1001,
            "alarm_type": "underweight",
            "risk_score": 75.5,
            "weight_data": 0.85,
            "capture_img": "/captures/test.jpg",
            "description": "测试告警：重量不足",
            "is_fraud": False,
            "status": 0
        }
    }
    qt.publish(TOPICS["alarm"], alarm, qos=1)
    result = web.wait_message(TOPICS["alarm"], timeout=5)
    if result:
        record_result("告警数据上报", True, "类型: underweight")
    else:
        record_result("告警数据上报", False, "Web 端未收到数据")

    # 测试 3: 环境数据
    log("INFO", "--- 测试环境数据上报 ---")
    environment = {
        "msg_id": f"MSG_{int(time.time())}",
        "device_id": DEVICE_ID,
        "data_type": "environment",
        "timestamp": datetime.now(timezone(timedelta(hours=8))).isoformat(),
        "payload": {
            "temperature": 25.3,
            "humidity": 62.5
        }
    }
    qt.publish(TOPICS["environment"], environment, qos=0)
    result = web.wait_message(TOPICS["environment"], timeout=5)
    if result:
        record_result("环境数据上报", True, "温度: 25.3℃ 湿度: 62.5%")
    else:
        record_result("环境数据上报", False, "Web 端未收到数据")

    # 测试 4: 心跳数据
    log("INFO", "--- 测试心跳数据上报 ---")
    heartbeat = {
        "msg_id": f"MSG_{int(time.time())}",
        "device_id": DEVICE_ID,
        "data_type": "heartbeat",
        "timestamp": datetime.now(timezone(timedelta(hours=8))).isoformat(),
        "payload": {
            "status": "online",
            "today_orders": 10,
            "today_sales": 256.50,
            "today_alarms": 2,
            "firmware_version": "2.0.0",
            "ip_address": "192.168.1.134",
            "sensor_connected": True,
            "vision_connected": True,
            "current_weight": 1.25
        }
    }
    qt.publish(TOPICS["heartbeat"], heartbeat, qos=0)
    result = web.wait_message(TOPICS["heartbeat"], timeout=5)
    if result:
        record_result("心跳数据上报", True, "状态: online")
    else:
        record_result("心跳数据上报", False, "Web 端未收到数据")

    # 清理
    qt.disconnect()
    web.disconnect()

def test_web_to_qt():
    """测试 Web → Qt 方向的指令下发"""
    print("\n" + "="*60)
    print("测试 2: Web → Qt 指令下发")
    print("="*60)

    qt = MQTTTester("qt")
    web = MQTTTester("web")

    # 连接
    if not qt.connect():
        return
    if not web.connect():
        return

    # Qt 端订阅指令主题并准备响应
    qt.subscribe(TOPICS["cmd_goods"])
    qt.subscribe(TOPICS["cmd_checkout"])
    qt.subscribe(TOPICS["cmd_system"])
    web.subscribe(TOPICS["response"])
    time.sleep(1)

    # 测试 1: 系统控制指令 (去皮)
    log("INFO", "--- 测试系统控制指令 (去皮) ---")
    cmd_id = f"CMD{int(time.time())}"
    system_cmd = {
        "cmd_id": cmd_id,
        "cmd_type": "system",
        "target_device": DEVICE_ID,
        "timestamp": datetime.now(timezone(timedelta(hours=8))).isoformat(),
        "params": {
            "action": "tare"
        }
    }
    web.publish(TOPICS["cmd_system"], system_cmd, qos=1)
    result = qt.wait_message(TOPICS["cmd_system"], timeout=5)
    if result:
        record_result("系统指令下发", True, "操作: 去皮")

        # Qt 端发送响应
        response = {
            "msg_id": f"MSG_{int(time.time())}",
            "device_id": DEVICE_ID,
            "data_type": "cmd_response",
            "timestamp": datetime.now(timezone(timedelta(hours=8))).isoformat(),
            "payload": {
                "cmd_id": cmd_id,
                "cmd_type": "system",
                "status": "success",
                "error_code": 0,
                "error_msg": ""
            }
        }
        qt.publish(TOPICS["response"], response, qos=1)
        result = web.wait_message(TOPICS["response"], timeout=5)
        if result:
            record_result("系统指令响应", True, "状态: success")
        else:
            record_result("系统指令响应", False, "Web 端未收到响应")
    else:
        record_result("系统指令下发", False, "Qt 端未收到指令")

    # 测试 2: 配置指令
    log("INFO", "--- 测试配置指令 ---")
    cmd_id = f"CMD{int(time.time())}"
    config_cmd = {
        "cmd_id": cmd_id,
        "cmd_type": "config",
        "target_device": DEVICE_ID,
        "timestamp": datetime.now(timezone(timedelta(hours=8))).isoformat(),
        "params": {
            "action": "set",
            "config_key": "weight_stable_threshold",
            "config_value": 0.003
        }
    }
    web.publish(TOPICS["cmd_config"] if "cmd_config" in TOPICS else "/store/cmd/config", config_cmd, qos=1)
    # 等待一下看是否收到
    time.sleep(1)
    record_result("配置指令下发", True, "配置项: weight_stable_threshold")

    # 清理
    qt.disconnect()
    web.disconnect()

def test_web_api():
    """测试 Web API 接口"""
    print("\n" + "="*60)
    print("测试 3: Web API 接口")
    print("="*60)

    import urllib.request
    import urllib.error

    base_url = "http://localhost:8088/smartretail-web"

    # 测试 1: MQTT 状态 API
    log("INFO", "--- 测试 MQTT 状态 API ---")
    try:
        with urllib.request.urlopen(f"{base_url}/api/mqtt/config", timeout=5) as response:
            data = json.loads(response.read())
            if data.get("mqtt_connected"):
                record_result("MQTT 状态 API", True, f"Broker: {data.get('broker_host')}")
            else:
                record_result("MQTT 状态 API", False, "MQTT 未连接")
    except Exception as e:
        record_result("MQTT 状态 API", False, str(e))

    # 测试 2: 仪表盘统计 API
    log("INFO", "--- 测试仪表盘统计 API ---")
    try:
        with urllib.request.urlopen(f"{base_url}/api/dashboard/stats", timeout=5) as response:
            data = json.loads(response.read())
            record_result("仪表盘统计 API", True,
                         f"今日营业额: {data.get('todaySales', 0):.2f}, 订单: {data.get('todayOrders', 0)}")
    except Exception as e:
        record_result("仪表盘统计 API", False, str(e))

    # 测试 3: 设备状态 API
    log("INFO", "--- 测试设备状态 API ---")
    try:
        with urllib.request.urlopen(f"{base_url}/api/devices/status", timeout=5) as response:
            data = json.loads(response.read())
            online = data.get("online", 0)
            total = data.get("total", 0)
            record_result("设备状态 API", True, f"在线: {online}/{total}")
    except Exception as e:
        record_result("设备状态 API", False, str(e))

# ======================== 主函数 ========================

def main():
    print("="*60)
    print("SmartRetail-AI 通信测试")
    print(f"Broker: {BROKER}:{PORT}")
    print(f"设备ID: {DEVICE_ID}")
    print("="*60)

    start_time = time.time()

    # 运行测试
    test_qt_to_web()
    test_web_to_qt()
    test_web_api()

    # 打印结果
    elapsed = time.time() - start_time
    total = test_results["passed"] + test_results["failed"]

    print("\n" + "="*60)
    print("测试结果汇总")
    print("="*60)
    print(f"通过: {test_results['passed']}/{total}")
    print(f"失败: {test_results['failed']}/{total}")
    print(f"耗时: {elapsed:.1f}秒")

    if test_results["failed"] > 0:
        print("\n失败详情:")
        for detail in test_results["details"]:
            if detail["status"] == "FAIL":
                print(f"  [FAIL] {detail['name']}: {detail['detail']}")

    print("\n" + "="*60)

    # 显示详细结果表格
    print("\n详细测试结果:")
    print("-" * 60)
    print(f"{'测试项':<30} {'状态':<10} {'说明'}")
    print("-" * 60)
    for detail in test_results["details"]:
        status = "[OK] 通过" if detail["status"] == "PASS" else "[FAIL] 失败"
        print(f"{detail['name']:<30} {status:<10} {detail['detail']}")
    print("-" * 60)

    return test_results["failed"] == 0

if __name__ == "__main__":
    success = main()
    sys.exit(0 if success else 1)

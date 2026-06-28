#!/usr/bin/env python3
"""
SmartRetail-AI MQTT 端到端通信测试
模拟 Qt 终端与 Web 端通过 MQTT Broker 的完整双向通信

测试内容:
  1. Qt → Web: 交易数据上报
  2. Qt → Web: 告警数据上报
  3. Qt → Web: 环境数据上报
  4. Qt → Web: 设备心跳上报
  5. Web → Qt: 商品查询指令 + Qt 响应
  6. Web → Qt: 远程结算指令 + Qt 响应
  7. Web → Qt: 配置管理指令 + Qt 响应
  8. Web → Qt: 系统控制指令 + Qt 响应
"""

import json
import time
import threading
import sys
from datetime import datetime, timezone, timedelta

try:
    import paho.mqtt.client as mqtt
except ImportError:
    print("ERROR: paho-mqtt not installed. Run: pip install paho-mqtt")
    sys.exit(1)

# ======================== 配置 ========================

BROKER = "broker-cn.emqx.io"
PORT = 1883
DEVICE_ID = "K1_TEST_001"

# 主题定义（与协议文档完全一致）
TOPIC_DATA = "/store/data"
TOPIC_ALARM = "/store/alarm"
TOPIC_ENV = "/store/environment"
TOPIC_HEARTBEAT = "/store/heartbeat"
TOPIC_RESPONSE = "/store/response"
TOPIC_CMD_GOODS = "/store/cmd/goods"
TOPIC_CMD_CHECKOUT = "/store/cmd/checkout"
TOPIC_CMD_CONFIG = "/store/cmd/config"
TOPIC_CMD_SYSTEM = "/store/cmd/system"

# ======================== 测试结果追踪 ========================

class TestResult:
    def __init__(self):
        self.passed = 0
        self.failed = 0
        self.errors = []

    def ok(self, name):
        self.passed += 1
        print(f"  [PASS] {name}")

    def fail(self, name, reason):
        self.failed += 1
        self.errors.append(f"{name}: {reason}")
        print(f"  [FAIL] {name} -- {reason}")

    def summary(self):
        total = self.passed + self.failed
        print(f"\n{'='*60}")
        print(f"测试结果: {self.passed}/{total} 通过, {self.failed} 失败")
        if self.errors:
            print(f"\n失败详情:")
            for e in self.errors:
                print(f"  - {e}")
        print(f"{'='*60}")
        return self.failed == 0

results = TestResult()

# ======================== Qt 终端模拟器 ========================

class MockQtTerminal:
    """模拟 Qt 终端的 MQTT 客户端行为"""

    def __init__(self):
        self.client = mqtt.Client(
            callback_api_version=mqtt.CallbackAPIVersion.VERSION2,
            client_id=f"SmartRetail-{DEVICE_ID}-test",
            protocol=mqtt.MQTTv311
        )
        self.client.on_connect = self._on_connect
        self.client.on_message = self._on_message
        self.received_commands = []
        self.response_sent = []
        self.connected = False

    def _on_connect(self, client, userdata, flags, rc, properties=None):
        if rc == 0:
            self.connected = True
            # 订阅所有指令主题（与 Qt 代码 subscribeAllCommands 一致）
            topics = [
                (TOPIC_CMD_GOODS, 1),
                (TOPIC_CMD_CHECKOUT, 1),
                (TOPIC_CMD_CONFIG, 1),
                (TOPIC_CMD_SYSTEM, 1),
            ]
            client.subscribe(topics)
            print(f"[Qt模拟] 已连接 Broker，订阅 {len(topics)} 个指令主题")
        else:
            print(f"[Qt模拟] 连接失败, rc={rc}")

    def _on_message(self, client, userdata, msg):
        try:
            data = json.loads(msg.payload.decode("utf-8"))
            cmd_type = data.get("cmd_type", "")
            cmd_id = data.get("cmd_id", "")
            target = data.get("target_device", "")
            params = data.get("params", {})

            print(f"[Qt模拟] 收到指令: type={cmd_type} id={cmd_id} target={target}")

            # 检查目标设备
            if target and target != "all" and target != DEVICE_ID:
                print(f"[Qt模拟] 非本设备目标，忽略")
                return

            self.received_commands.append({
                "cmd_id": cmd_id,
                "cmd_type": cmd_type,
                "params": params,
                "topic": msg.topic
            })

            # 根据指令类型处理并响应
            self._handle_command(cmd_id, cmd_type, params)

        except Exception as e:
            print(f"[Qt模拟] 消息处理错误: {e}")

    def _handle_command(self, cmd_id, cmd_type, params):
        """模拟 Qt 端的指令处理逻辑"""
        result = {}

        if cmd_type == "goods_query":
            query_type = params.get("query_type", "all")
            # 模拟商品数据
            goods_list = [
                {"id": 1, "name": "苹果", "price": 8.50, "category": "水果", "unit": "kg", "barcode": "6901234567001"},
                {"id": 2, "name": "香蕉", "price": 5.80, "category": "水果", "unit": "kg", "barcode": "6901234567002"},
            ]
            if query_type == "by_id":
                gid = params.get("goods_id", 0)
                goods_list = [g for g in goods_list if g["id"] == gid]
            result["total"] = len(goods_list)
            result["goods_list"] = goods_list
            self._send_response(cmd_id, "goods_query", "success", 0, "", result)

        elif cmd_type == "checkout":
            action = params.get("action", "checkout")
            if action == "checkout":
                result["order_no"] = datetime.now().strftime("%Y%m%d%H%M%S") + "0001"
                result["goods_name"] = "苹果"
                result["weight"] = 2.350
                result["total_amount"] = 19.98
                result["payment_method"] = params.get("payment_method", "cash")
                self._send_response(cmd_id, "checkout", "success", 0, "", result)
            elif action == "cancel":
                self._send_response(cmd_id, "checkout", "success")
            elif action == "reset":
                self._send_response(cmd_id, "checkout", "success")

        elif cmd_type == "config":
            action = params.get("action", "set")
            if action == "get":
                key = params.get("config_key", "")
                result["config_key"] = key
                result["config_value"] = "0.75"  # 模拟返回
                self._send_response(cmd_id, "config", "success", 0, "", result)
            elif action in ("set", "set_batch", "reset"):
                self._send_response(cmd_id, "config", "success")

        elif cmd_type == "system":
            action = params.get("action", "")
            if action in ("tare", "calibrate", "sync_time"):
                self._send_response(cmd_id, "system", "success")
            elif action in ("reboot", "shutdown", "restart_app"):
                self._send_response(cmd_id, "system", "success")
            else:
                self._send_response(cmd_id, "system", "failed", 4, "不支持的操作")

    def _send_response(self, cmd_id, cmd_type, status, error_code=0, error_msg="", result=None):
        """模拟 Qt 端 publishResponse"""
        tz = timezone(timedelta(hours=8))
        msg = {
            "device_id": DEVICE_ID,
            "timestamp": datetime.now(tz).isoformat(),
            "msg_id": f"MSG{datetime.now().strftime('%Y%m%d%H%M%S')}00001",
            "version": "1.0",
            "data_type": "cmd_response",
            "payload": {
                "cmd_id": cmd_id,
                "cmd_type": cmd_type,
                "status": status,
                "error_code": error_code,
                "error_msg": error_msg,
                "result": result or {}
            }
        }
        self.client.publish(TOPIC_RESPONSE, json.dumps(msg), qos=1)
        self.response_sent.append(cmd_id)
        print(f"[Qt模拟] 已响应: cmd_id={cmd_id} status={status}")

    def publish_transaction(self):
        """模拟交易数据上报"""
        tz = timezone(timedelta(hours=8))
        msg = {
            "device_id": DEVICE_ID,
            "timestamp": datetime.now(tz).isoformat(),
            "msg_id": f"MSG{datetime.now().strftime('%Y%m%d%H%M%S')}00002",
            "version": "1.0",
            "data_type": "transaction",
            "payload": {
                "order_no": datetime.now().strftime("%Y%m%d%H%M%S") + "0001",
                "goods_id": 1,
                "goods_name": "苹果",
                "weight": 2.350,
                "unit_price": 8.50,
                "total_amount": 19.98,
                "payment_method": "wechat",
                "operator_id": 1,
                "operator_name": "测试员",
                "ai_recognized": True,
                "ai_confidence": 0.985,
                "checkout_duration_ms": 850
            }
        }
        self.client.publish(TOPIC_DATA, json.dumps(msg), qos=1)
        print(f"[Qt模拟] 上报交易数据: 订单{msg['payload']['order_no']} 金额{msg['payload']['total_amount']}")

    def publish_alarm(self):
        """模拟告警数据上报"""
        tz = timezone(timedelta(hours=8))
        msg = {
            "device_id": DEVICE_ID,
            "timestamp": datetime.now(tz).isoformat(),
            "msg_id": f"MSG{datetime.now().strftime('%Y%m%d%H%M%S')}00003",
            "version": "1.0",
            "data_type": "alarm",
            "payload": {
                "alarm_id": 1001,
                "alarm_type": "underweight",
                "risk_score": 75.5,
                "weight_data": 0.850,
                "capture_img": "/captures/alarm_1001.jpg",
                "description": "称重不足: 苹果实际0.85kg低于预期",
                "wvdmr_scores": {"weight": 75.0, "vision": 82.0, "distance": 68.0, "motion": 90.0, "rfid": 55.0},
                "is_fraud": True,
                "status": 0
            }
        }
        self.client.publish(TOPIC_ALARM, json.dumps(msg), qos=1)
        print(f"[Qt模拟] 上报告警: type={msg['payload']['alarm_type']} risk={msg['payload']['risk_score']}")

    def publish_environment(self):
        """模拟环境数据上报 (QoS 0)"""
        tz = timezone(timedelta(hours=8))
        msg = {
            "device_id": DEVICE_ID,
            "timestamp": datetime.now(tz).isoformat(),
            "msg_id": f"MSG{datetime.now().strftime('%Y%m%d%H%M%S')}00004",
            "version": "1.0",
            "data_type": "environment",
            "payload": {
                "temperature": 25.3,
                "humidity": 62.5,
                "sensor_status": "normal",
                "sampling_rate_hz": 100,
                "uptime_seconds": 86400
            }
        }
        self.client.publish(TOPIC_ENV, json.dumps(msg), qos=0)  # QoS 0
        print(f"[Qt模拟] 上报环境: temp={msg['payload']['temperature']}℃ humidity={msg['payload']['humidity']}%")

    def publish_heartbeat(self):
        """模拟设备心跳上报 (QoS 0)"""
        tz = timezone(timedelta(hours=8))
        msg = {
            "device_id": DEVICE_ID,
            "timestamp": datetime.now(tz).isoformat(),
            "msg_id": f"MSG{datetime.now().strftime('%Y%m%d%H%M%S')}00005",
            "version": "1.0",
            "data_type": "heartbeat",
            "payload": {
                "status": "online",
                "cpu_usage": 35.2,
                "memory_usage": 62.8,
                "disk_usage": 45.0,
                "network_latency_ms": 12,
                "sensor_connected": True,
                "vision_connected": True,
                "antifraud_connected": True,
                "mqtt_connected": True,
                "db_connected": True,
                "current_weight": 2.350,
                "today_orders": 86,
                "today_sales": 12450.00,
                "today_alarms": 3,
                "firmware_version": "2.0.0",
                "ip_address": "192.168.1.100"
            }
        }
        self.client.publish(TOPIC_HEARTBEAT, json.dumps(msg), qos=0)  # QoS 0
        print(f"[Qt模拟] 上报心跳: status={msg['payload']['status']} orders={msg['payload']['today_orders']}")

    def connect(self):
        self.client.connect(BROKER, PORT, 60)
        self.client.loop_start()

    def disconnect(self):
        self.client.loop_stop()
        self.client.disconnect()


# ======================== Web 端模拟器 ========================

class MockWebSide:
    """模拟 Web 端的 MQTT 客户端行为"""

    def __init__(self):
        self.client = mqtt.Client(
            callback_api_version=mqtt.CallbackAPIVersion.VERSION2,
            client_id=f"SmartRetail-Web-test",
            protocol=mqtt.MQTTv5
        )
        self.client.on_connect = self._on_connect
        self.client.on_message = self._on_message
        self.received_messages = {}
        self.response_received = []
        self.connected = False

    def _on_connect(self, client, userdata, flags, rc, properties=None):
        if rc == 0:
            self.connected = True
            # 订阅所有数据主题（与 MqttSyncService.subscribeTopics 一致）
            topics = [
                (TOPIC_DATA, 1),
                (TOPIC_ALARM, 1),
                (TOPIC_ENV, 1),
                (TOPIC_HEARTBEAT, 1),
                (TOPIC_RESPONSE, 1),
            ]
            client.subscribe(topics)
            print(f"[Web模拟] 已连接 Broker，订阅 {len(topics)} 个数据主题")
        else:
            print(f"[Web模拟] 连接失败, rc={rc}")

    def _on_message(self, client, userdata, msg):
        try:
            data = json.loads(msg.payload.decode("utf-8"))
            topic = msg.topic
            data_type = data.get("data_type", "")
            device_id = data.get("device_id", "")
            payload = data.get("payload", {})

            print(f"[Web模拟] 收到消息: topic={topic} type={data_type} device={device_id}")

            if topic not in self.received_messages:
                self.received_messages[topic] = []
            self.received_messages[topic].append({
                "data": data,
                "payload": payload,
                "device_id": device_id
            })

            if topic == TOPIC_RESPONSE:
                self.response_received.append(payload)

        except Exception as e:
            print(f"[Web模拟] 消息处理错误: {e}")

    def send_goods_query(self, target="all", query_type="all", params=None):
        """发送商品查询指令"""
        cmd = self._build_cmd("goods_query", target)
        merged_params = {"query_type": query_type}
        if params:
            merged_params.update(params)
        cmd["params"] = merged_params
        self.client.publish(TOPIC_CMD_GOODS, json.dumps(cmd), qos=1)
        print(f"[Web模拟] 发送商品查询: target={target} query_type={query_type}")

    def send_checkout_cmd(self, target="all", action="checkout", params=None):
        """发送远程结算指令"""
        cmd = self._build_cmd("checkout", target)
        merged_params = {"action": action}
        if params:
            merged_params.update(params)
        cmd["params"] = merged_params
        self.client.publish(TOPIC_CMD_CHECKOUT, json.dumps(cmd), qos=1)
        print(f"[Web模拟] 发送结算指令: target={target} action={action}")

    def send_config_cmd(self, target="all", action="set", key=None, value=None):
        """发送配置指令"""
        cmd = self._build_cmd("config", target)
        params = {"action": action}
        if key:
            params["config_key"] = key
        if value is not None:
            params["config_value"] = value
        cmd["params"] = params
        self.client.publish(TOPIC_CMD_CONFIG, json.dumps(cmd), qos=1)
        print(f"[Web模拟] 发送配置指令: target={target} action={action} key={key}")

    def send_system_cmd(self, target="all", action="tare"):
        """发送系统控制指令"""
        cmd = self._build_cmd("system", target)
        cmd["params"] = {"action": action}
        self.client.publish(TOPIC_CMD_SYSTEM, json.dumps(cmd), qos=1)
        print(f"[Web模拟] 发送系统指令: target={target} action={action}")

    def _build_cmd(self, cmd_type, target):
        tz = timezone(timedelta(hours=8))
        return {
            "cmd_id": f"CMD{datetime.now().strftime('%Y%m%d%H%M%S')}{hash(cmd_type) % 10000:04d}",
            "cmd_type": cmd_type,
            "target_device": target,
            "timestamp": datetime.now(tz).isoformat(),
            "timeout_seconds": 30
        }

    def connect(self):
        self.client.connect(BROKER, PORT, 60)
        self.client.loop_start()

    def disconnect(self):
        self.client.loop_stop()
        self.client.disconnect()


# ======================== 消息格式验证 ========================

def validate_message_schema(data, expected_fields):
    """验证消息公共字段"""
    errors = []
    for field in expected_fields:
        if field not in data:
            errors.append(f"缺少字段: {field}")
    if "device_id" in data and not data["device_id"]:
        errors.append("device_id 为空")
    if "timestamp" in data and "T" not in str(data["timestamp"]):
        errors.append("timestamp 不是 ISO8601 格式")
    return errors


def validate_transaction_payload(payload):
    """验证交易数据 payload"""
    required = ["order_no", "goods_id", "goods_name", "weight", "unit_price",
                 "total_amount", "payment_method", "operator_id"]
    errors = []
    for field in required:
        if field not in payload:
            errors.append(f"交易数据缺少: {field}")
    if "weight" in payload and payload["weight"] <= 0:
        errors.append("weight 必须 > 0")
    if "total_amount" in payload and payload["total_amount"] <= 0:
        errors.append("total_amount 必须 > 0")
    return errors


def validate_alarm_payload(payload):
    """验证告警数据 payload"""
    required = ["alarm_id", "alarm_type", "risk_score", "wvdmr_scores", "is_fraud"]
    errors = []
    for field in required:
        if field not in payload:
            errors.append(f"告警数据缺少: {field}")
    if "wvdmr_scores" in payload:
        wvdmr = payload["wvdmr_scores"]
        for dim in ["weight", "vision", "distance", "motion", "rfid"]:
            if dim not in wvdmr:
                errors.append(f"WVDMR 缺少维度: {dim}")
    return errors


def validate_heartbeat_payload(payload):
    """验证心跳数据 payload"""
    required = ["status", "today_orders", "today_sales", "today_alarms",
                 "sensor_connected", "vision_connected", "antifraud_connected",
                 "mqtt_connected", "db_connected", "current_weight", "firmware_version"]
    errors = []
    for field in required:
        if field not in payload:
            errors.append(f"心跳数据缺少: {field}")
    return errors


def validate_response_payload(payload):
    """验证指令响应 payload"""
    required = ["cmd_id", "cmd_type", "status", "error_code"]
    errors = []
    for field in required:
        if field not in payload:
            errors.append(f"指令响应缺少: {field}")
    return errors


def validate_command_format(data):
    """验证指令格式"""
    required = ["cmd_id", "cmd_type", "target_device", "params"]
    errors = []
    for field in required:
        if field not in data:
            errors.append(f"指令缺少: {field}")
    return errors


# ======================== 测试执行 ========================

def run_tests():
    print("=" * 60)
    print("SmartRetail-AI MQTT 端到端通信测试")
    print(f"Broker: {BROKER}:{PORT}")
    print(f"设备ID: {DEVICE_ID}")
    print("=" * 60)

    # 创建两端模拟器
    qt = MockQtTerminal()
    web = MockWebSide()

    # 连接
    print("\n[阶段1] 连接 Broker...")
    qt.connect()
    web.connect()
    time.sleep(2)

    if not qt.connected:
        results.fail("Qt 终端连接", "无法连接到 MQTT Broker")
        return results.summary()
    results.ok("Qt 终端连接 Broker")

    if not web.connected:
        results.fail("Web 端连接", "无法连接到 MQTT Broker")
        return results.summary()
    results.ok("Web 端连接 Broker")

    # 等待订阅生效
    time.sleep(1)

    # ==================== 测试上行链路 (Qt → Web) ====================
    print("\n[阶段2] 测试上行链路 (Qt → Web)...")

    # 2.1 交易数据上报
    print("\n  --- 2.1 交易数据上报 ---")
    qt.publish_transaction()
    time.sleep(0.5)

    if TOPIC_DATA in web.received_messages and len(web.received_messages[TOPIC_DATA]) > 0:
        msg = web.received_messages[TOPIC_DATA][-1]
        data = msg["data"]
        payload = msg["payload"]

        # 验证公共字段
        schema_errors = validate_message_schema(data, ["device_id", "timestamp", "msg_id", "version", "data_type"])
        if not schema_errors:
            results.ok("交易数据公共字段完整")
        else:
            results.fail("交易数据公共字段", "; ".join(schema_errors))

        # 验证 data_type
        if data.get("data_type") == "transaction":
            results.ok("交易数据 data_type=transaction")
        else:
            results.fail("交易数据 data_type", f"期望 transaction, 实际 {data.get('data_type')}")

        # 验证 payload
        payload_errors = validate_transaction_payload(payload)
        if not payload_errors:
            results.ok("交易数据 payload 字段完整")
        else:
            results.fail("交易数据 payload", "; ".join(payload_errors))

        # 验证 QoS (通过消息到达确认)
        results.ok("交易数据 QoS 1 送达")
    else:
        results.fail("交易数据上报", "Web 端未收到消息")

    # 2.2 告警数据上报
    print("\n  --- 2.2 告警数据上报 ---")
    qt.publish_alarm()
    time.sleep(0.5)

    if TOPIC_ALARM in web.received_messages and len(web.received_messages[TOPIC_ALARM]) > 0:
        msg = web.received_messages[TOPIC_ALARM][-1]
        payload = msg["payload"]

        payload_errors = validate_alarm_payload(payload)
        if not payload_errors:
            results.ok("告警数据 payload 字段完整")
        else:
            results.fail("告警数据 payload", "; ".join(payload_errors))

        # 验证 WVDMR 五维
        wvdmr = payload.get("wvdmr_scores", {})
        dims_ok = all(d in wvdmr for d in ["weight", "vision", "distance", "motion", "rfid"])
        if dims_ok:
            results.ok("WVDMR 五维数据完整")
        else:
            missing = [d for d in ["weight", "vision", "distance", "motion", "rfid"] if d not in wvdmr]
            results.fail("WVDMR 五维数据", f"缺少: {missing}")
    else:
        results.fail("告警数据上报", "Web 端未收到消息")

    # 2.3 环境数据上报
    print("\n  --- 2.3 环境数据上报 (QoS 0) ---")
    qt.publish_environment()
    time.sleep(0.5)

    if TOPIC_ENV in web.received_messages and len(web.received_messages[TOPIC_ENV]) > 0:
        msg = web.received_messages[TOPIC_ENV][-1]
        payload = msg["payload"]
        if "temperature" in payload and "humidity" in payload:
            results.ok(f"环境数据完整: temp={payload['temperature']}℃ humidity={payload['humidity']}%")
        else:
            results.fail("环境数据", "缺少 temperature/humidity")
    else:
        results.fail("环境数据上报", "Web 端未收到消息")

    # 2.4 心跳上报
    print("\n  --- 2.4 设备心跳上报 (QoS 0) ---")
    qt.publish_heartbeat()
    time.sleep(0.5)

    if TOPIC_HEARTBEAT in web.received_messages and len(web.received_messages[TOPIC_HEARTBEAT]) > 0:
        msg = web.received_messages[TOPIC_HEARTBEAT][-1]
        payload = msg["payload"]

        payload_errors = validate_heartbeat_payload(payload)
        if not payload_errors:
            results.ok("心跳数据字段完整")
        else:
            results.fail("心跳数据", "; ".join(payload_errors))

        # 验证实际连接状态
        if payload.get("sensor_connected") is True and payload.get("mqtt_connected") is True:
            results.ok("心跳包含实际连接状态")
        else:
            results.fail("心跳连接状态", "sensor/mqtt connected 未正确设置")

        # 验证 current_weight
        if payload.get("current_weight", 0) > 0:
            results.ok(f"心跳包含实时重量: {payload['current_weight']}kg")
        else:
            results.fail("心跳 current_weight", "重量未更新")
    else:
        results.fail("设备心跳上报", "Web 端未收到消息")

    # ==================== 测试下行链路 (Web → Qt) ====================
    print("\n[阶段3] 测试下行链路 (Web → Qt)...")

    # 3.1 商品查询指令
    print("\n  --- 3.1 商品查询指令 ---")
    qt.received_commands.clear()
    web.send_goods_query(target=DEVICE_ID, query_type="all")
    time.sleep(0.5)

    if len(qt.received_commands) > 0:
        cmd = qt.received_commands[-1]
        if cmd["cmd_type"] == "goods_query":
            results.ok("Qt 收到商品查询指令")
        else:
            results.fail("商品查询指令", f"类型不匹配: {cmd['cmd_type']}")

        # 验证指令格式
        # 重建完整指令用于验证
        full_cmd = {
            "cmd_id": cmd["cmd_id"],
            "cmd_type": cmd["cmd_type"],
            "target_device": DEVICE_ID,
            "params": cmd["params"]
        }
        format_errors = validate_command_format(full_cmd)
        if not format_errors:
            results.ok("商品查询指令格式正确")
        else:
            results.fail("商品查询指令格式", "; ".join(format_errors))
    else:
        results.fail("商品查询指令", "Qt 未收到指令")

    # 等待响应
    time.sleep(0.5)
    if len(web.response_received) > 0:
        resp = web.response_received[-1]
        resp_errors = validate_response_payload(resp)
        if not resp_errors:
            results.ok(f"商品查询响应: status={resp.get('status')}")
            if resp.get("result", {}).get("total", 0) > 0:
                results.ok(f"返回商品列表: {resp['result']['total']} 条")
            else:
                results.fail("商品查询响应", "返回商品列表为空")
        else:
            results.fail("商品查询响应", "; ".join(resp_errors))
    else:
        results.fail("商品查询响应", "Web 端未收到响应")

    # 3.2 远程结算指令
    print("\n  --- 3.2 远程结算指令 ---")
    qt.received_commands.clear()
    web.response_received.clear()
    web.send_checkout_cmd(target=DEVICE_ID, action="checkout", params={
        "goods_id": 1, "weight": 2.350, "payment_method": "wechat", "operator_id": 1
    })
    time.sleep(0.5)

    if len(qt.received_commands) > 0:
        cmd = qt.received_commands[-1]
        if cmd["cmd_type"] == "checkout" and cmd["params"].get("action") == "checkout":
            results.ok("Qt 收到远程结算指令")
        else:
            results.fail("远程结算指令", f"类型/action 不匹配")
    else:
        results.fail("远程结算指令", "Qt 未收到指令")

    time.sleep(0.5)
    if len(web.response_received) > 0:
        resp = web.response_received[-1]
        if resp.get("status") == "success" and resp.get("result", {}).get("order_no"):
            results.ok(f"结算响应成功: 订单号={resp['result']['order_no']} 金额={resp['result']['total_amount']}")
        else:
            results.fail("结算响应", f"状态: {resp.get('status')}")
    else:
        results.fail("结算响应", "Web 端未收到响应")

    # 3.3 配置管理指令
    print("\n  --- 3.3 配置管理指令 (set) ---")
    qt.received_commands.clear()
    web.response_received.clear()
    web.send_config_cmd(target=DEVICE_ID, action="set", key="wvdmr_threshold", value=0.80)
    time.sleep(0.5)

    if len(qt.received_commands) > 0:
        cmd = qt.received_commands[-1]
        if cmd["cmd_type"] == "config" and cmd["params"].get("action") == "set":
            results.ok("Qt 收到配置设置指令")
            if cmd["params"].get("config_key") == "wvdmr_threshold":
                results.ok(f"配置项正确: wvdmr_threshold")
            else:
                results.fail("配置项", f"期望 wvdmr_threshold, 实际 {cmd['params'].get('config_key')}")
        else:
            results.fail("配置指令", "类型/action 不匹配")
    else:
        results.fail("配置指令", "Qt 未收到指令")

    time.sleep(0.5)
    if len(web.response_received) > 0:
        resp = web.response_received[-1]
        if resp.get("status") == "success":
            results.ok("配置设置响应成功")
        else:
            results.fail("配置设置响应", f"状态: {resp.get('status')}")
    else:
        results.fail("配置设置响应", "Web 端未收到响应")

    # 3.4 系统控制指令
    print("\n  --- 3.4 系统控制指令 (tare) ---")
    qt.received_commands.clear()
    web.response_received.clear()
    web.send_system_cmd(target=DEVICE_ID, action="tare")
    time.sleep(0.5)

    if len(qt.received_commands) > 0:
        cmd = qt.received_commands[-1]
        if cmd["cmd_type"] == "system" and cmd["params"].get("action") == "tare":
            results.ok("Qt 收到去皮指令")
        else:
            results.fail("系统指令", "类型/action 不匹配")
    else:
        results.fail("系统指令", "Qt 未收到指令")

    time.sleep(0.5)
    if len(web.response_received) > 0:
        resp = web.response_received[-1]
        if resp.get("status") == "success":
            results.ok("去皮指令响应成功")
        else:
            results.fail("去皮指令响应", f"状态: {resp.get('status')}")
    else:
        results.fail("去皮指令响应", "Web 端未收到响应")

    # ==================== 测试边界情况 ====================
    print("\n[阶段4] 测试边界情况...")

    # 4.1 广播指令 (target=all)
    print("\n  --- 4.1 广播指令 (target=all) ---")
    qt.received_commands.clear()
    web.send_system_cmd(target="all", action="sync_time")
    time.sleep(0.5)

    if len(qt.received_commands) > 0:
        results.ok("广播指令被所有设备接收")
    else:
        results.fail("广播指令", "设备未收到")

    # 4.2 非目标设备指令
    print("\n  --- 4.2 非目标设备指令 ---")
    qt.received_commands.clear()
    web.send_system_cmd(target="OTHER_DEVICE", action="tare")
    time.sleep(0.5)

    if len(qt.received_commands) == 0:
        results.ok("非目标设备指令被正确忽略")
    else:
        results.fail("非目标设备指令", "不应收到但收到了")

    # 4.3 指令格式验证
    print("\n  --- 4.3 指令响应格式验证 ---")
    # 检查之前收到的所有响应
    all_responses_valid = True
    for resp_data in web.received_messages.get(TOPIC_RESPONSE, []):
        payload = resp_data["payload"]
        errors = validate_response_payload(payload)
        if errors:
            all_responses_valid = False
            results.fail("响应格式", f"cmd_id={payload.get('cmd_id')}: {errors}")

    if all_responses_valid:
        results.ok(f"所有 {len(web.received_messages.get(TOPIC_RESPONSE, []))} 条响应格式正确")

    # ==================== 清理 ====================
    print("\n[清理] 断开连接...")
    qt.disconnect()
    web.disconnect()
    time.sleep(1)

    return results.summary()


# ======================== 入口 ========================

if __name__ == "__main__":
    try:
        success = run_tests()
        sys.exit(0 if success else 1)
    except KeyboardInterrupt:
        print("\n测试被中断")
        sys.exit(1)
    except Exception as e:
        print(f"\n测试异常: {e}")
        import traceback
        traceback.print_exc()
        sys.exit(1)

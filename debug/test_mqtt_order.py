#!/usr/bin/env python3
"""模拟 Qt 端通过 MQTT 上传订单消息，验证 Web 端能正确接收"""
import json
import time
import paho.mqtt.client as mqtt

BROKER = "broker-cn.emqx.io"
PORT = 1883
DEVICE_ID = "K1_TEST_001"

client = mqtt.Client(client_id=f"test-order-publisher-{int(time.time())}")
client.connect(BROKER, PORT, 60)

# 模拟 Qt 端上报一条称重订单
order_data = {
    "data_type": "transaction",
    "device_id": DEVICE_ID,
    "timestamp": int(time.time() * 1000),
    "payload": {
        "order_no": f"TEST_MQTT_{int(time.time())}",
        "goods_id": 1,
        "goods_name": "苹果",
        "weight": 0.523,
        "unit_price": 8.50,
        "total_amount": 4.45,
        "quantity": 1,
        "unit": "kg",
        "payment_method": "wechat",
        "operator_id": 1,
        "ai_recognized": True,
        "ai_confidence": 0.95
    }
}

print(f"发布称重订单: {order_data['payload']['order_no']}")
client.publish("/store/data", json.dumps(order_data, ensure_ascii=False), qos=1)

time.sleep(1)

# 模拟 Qt 端上报一条计件订单
order_data2 = {
    "data_type": "transaction",
    "device_id": DEVICE_ID,
    "timestamp": int(time.time() * 1000),
    "payload": {
        "order_no": f"TEST_MQTT_PIECE_{int(time.time())}",
        "goods_id": 0,
        "goods_name": "矿泉水",
        "weight": 1,
        "unit_price": 2.00,
        "total_amount": 4.00,
        "quantity": 2,
        "unit": "个",
        "payment_method": "alipay",
        "operator_id": 1,
    }
}

print(f"发布计件订单: {order_data2['payload']['order_no']}")
client.publish("/store/data", json.dumps(order_data2, ensure_ascii=False), qos=1)

time.sleep(2)
client.disconnect()
print("MQTT 订单发布完成")

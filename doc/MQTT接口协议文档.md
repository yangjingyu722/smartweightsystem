# SmartRetail-AI MQTT 接口协议文档

> **版本**: v1.0  
> **更新日期**: 2026-05-30  
> **协议**: MQTT 3.1.1  
> **默认端口**: 1883  
> **数据格式**: JSON (UTF-8编码)

---

## 1. 概述

SmartRetail-AI 系统通过 MQTT 协议实现嵌入式终端与云端/管理端之间的数据通信。通信分为两个方向：

- **数据上报（Publish）**：终端 → 云端，上报交易、告警、环境、心跳等数据
- **指令下发（Publish → Subscribe）**：云端 → 终端，下发查询、控制、配置等指令

### 1.1 主题总览

| 方向 | 主题 (Topic) | 说明 | QoS |
|------|-------------|------|-----|
| 上报 | `/store/data` | 交易数据上报 | 1 |
| 上报 | `/store/alarm` | 告警数据上报 | 1 |
| 上报 | `/store/environment` | 环境数据上报 | 0 |
| 上报 | `/store/heartbeat` | 设备心跳上报 | 0 |
| 上报 | `/store/response` | 指令响应上报 | 1 |
| 下发 | `/store/cmd` | 通用指令下发 | 1 |
| 下发 | `/store/cmd/goods` | 商品查询指令 | 1 |
| 下发 | `/store/cmd/checkout` | 远程结算指令 | 1 |
| 下发 | `/store/cmd/config` | 系统配置指令 | 1 |
| 下发 | `/store/cmd/system` | 系统控制指令 | 1 |

### 1.2 消息格式约定

所有消息均为 JSON 格式，包含以下公共字段：

```json
{
    "device_id": "K1_001",          // 设备唯一标识
    "timestamp": "2026-05-30T10:30:00+08:00",  // ISO8601时间戳
    "msg_id": "MSG202605301030000001",         // 消息唯一ID
    "version": "1.0"                // 协议版本
}
```

---

## 2. 数据上报接口

### 2.1 交易数据上报

**主题**: `/store/data`  
**QoS**: 1 (至少一次)  
**触发时机**: 每笔交易结算成功后

#### 请求格式

```json
{
    "device_id": "K1_001",
    "timestamp": "2026-05-30T10:30:00+08:00",
    "msg_id": "MSG202605301030000001",
    "version": "1.0",
    "data_type": "transaction",
    "payload": {
        "order_no": "202605301030000001",      // 订单编号
        "goods_id": 1,                          // 商品ID
        "goods_name": "苹果",                    // 商品名称
        "category": "水果",                      // 商品分类
        "weight": 2.350,                        // 重量(kg)
        "unit_price": 8.50,                     // 单价(元/kg)
        "total_amount": 19.98,                  // 总价(元)
        "payment_method": "wechat",             // 支付方式: cash/wechat/alipay
        "operator_id": 2,                       // 操作员ID
        "operator_name": "张三",                 // 操作员姓名
        "ai_recognized": true,                  // AI识别商品
        "ai_confidence": 0.985,                 // AI识别置信度
        "checkout_duration_ms": 850             // 结算耗时(ms)
    }
}
```

#### 字段说明

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| order_no | string | 是 | 订单编号，格式：yyyyMMddHHmmssSSSS |
| goods_id | int | 是 | 商品ID，0表示手动添加 |
| goods_name | string | 是 | 商品名称 |
| category | string | 否 | 商品分类 |
| weight | float | 是 | 称重重量(kg)，精度0.001 |
| unit_price | float | 是 | 单价(元/kg) |
| total_amount | float | 是 | 总价(元) |
| payment_method | string | 是 | 支付方式 |
| operator_id | int | 是 | 操作员ID |
| operator_name | string | 否 | 操作员姓名 |
| ai_recognized | bool | 否 | 是否AI识别 |
| ai_confidence | float | 否 | AI识别置信度(0~1) |
| checkout_duration_ms | int | 否 | 结算耗时(毫秒) |

---

### 2.2 告警数据上报

**主题**: `/store/alarm`  
**QoS**: 1 (至少一次)  
**触发时机**: WVDMR防损模块检测到异常时

#### 请求格式

```json
{
    "device_id": "K1_001",
    "timestamp": "2026-05-30T10:30:00+08:00",
    "msg_id": "MSG202605301030000002",
    "version": "1.0",
    "data_type": "alarm",
    "payload": {
        "alarm_id": 1001,                       // 告警ID(本地数据库)
        "alarm_type": "underweight",            // 告警类型
        "risk_score": 75.50,                    // 风险分数(0~100)
        "weight_data": 0.850,                   // 异常重量(kg)
        "capture_img": "/captures/alarm_1001.jpg",  // 抓拍图片路径
        "description": "称重不足：苹果实际重量0.85kg低于预期",
        "wvdmr_scores": {                       // WVDMR五维得分
            "weight": 75.0,
            "vision": 82.0,
            "distance": 68.0,
            "motion": 90.0,
            "rfid": 55.0
        },
        "sensor_raw": {                         // 传感器原始数据
            "weight": 0.850,
            "vision_label": "apple",
            "distance_cm": 15,
            "motion_detected": true,
            "rfid_matched": true
        },
        "is_fraud": true,                       // 综合判定：是否作弊
        "operator_id": 0,                       // 处理操作员ID(0=未处理)
        "status": 0                             // 状态: 0-未处理 1-已处理 2-已忽略
    }
}
```

#### 告警类型枚举

| 类型 | 说明 | 典型风险分 |
|------|------|-----------|
| `underweight` | 称重不足（少放商品） | 60~80 |
| `overweight` | 超重异常（多放/换货） | 50~70 |
| `hand_cover` | 遮挡秤盘 | 80~95 |
| `foreign_object` | 异物检测 | 65~85 |
| `rfid_mismatch` | RFID标签不匹配 | 85~95 |
| `multi_modal` | 多模态融合高风险 | 90~100 |
| `weight_anomaly` | 重量时序异常（1s内重量突变≥5g） | 55~90 |
| `model_disconnect` | 模块断连（传感器/视觉/防损模块离线） | 70 |
| `distance_anomaly` | 测距异常（1s内距离突变≥50mm） | 60~70 |

---

### 2.3 环境数据上报

**主题**: `/store/environment`  
**QoS**: 0 (最多一次)  
**触发时机**: 定时上报（默认每60秒）

#### 请求格式

```json
{
    "device_id": "K1_001",
    "timestamp": "2026-05-30T10:30:00+08:00",
    "msg_id": "MSG202605301030000003",
    "version": "1.0",
    "data_type": "environment",
    "payload": {
        "temperature": 25.30,                   // 温度(℃)
        "humidity": 62.50,                      // 湿度(%RH)
        "sensor_status": "normal",              // 传感器状态: normal/warning/error
        "sampling_rate_hz": 100,                // 称重采样率(Hz)
        "uptime_seconds": 86400                 // 设备运行时长(秒)
    }
}
```

---

### 2.4 设备心跳上报

**主题**: `/store/heartbeat`  
**QoS**: 0 (最多一次)  
**触发时机**: 定时上报（默认每30秒）

#### 请求格式

```json
{
    "device_id": "K1_001",
    "timestamp": "2026-05-30T10:30:00+08:00",
    "msg_id": "MSG202605301030000004",
    "version": "1.0",
    "data_type": "heartbeat",
    "payload": {
        "status": "online",                     // 设备状态: online/busy/idle/error
        "cpu_usage": 35.2,                      // CPU使用率(%)
        "memory_usage": 62.8,                   // 内存使用率(%)
        "disk_usage": 45.0,                     // 磁盘使用率(%)
        "network_latency_ms": 12,               // 网络延迟(ms)
        "sensor_connected": true,               // 传感器连接状态
        "vision_connected": true,               // 视觉AI连接状态
        "antifraud_connected": true,            // 防损模块连接状态
        "mqtt_connected": true,                 // MQTT连接状态
        "db_connected": true,                   // 数据库连接状态
        "current_weight": 0.000,                // 当前秤上重量(kg)
        "today_orders": 86,                     // 今日订单数
        "today_sales": 12450.00,                // 今日营业额(元)
        "today_alarms": 3,                      // 今日告警数
        "firmware_version": "2.0.0",            // 固件版本
        "ip_address": "192.168.1.100"           // 设备IP地址
    }
}
```

---

### 2.5 指令响应上报

**主题**: `/store/response`  
**QoS**: 1 (至少一次)  
**触发时机**: 收到云端指令后，执行完成时上报

#### 请求格式

```json
{
    "device_id": "K1_001",
    "timestamp": "2026-05-30T10:30:00+08:00",
    "msg_id": "MSG202605301030000005",
    "version": "1.0",
    "data_type": "cmd_response",
    "payload": {
        "cmd_id": "CMD202605301030000001",      // 原始指令ID
        "cmd_type": "goods_query",              // 原始指令类型
        "status": "success",                    // 执行状态: success/failed/timeout
        "error_code": 0,                        // 错误码(0=成功)
        "error_msg": "",                        // 错误信息
        "result": {                             // 执行结果(因指令类型而异)
            "goods_list": [
                {"id": 1, "name": "苹果", "price": 8.50}
            ]
        }
    }
}
```

---

## 3. 指令下发接口

### 3.1 通用指令格式

所有指令通过 `/store/cmd` 或其子主题下发，格式统一：

```json
{
    "cmd_id": "CMD202605301030000001",          // 指令唯一ID
    "cmd_type": "goods_query",                  // 指令类型
    "target_device": "K1_001",                  // 目标设备("all"=广播)
    "timestamp": "2026-05-30T10:30:00+08:00",
    "timeout_seconds": 30,                      // 超时时间(秒)
    "params": {                                 // 指令参数(因类型而异)
        ...
    }
}
```

---

### 3.2 商品查询指令

**主题**: `/store/cmd/goods`  
**说明**: 查询终端商品库，支持全量查询和条件查询

#### 指令格式

```json
{
    "cmd_id": "CMD202605301030000001",
    "cmd_type": "goods_query",
    "target_device": "K1_001",
    "timestamp": "2026-05-30T10:30:00+08:00",
    "timeout_seconds": 10,
    "params": {
        "query_type": "all",                    // 查询类型: all/by_id/by_barcode/by_name
        "keyword": "",                          // 搜索关键词(by_name时使用)
        "goods_id": 0,                          // 商品ID(by_id时使用)
        "barcode": ""                           // 条形码(by_barcode时使用)
    }
}
```

#### 响应格式 (上报到 `/store/response`)

```json
{
    "device_id": "K1_001",
    "timestamp": "2026-05-30T10:30:01+08:00",
    "msg_id": "MSG202605301030010001",
    "version": "1.0",
    "data_type": "cmd_response",
    "payload": {
        "cmd_id": "CMD202605301030000001",
        "cmd_type": "goods_query",
        "status": "success",
        "error_code": 0,
        "error_msg": "",
        "result": {
            "total": 20,
            "goods_list": [
                {
                    "id": 1,
                    "name": "苹果",
                    "price": 8.50,
                    "category": "水果",
                    "unit": "kg",
                    "barcode": "6901234567001",
                    "status": 1
                }
            ]
        }
    }
}
```

---

### 3.3 远程结算指令

**主题**: `/store/cmd/checkout`  
**说明**: 远程触发结算操作（用于Web端远程收银场景）

#### 指令格式

```json
{
    "cmd_id": "CMD202605301030000002",
    "cmd_type": "checkout",
    "target_device": "K1_001",
    "timestamp": "2026-05-30T10:30:00+08:00",
    "timeout_seconds": 30,
    "params": {
        "action": "checkout",                   // 操作: checkout/cancel/reset
        "goods_id": 1,                          // 商品ID(可选，不传则使用当前商品)
        "weight": 2.350,                        // 指定重量(可选，不传则使用实时重量)
        "payment_method": "wechat",             // 支付方式
        "operator_id": 2,                       // 操作员ID
        "remark": "远程收银"                     // 备注
    }
}
```

#### 响应格式

```json
{
    "device_id": "K1_001",
    "timestamp": "2026-05-30T10:30:01+08:00",
    "msg_id": "MSG202605301030010002",
    "version": "1.0",
    "data_type": "cmd_response",
    "payload": {
        "cmd_id": "CMD202605301030000002",
        "cmd_type": "checkout",
        "status": "success",
        "error_code": 0,
        "error_msg": "",
        "result": {
            "order_no": "202605301030010001",
            "goods_name": "苹果",
            "weight": 2.350,
            "total_amount": 19.98,
            "payment_method": "wechat"
        }
    }
}
```

#### 错误码

| 错误码 | 说明 |
|--------|------|
| 0 | 成功 |
| 1001 | 无有效订单 |
| 1002 | 重量为零 |
| 1003 | 商品不存在 |
| 1004 | 数据库写入失败 |
| 1005 | 支付方式无效 |

---

### 3.4 系统配置指令

**主题**: `/store/cmd/config`  
**说明**: 远程修改终端配置参数

#### 指令格式

```json
{
    "cmd_id": "CMD202605301030000003",
    "cmd_type": "config",
    "target_device": "K1_001",
    "timestamp": "2026-05-30T10:30:00+08:00",
    "timeout_seconds": 10,
    "params": {
        "action": "set",                        // 操作: get/set/reset
        "config_key": "heartbeat_interval",     // 配置项
        "config_value": 60                      // 配置值
    }
}
```

#### 可配置项

| 配置项 | 类型 | 默认值 | 说明 |
|--------|------|--------|------|
| `heartbeat_interval` | int | 30 | 心跳上报间隔(秒) |
| `env_report_interval` | int | 60 | 环境数据上报间隔(秒) |
| `weight_stable_threshold` | float | 0.002 | 重量稳定阈值(kg) |
| `weight_stable_time_ms` | int | 500 | 重量稳定判定时间(ms) |
| `alarm_auto_report` | bool | true | 告警自动上报开关 |
| `camera_enabled` | bool | true | 摄像头开关 |
| `camera_fps` | int | 10 | 摄像头帧率 |
| `npu_enabled` | bool | true | NPU推理开关 |
| `wvdmr_threshold` | float | 0.75 | WVDMR告警阈值 |
| `display_brightness` | int | 80 | 屏幕亮度(0~100) |
| `volume` | int | 50 | 音量(0~100) |

#### 批量配置

```json
{
    "cmd_id": "CMD202605301030000004",
    "cmd_type": "config",
    "target_device": "K1_001",
    "timestamp": "2026-05-30T10:30:00+08:00",
    "timeout_seconds": 10,
    "params": {
        "action": "set_batch",
        "configs": {
            "heartbeat_interval": 60,
            "env_report_interval": 120,
            "wvdmr_threshold": 0.80,
            "display_brightness": 90
        }
    }
}
```

---

### 3.5 系统控制指令

**主题**: `/store/cmd/system`  
**说明**: 系统级控制操作

#### 指令格式

```json
{
    "cmd_id": "CMD202605301030000005",
    "cmd_type": "system",
    "target_device": "K1_001",
    "timestamp": "2026-05-30T10:30:00+08:00",
    "timeout_seconds": 60,
    "params": {
        "action": "reboot"                      // 操作类型
    }
}
```

#### 支持的操作

| action | 说明 | 超时建议 |
|--------|------|---------|
| `reboot` | 重启设备 | 60s |
| `shutdown` | 关机 | 30s |
| `restart_app` | 重启应用 | 30s |
| `update_firmware` | 固件升级 | 300s |
| `factory_reset` | 恢复出厂设置 | 120s |
| `clear_logs` | 清理日志 | 10s |
| `export_logs` | 导出日志 | 60s |
| `tare` | 秤去皮 | 5s |
| `calibrate` | 秤校准 | 10s |
| `sync_time` | 时间同步 | 5s |

#### 时间同步指令

```json
{
    "cmd_id": "CMD202605301030000006",
    "cmd_type": "system",
    "target_device": "all",
    "timestamp": "2026-05-30T10:30:00+08:00",
    "timeout_seconds": 5,
    "params": {
        "action": "sync_time",
        "server_time": "2026-05-30T10:30:00+08:00",
        "timezone": "Asia/Shanghai"
    }
}
```

---

## 4. 错误码定义

### 4.1 通用错误码

| 错误码 | 说明 |
|--------|------|
| 0 | 成功 |
| 1 | 未知错误 |
| 2 | 参数错误 |
| 3 | 超时 |
| 4 | 不支持的指令 |
| 5 | 设备忙 |
| 6 | 权限不足 |

### 4.2 业务错误码

| 错误码范围 | 模块 |
|-----------|------|
| 1000~1099 | 结算模块 |
| 1100~1199 | 商品模块 |
| 1200~1299 | 告警模块 |
| 1300~1399 | 配置模块 |
| 1400~1499 | 系统模块 |

---

## 5. 通信流程示例

### 5.1 正常结算流程

```
终端                              云端
  |                                |
  |--- /store/heartbeat ---------->|  (心跳)
  |--- /store/environment -------->|  (环境数据)
  |                                |
  | [用户放商品]                    |
  |--- /store/data (transaction) ->|  (交易数据)
  |                                |
  | [检测到异常]                    |
  |--- /store/alarm -------------->|  (告警数据)
```

### 5.2 远程结算流程

```
终端                              云端
  |                                |
  |<--- /store/cmd/checkout -------|  (下发结算指令)
  |                                |
  | [执行结算]                      |
  |--- /store/response ----------->|  (指令响应)
  |--- /store/data (transaction) ->|  (交易数据)
```

### 5.3 配置更新流程

```
终端                              云端
  |                                |
  |<--- /store/cmd/config ---------|  (下发配置指令)
  |                                |
  | [应用配置]                      |
  |--- /store/response ----------->|  (指令响应)
  |--- /store/heartbeat ---------->|  (新配置生效后的心跳)
```

---

## 6. 安全机制

### 6.1 MQTT认证

- Username/Password 认证
- ClientID 格式：`SmartRetail-{device_id}-{random}`

### 6.2 消息校验

- 所有指令必须包含 `cmd_id` 和 `timestamp`
- 终端校验 `target_device` 是否匹配自身
- 超时指令自动丢弃

### 6.3 离线处理

- 网络断开时，交易数据本地缓存
- 重连后按时间顺序补发未上报数据
- 最大缓存条数：1000条

---

## 7. 环境变量配置

| 变量名 | 默认值 | 说明 |
|--------|--------|------|
| `SR_MQTT_HOST` | 127.0.0.1 | MQTT Broker地址 |
| `SR_MQTT_PORT` | 1883 | MQTT Broker端口 |
| `SR_MQTT_USER` | (空) | MQTT用户名 |
| `SR_MQTT_PASS` | (空) | MQTT密码 |
| `SR_MQTT_CLIENT_ID` | (自动生成) | 客户端ID |
| `SR_MQTT_KEEPALIVE` | 60 | 心跳保活间隔(秒) |
| `SR_MQTT_RECONNECT_INTERVAL` | 5000 | 重连间隔(ms) |
| `SR_HEARTBEAT_INTERVAL` | 30 | 设备心跳上报间隔(秒) |
| `SR_ENV_REPORT_INTERVAL` | 60 | 环境数据上报间隔(秒) |

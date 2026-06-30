# SmartRetail-AI 视觉识别服务 (vision_daemon)

## 概述

`vision_daemon` 是一个 Python 服务，集成了两个 AI 模型：

1. **手部检测模型** (`hand_model/outputs/hand_full_v1/weights/best.onnx`)
   - 基于 YOLOv8n
   - 检测摄像头画面中的手部
   - 单分类: hand

2. **水果分类模型** (`ai-models/fruit-classifier/new_by.onnx`)
   - 轻量级 CNN
   - 分类 5 种水果: apple, banana, orange, pear, purple(葡萄)

## 推理流程

```
Camera Frame → Hand Detection (YOLOv8n)
  ├─ Hand detected → 返回 "请移开双手" + 红色边界框
  └─ No hand → Fruit Classification
       └─ 返回识别结果 + 绿色边界框
```

## 安装依赖

```bash
pip install onnxruntime opencv-python numpy pillow
# Linux 开发板可能需要: pip install onnxruntime-cpu
```

## 使用方法

### 1. 启动 vision_daemon

```bash
# 默认配置（摄像头 0，端口 12346/12347）
python vision_daemon.py

# 自定义配置
python vision_daemon.py --camera 0 --port 12346 --display-port 12347

# Linux 指定设备
python vision_daemon.py --camera /dev/video0

# 使用自定义模型
python vision_daemon.py --hand-model path/to/hand.onnx --fruit-model path/to/fruit.onnx
```

### 2. 配置 Qt 终端连接

设置环境变量：

```bash
# 识别结果端口（默认 12346）
export SR_VISION_HOST=127.0.0.1
export SR_VISION_PORT=12346

# 显示帧端口（默认 12347）
export SR_VISION_DISPLAY_HOST=127.0.0.1
export SR_VISION_DISPLAY_PORT=12347
```

### 3. 测试连接

```bash
# 测试识别结果连接
python test_vision.py --mode result --duration 10

# 测试图像帧连接
python test_vision.py --mode display --duration 10

# 测试两者
python test_vision.py --mode both --duration 10
```

## TCP 协议

### 识别结果 (端口 12346)

JSON 格式，每条消息以换行符 `\n` 结尾：

```json
{
  "goods_id": 1,
  "goods_name": "apple",
  "confidence": 0.95,
  "category": "水果",
  "hand_detected": false,
  "foreign_object": false,
  "occlusion": false,
  "capture_image": "",
  "bounding_boxes": [
    {"x": 100, "y": 50, "w": 200, "h": 200, "label": "苹果", "conf": 0.95}
  ]
}
```

### 图像帧 (端口 12347)

二进制格式：
- 4 字节长度 (Big Endian)
- JPEG 数据

## 文件结构

```
IntelligentWeighingSystem/
├── vision_daemon.py              # 主服务
├── test_vision.py                # 测试脚本
├── ai_models/
│   ├── __init__.py
│   ├── hand_detector.py          # 手部检测模块
│   └── fruit_classifier.py       # 水果分类模块
├── ai-models/
│   └── fruit-classifier/
│       └── new_by.onnx           # 水果模型
└── hand_model/
    └── outputs/
        └── hand_full_v1/
            └── weights/
                └── best.onnx     # 手部模型
```

## 模拟模式

如果 ONNX 模型未安装或加载失败，服务会自动切换到模拟模式：

- 手部检测：30% 概率检测到手
- 水果分类：随机返回一种水果

这允许在没有模型文件的情况下测试通信流程。

## 与 Qt 终端集成

Qt 终端通过 `VisionComm` 类连接到 vision_daemon 的结果端口 (12346)。

识别结果会触发 `recognitionResult` 信号，用于：
- 自动设置商品信息
- 更新称重计价
- 显示识别状态

带标注的图像帧通过 `VisionFrameProvider` 显示在 QML 界面上。

## 故障排除

### 1. 摄像头无法打开

```bash
# Linux 检查设备
ls -la /dev/video*

# 检查权限
sudo usermod -a -G video $USER

# 测试摄像头
python -c "import cv2; cap = cv2.VideoCapture(0); print(cap.read()); cap.release()"
```

### 2. 模型加载失败

```bash
# 检查模型文件
ls -la ai-models/fruit-classifier/new_by.onnx
ls -la hand_model/outputs/hand_full_v1/weights/best.onnx

# 检查 onnxruntime
python -c "import onnxruntime; print(onnxruntime.__version__)"
```

### 3. 连接失败

```bash
# 检查端口占用
netstat -ano | grep 12346
netstat -ano | grep 12347

# 检查防火墙
# Windows: 允许 Python 通过防火墙
# Linux: sudo ufw allow 12346:12347/tcp
```

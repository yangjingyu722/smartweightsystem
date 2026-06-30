# Vision Daemon 测试指南

## 快速测试步骤

### 1. 启动 vision_daemon

在开发板上运行：
```bash
cd /path/to/IntelligentWeighingSystem
python vision_daemon.py --port 12346 --http-port 8089
```

你应该看到类似输出：
```
[VisionDaemon] 加载手部检测模型...
[HandDetector] 模型加载成功: hand_model/outputs/hand_full_v1/weights/best.onnx
[VisionDaemon] 加载水果分类模型...
[FruitClassifier] 模型加载成功: ai-models/fruit-classifier/new_by.onnx
[VisionDaemon] 初始化完成
[VisionDaemon] 服务已启动
```

### 2. 运行快速测试

打开另一个终端，运行：
```bash
python quick_test_vision.py
```

这个脚本会：
- 测试 TCP 连接
- 发送测试帧
- 接收识别结果
- 显示可视化结果

### 3. 查看带标注的帧

在浏览器中访问：
```
http://<开发板IP>:8089/frame.jpg
```

或者运行：
```bash
python test_vision_display.py
```

这会打开一个窗口实时显示带标注的帧。

## 测试不同水果

运行完整测试：
```bash
python test_vision_complete.py
```

这会测试苹果、香蕉、橙子、梨、葡萄等水果的识别。

## 常见问题

### 1. 连接超时

**问题**: Qt 应用显示 "连接 127.0.0.1 超时"

**解决**:
- 确保 vision_daemon 已启动
- 检查端口是否被占用: `netstat -ano | grep 12346`
- 检查防火墙设置

### 2. 模型加载失败

**问题**: 显示 "模型文件不存在" 或 "启用模拟模式"

**解决**:
- 检查模型文件是否存在:
  ```bash
  ls -la hand_model/outputs/hand_full_v1/weights/best.onnx
  ls -la ai-models/fruit-classifier/new_by.onnx
  ```
- 安装依赖: `pip install onnxruntime opencv-python numpy`

### 3. 识别不准确

**问题**: 模型识别结果不正确

**解决**:
- 确保光线充足
- 将水果放在摄像头正前方
- 遮挡手部（避免触发手部检测）
- 调整置信度阈值（在 vision_daemon.py 中修改）

### 4. 没有识别框

**问题**: 看不到识别框或标注

**解决**:
- 检查 vision_daemon 是否正在运行
- 检查摄像头是否正常工作
- 查看 vision_daemon 终端输出，应该显示推理结果
- 访问 http://<IP>:8089/frame.jpg 查看标注帧

## 在 Qt 应用中验证

### 方法 1: 查看日志

Qt 应用启动后，查看日志输出：
```bash
tail -f /opt/SmartRetail/logs/app.log
```

应该看到：
```
[VisionComm] 已连接到 vision_daemon
[VisionDaemon] 帧 #1 推理: 0.123s - 苹果
```

### 方法 2: 使用 Web 监控

在浏览器中打开 Web 界面，查看识别结果实时更新。

### 方法 3: 运行测试脚本

```bash
# 测试通信
python test_communication.py

# 测试端到端
python test_mqtt_e2e.py
```

## 高级配置

### 修改识别阈值

编辑 `vision_daemon.py`，找到以下行：
```python
# 水果分类置信度阈值
if fruit_conf > 0.3:  # 修改这个值
```

### 修改手部检测阈值

编辑 `ai_models/hand_detector.py`：
```python
def __init__(self, model_path=None, conf_threshold=0.7, ...):
    # 修改 conf_threshold 值
```

### 性能优化

1. 降低输入分辨率（已优化到 320x240）
2. 减少推理频率（默认 1 秒一次）
3. 使用 GPU 加速（如果可用）

## 联系支持

如果问题仍然存在，请提供：
1. vision_daemon 终端输出
2. Qt 应用日志
3. 测试脚本输出
4. 摄像头型号和分辨率

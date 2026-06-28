# 轻量级水果分类模型

## 项目简介（数据集与模型在该文档的百度网盘链接中）
链接: https://pan.baidu.com/s/16YqOvcQeFe1LP8eojFcR9w?pwd=0000 

## 提取码: 0000 

这是一个基于**MindSpore框架**开发的轻量级水果分类模型，专注于**边缘设备部署**，采用**int4量化技术**，具有**CPU友好**、**高推理效率**、**易扩展**等特点。支持导出为 **ONNX** 和 **MindIR** 格式，实现跨平台部署。

该项目支持对**5种常见水果**进行分类：
- **apple** (苹果)
- **banana** (香蕉)
- **orange** (橙子)
- **pear** (梨)
- **purple** (葡萄)

## 项目亮点

### 🎯 核心优势
- **轻量级设计**：参数量少，推理速度快，适合边缘设备
- **int4量化**：模型大小更小，推理效率更高
- **CPU友好**：无需GPU支持，可在普通CPU上高效训练和推理
- **跨平台部署**：支持导出为MindIR和ONNX格式，适配多种推理框架
- **全量训练**：简化训练流程，提高模型稳定性
- **高兼容性**：兼容不同版本的MindSpore框架

### 🔬 技术难点
- **int4量化实现**：在低精度下保持模型精度
- **轻量级CNN架构设计**：平衡模型大小和精度
- **CPU训练优化**：在无GPU环境下提高训练效率
- **模型兼容性处理**：支持不同版本MindSpore框架
- **MindIR → ONNX 模型转换**：将MindSpore的MindIR格式转换为通用的ONNX格式，实现跨框架部署

### 💡 项目价值
- **学术研究**：提供轻量级模型设计和int4量化的实践案例
- **工业应用**：适合部署到资源受限的边缘设备，如嵌入式系统、智能摄像头等
- **教育演示**：便于学习深度学习模型设计和部署
- **可扩展性**：易于添加新的水果类别或扩展到其他图像分类任务

## 项目结构

```
mindspore/
├── config/                 # 配置文件目录
│   └── config.py           # 统一配置管理
├── data/                   # 数据集目录
│   └── fruits              # 数据集 
通过网盘分享的文件：数据集模型链接:                       https://pan.baidu.com/s/16YqOvcQeFe1LP8eojFcR9w?pwd=0000 
提取码: 0000 
├── models/                 # 模型定义  
│   ├── __init__.py         # 模型导入文件
│   └── lightweight_int4_model.py # 轻量级int4模型（唯一模型）
├── output/                 # 输出目录（训练完成后自动生成）
├── scripts/                # 脚本目录
│   └── camera_test.py      # 摄像头测试脚本
├── utils/                  # 工具函数
│   └── model_utils.py      # 模型工具
├── main.py                 # 主训练脚本
├── new_by.onnx             # 导出的ONNX模型（跨平台推理）
├── MODEL_CONVERSION.md     # 模型转换指南（.mindir转.ms）
├── README.md               # 项目说明
└── requirements.txt        # 依赖列表
```

## 环境要求

- Python 3.9+
- MindSpore 2.0.0+
- NumPy
- Pillow
- OpenCV (摄像头测试)

## 安装依赖

```bash
# 安装依赖
pip install -r requirements.txt
```

## 数据集支持

支持**目录结构格式**（推荐）：

```
data/
├── apple/           # 苹果图像目录
│   ├── apple_1.jpg
│   ├── apple_2.jpg
│   └── ...
├── banana/          # 香蕉图像目录
├── orange/          # 橙子图像目录
├── pear/            # 梨图像目录
└── purple/          # 葡萄图像目录
```

## 使用方法

### 1. 数据集准备

将数据集按照上述格式放置在合适的位置，并在`config/config.py`中配置数据集路径：

```python
PATH_CONFIG = {
    'data_dir': '/path/to/your/dataset',
    # ...
}
```

### 2. 训练模型

```bash
# 使用默认参数训练轻量级int4模型
python main.py

# 自定义训练参数
python main.py --model_name lightweight --epochs 50 --batch-size 64 --learning-rate 0.001
```

#### 命令行参数说明

| 参数 | 说明 | 默认值 |
|------|------|--------|
| --mode | 操作模式：train或export | 自动选择 |
| --dataset-path | 数据集路径 | 从配置文件读取 |
| --model-name | 模型名称：lightweight | lightweight |
| --epochs | 训练轮数 | 50 |
| --batch-size | 批次大小 | 16 |
| --img-size | 图像大小 | 112 |
| --learning-rate | 学习率 | 0.001 |
| --weight-decay | 权重衰减 | 0.0001 |
| --early-stopping-patience | 早停耐心值 | 20 |

### 3. 摄像头测试

```bash
# 使用默认模型测试
python scripts/camera_test.py camera

# 使用output目录中的MindIR模型测试
python scripts/camera_test.py camera --model_path output/fruit_classifier_lightweight.mindir

# 使用用于虚拟机转换的模型副本测试
python scripts/camera_test.py camera --model_path output/new_by.mindir
```

## 模型说明

### 轻量级int4模型 (LightweightInt4Net)

#### 模型架构
- **特征提取器**：4个卷积层 + BatchNorm + ReLU + MaxPooling
- **分类器**：3个全连接层 + BatchNorm + ReLU + Dropout
- **总参数量**：约4.5M，适合资源受限设备

#### 模型特点
- **轻量级设计**：减少计算量和内存占用
- **int4量化支持**：模型大小更小，推理速度更快
- **CPU友好**：优化了CPU训练和推理性能
- **高推理效率**：适合实时分类场景
- **易部署**：支持导出为MindIR格式，便于转换为.ms格式

## 输出文件说明

训练完成后，输出文件会保存在`output`目录中：

- `output/best_lightweight_model.ckpt`：验证集上表现最佳的模型权重
- `output/fruit_classifier_lightweight_final.ckpt`：最终训练完成的模型权重
- `output/fruit_classifier_lightweight.mindir`：MindIR格式模型（用于部署）
- `output/new_by.mindir`：本次训练得到的MindIR格式模型副本，用于后续在虚拟机中进行模型转换
- `new_by.onnx`：从MindIR转换的ONNX格式模型（位于项目根目录），支持ONNX Runtime跨平台推理
- `lightweight_evaluation_metrics.json`：模型评估报告（保存在项目根目录）

> **特别说明**：`output/new_by.mindir`是`output/fruit_classifier_lightweight.mindir`的副本，用户重命名后用于带到虚拟机中进行`.mindir`转`.ms`的模型转换操作。`new_by.onnx`通过MindSpore的ONNX导出功能生成，可直接使用ONNX Runtime在Windows/Linux/macOS上推理。

## 模型转换：MindIR → ONNX

这是本项目的重要技术点：**从 MindSpore 的原生 MindIR 格式转换为业界通用的 ONNX 格式**，打通了从训练框架到通用推理引擎的部署链路。

```
MindSpore训练 → MindIR导出 → ONNX转换 → ONNX Runtime推理
     ↓              ↓              ↓              ↓
   main.py    *.mindir      new_by.onnx    跨平台部署
```

### 转换流程

1. **MindSpore 训练**：使用 `main.py` 训练模型
2. **导出 MindIR**：训练完成后自动导出 `output/new_by.mindir`
3. **MindIR → ONNX**：将 MindIR 模型转换为 ONNX 格式，得到 `new_by.onnx`
4. **跨平台推理**：使用 ONNX Runtime 在任意平台（Windows/Linux/macOS）推理，无需安装 MindSpore

### 为什么重要？
- **框架解耦**：摆脱对 MindSpore 框架的依赖，推理只需 ONNX Runtime
- **跨平台部署**：ONNX 是业界标准格式，支持几乎所有推理引擎
- **边缘设备友好**：ONNX Runtime 轻量且高效，适合资源受限设备
- **生态互通**：可在 PyTorch、TensorRT、OpenVINO 等生态中直接使用

## ONNX 模型推理

项目已提供转换好的 ONNX 模型 `new_by.onnx`，可直接使用 ONNX Runtime 进行跨平台推理。

### 安装 ONNX Runtime

```bash
pip install onnxruntime numpy pillow
```

### ONNX 推理示例

```python
import onnxruntime as ort
import numpy as np
from PIL import Image

# 加载模型
session = ort.InferenceSession("new_by.onnx")
input_name = session.get_inputs()[0].name

# 预处理图像
img = Image.open("test.jpg").resize((112, 112))
img_array = np.array(img, dtype=np.float32).transpose(2, 0, 1) / 255.0
img_array = np.expand_dims(img_array, axis=0)

# 推理
outputs = session.run(None, {input_name: img_array})
predicted_class = np.argmax(outputs[0])

classes = ['apple', 'banana', 'orange', 'pear', 'purple']
print(f"预测结果: {classes[predicted_class]}")
```

## 模型转换 (.mindir转.ms)

训练完成后，可以将MindIR格式模型转换为.ms格式，用于边缘设备部署。详细步骤请参考：

[MODEL_CONVERSION.md](MODEL_CONVERSION.md)

### 转换工具使用

1. **准备转换工具**：获取MindSpore模型转换工具
2. **执行转换**：
   ```bash
   # 示例命令，具体命令请参考转换工具文档
   model_converter --model_path fruit_classifier_lightweight.mindir --output_path fruit_classifier_lightweight.ms --input_shape 1,3,112,112
   ```
3. **验证转换结果**：检查生成的.ms模型是否可以正常使用

### 转换意义
- **更好的性能**：.ms格式针对特定硬件优化，推理速度更快
- **更小的体积**：进一步压缩模型大小
- **更好的兼容性**：适合特定边缘设备平台
- **更高的安全性**：提供模型保护机制

## 配置管理

所有配置参数集中在`config/config.py`文件中，包括：

- **DATASET_CONFIG**：数据集划分比例、图像大小、批次大小等
- **TRAIN_CONFIG**：训练轮数、学习率、权重衰减等
- **MODEL_CONFIG**：模型名称、类别数量等
- **DEVICE_CONFIG**：设备类型、运行模式等
- **PATH_CONFIG**：数据集路径、输出目录等
- **EVAL_CONFIG**：评估相关配置

可以直接修改配置文件中的参数，或者通过命令行参数覆盖。

## 模型评估

训练完成后，模型会自动在测试集上进行评估，生成详细的评估指标，包括：

- **总体准确率**：所有类别的平均准确率
- **类别准确率**：每个类别的准确率
- **精确率、召回率和F1值**：每个类别的详细评估指标
- **混淆矩阵**：展示类别间的误分类情况

评估结果会保存在`lightweight_evaluation_metrics.json`文件中。

## 开源价值

### 🔓 开放与共享
- 提供完整的轻量级模型设计和训练代码
- 支持自定义数据集和扩展新类别
- 详细的文档和使用指南

### 🔧 易于扩展
- 支持添加新的水果类别
- 可修改模型架构以适应不同需求
- 支持不同的量化方案

### 🤝 欢迎贡献
- 欢迎提交Issue和Pull Request
- 欢迎提出改进建议和功能需求
- 欢迎分享使用案例和部署经验

## 许可证

MIT License

## 联系方式

如有问题或建议，欢迎通过以下方式联系：
- 提交Issue到GitHub仓库
- 发送邮件至：2799485837@qq.com

## 致谢

感谢MindSpore团队提供的深度学习框架支持！

---

**轻量级水果分类模型** - 专注于边缘设备部署的高效图像分类解决方案

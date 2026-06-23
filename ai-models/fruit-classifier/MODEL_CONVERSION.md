# 模型转换指南：从 .mindir 到 .ms 格式

本文档介绍如何将训练好的 MindSpore 模型（.mindir 格式）转换为 MindSpore Lite 支持的 .ms 格式，用于边缘设备部署。

## 一、转换前准备

### 1.1 检查模型算子
确保模型中使用的算子都在 MindSpore Lite 支持列表中。本项目已将不支持的 `AdaptiveAvgPool2d` 算子替换为 MindSpore Lite 支持的 `GlobalAvgPooling` 算子。

### 1.2 准备训练好的模型
使用修改后的模型训练或重新导出已有的模型权重为 .mindir 格式：

```bash
# 使用 main.py 训练并导出模型
python main.py --mode train --model_name lightweight --epochs 100
```

## 二、下载 MindSpore Lite

### 2.1 下载地址
从 MindSpore 官网下载与训练时使用的 MindSpore 版本兼容的 MindSpore Lite 发布包：

https://www.mindspore.cn/lite/docs/zh-CN/master/use/downloads.html

### 2.2 选择合适的版本
- 选择与训练模型时使用的 MindSpore 版本兼容的 Lite 版本
- 选择 Windows/Linux 版本（根据你的转换环境）
- 选择 CPU 架构（x86_64 或 ARM）

### 2.3 解压发布包
下载后解压到项目目录下，例如：
```
mindspore-lite-2.7.1-win-x64/
├── converter_lite.exe   # 模型转换工具
├── runtime/            # 运行时库
└── tools/              # 辅助工具
```

## 三、执行模型转换

### 3.1 基本转换命令
使用 `converter_lite` 工具执行转换：

```bash
# Windows 命令
converter_lite --fmk=MINDIR --modelFile=model.mindir --outputFile=model.ms

# Linux 命令
./converter_lite --fmk=MINDIR --modelFile=model.mindir --outputFile=model.ms
```

### 3.2 常用参数说明
| 参数 | 说明 | 示例 |
|------|------|------|
| `--fmk` | 输入模型格式 | `--fmk=MINDIR` |
| `--modelFile` | 输入模型路径 | `--modelFile=fruit_classifier_lightweight.mindir` |
| `--outputFile` | 输出模型路径 | `--outputFile=fruit_classifier.ms` |
| `--inputShape` | 指定输入形状 | `--inputShape="input:1,3,224,224"` |
| `--optimize` | 优化级别（0-3） | `--optimize=2` |
| `--outputDataType` | 输出数据类型 | `--outputDataType=float32` |

### 3.3 示例命令

**示例 1：转换轻量级模型**
```bash
# Windows
converter_lite --fmk=MINDIR --modelFile=fruit_classifier_lightweight.mindir --outputFile=fruit_classifier_lightweight.ms

# Linux
./converter_lite --fmk=MINDIR --modelFile=fruit_classifier_lightweight.mindir --outputFile=fruit_classifier_lightweight.ms
```

**示例 2：指定输入形状**
```bash
converter_lite --fmk=MINDIR --modelFile=fruit_classifier.mindir --outputFile=fruit_classifier.ms --inputShape="input:1,3,224,224"
```

## 四、验证转换结果

### 4.1 检查输出文件
转换成功后，会在指定目录生成 .ms 文件，例如：
```
fruit_classifier_lightweight.ms  # 转换后的模型文件
```

### 4.2 查看转换日志
转换过程中会输出日志信息，包含转换状态、模型大小、优化信息等。

## 五、常见问题及解决方案

### 5.1 算子不支持
**问题**：转换失败，提示 "不支持算子 xxx"

**解决方案**：
1. 检查模型中是否使用了 MindSpore Lite 不支持的算子
2. 将不支持的算子替换为支持的替代算子
3. 升级 MindSpore Lite 到最新版本，查看是否已支持该算子

### 5.2 模型版本不兼容
**问题**：转换失败，提示版本不兼容

**解决方案**：
1. 确保 MindSpore Lite 版本与训练模型时使用的 MindSpore 版本兼容
2. 重新训练模型或使用兼容版本的 MindSpore

### 5.3 转换后模型精度下降
**问题**：转换后的模型精度明显下降

**解决方案**：
1. 调整转换参数，例如降低优化级别
2. 确保输入数据预处理与训练时一致
3. 检查模型转换过程中是否丢失了某些关键信息

## 六、边缘部署

### 6.1 使用转换后的模型
转换生成的 .ms 文件可以用于：
- 移动端部署（Android/iOS）
- 边缘设备部署（树莓派、Jetson 等）
- 嵌入式设备部署

### 6.2 部署示例
MindSpore Lite 提供了多种语言的部署 API，包括 C++、Java、Python 等。详细部署指南请参考：

https://www.mindspore.cn/lite/docs/zh-CN/master/infer/inference.html

## 七、注意事项

1. **版本兼容性**：确保 MindSpore Lite 版本与训练模型的 MindSpore 版本兼容
2. **算子支持**：在设计模型时尽量使用 MindSpore Lite 支持的算子
3. **模型优化**：转换时可以根据部署设备调整优化级别
4. **输入形状**：确保转换时指定的输入形状与实际使用时一致
5. **数据类型**：根据部署设备的计算能力选择合适的输出数据类型

## 八、更新日志

- 2025-12-08：初始版本，添加了基本转换步骤和常见问题
- 2025-12-08：更新了模型算子替换说明

---

**更多信息请参考 MindSpore Lite 官方文档：**
https://www.mindspore.cn/lite/docs/zh-CN/master/index.html

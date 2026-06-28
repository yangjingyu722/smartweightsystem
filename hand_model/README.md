# ✋ Hand Detection Model

独立的**手部检测模型**，基于 YOLOv8n，单分类 (hand)，全量数据训练。

## 目录结构

```
hand_model/
├── README.md             # 本文件
├── build_dataset.py      # 从源数据构建全量手部数据集
├── train.py              # 训练脚本（参数与原版 train_hand.py 一致）
├── detect.py             # 实时检测演示
├── export_onnx.py        # 导出 ONNX 格式
├── prepare_autodl.py     # 打包 → AutoDL 云端训练包
├── run.sh                # 本地一键训练
├── data/                 # 数据集（由 build_dataset.py 生成）— gitignore
│   ├── images/
│   │   ├── train/        # 训练图片（软链接 or 复制）
│   │   └── val/          # 验证图片
│   ├── labels/
│   │   ├── train/        # 训练标签（仅 hand 类）
│   │   └── val/          # 验证标签（仅 hand 类）
│   └── data.yaml         # 数据集配置（相对路径）
├── outputs/              # 训练产出 — gitignore（仅 best.pt 被追踪）
│   └── <实验名>/
│       ├── weights/
│       │   ├── best.pt     # 最佳模型 ✓ git tracked
│       │   ├── last.pt     # 最后 checkpoint
│       │   └── best.onnx   # ONNX 导出
│       ├── results.csv
│       └── *.png
└── hand_model_autodl.tar.gz  # AutoDL 打包产物 — gitignore
```

## 数据

| Split | Images | Hand Boxes | 来源 |
|-------|--------|------------|------|
| Train | 7881   | 8846       | fruit_hand/train + test 合并 |
| Val   | 1888   | 2272       | fruit_hand/val（原始划分） |
| **Total** | **9769** | **11118** | 全量，无遗漏 |

- 源数据：`/mnt/E/datasets/fruit_hand`（17 类合并数据集）
- 提取方式：保留所有包含 class 0 (hand) 的图片，丢弃其他 16 类标签
- 保持源数据原始 train/val 划分，test 合并到 train 最大化训练数据

## 快速开始

### 1. 构建数据集

```bash
cd hand_model

# 本地训练 — 软链接模式（不占额外磁盘空间）
python3 build_dataset.py

# AutoDL 打包 — 复制模式（实体文件）
python3 build_dataset.py --copy
```

### 2. 训练

```bash
# 一键训练
bash run.sh

# 或手动
python3 train.py                    # 默认 hand_full_v1, 150 epochs
python3 train.py hand_full_v2 200   # 自定义实验名和轮数
```

### 3. 实时检测

```bash
python3 detect.py                                    # 自动查找 best.pt
python3 detect.py outputs/hand_full_v1/weights/best.pt 0 0.5
```

按键：`q` 退出 / `s` 截图 / `↑↓` 调阈值

### 4. 导出 ONNX

```bash
python3 export_onnx.py                # FP32
python3 export_onnx.py --half         # FP16
```

## AutoDL 云端训练

```bash
# 1. 本地打包（产出 hand_model_autodl.tar.gz）
python3 prepare_autodl.py

# 2. 上传到 AutoDL 实例

# 3. 在 AutoDL 终端:
tar xzf hand_model_autodl.tar.gz
cd hand_model_autodl
bash run.sh

# 4. 下载产物
# outputs/hand_full_v1/weights/best.pt
# outputs/hand_full_v1/weights/best.onnx
```

打包脚本会自动：
- 用 `--copy` 模式构建数据（实体文件，不依赖源数据挂载）
- 复制所有源码和 run.sh
- 压缩为单个 tar.gz

## 模型架构

| 项目 | 说明 |
|------|------|
| 架构 | YOLOv8n (nano) |
| 参数量 | ~3.2M |
| 输入尺寸 | 640×640 |
| 类别 | 1 (hand) |
| 基础权重 | `yolov8n.pt` (COCO pretrain) |

## 训练配置

与原版 `scripts/train_hand.py` 参数一致：

| 参数 | 值 | 说明 |
|------|-----|------|
| epochs | 150 | 默认，CLI 可覆盖 |
| batch | 8-32 | 根据显存自动调整 |
| imgsz | 640 | 输入分辨率 |
| optimizer | auto | 自动选择 |
| lr0 | 0.01 | 初始学习率 |
| lrf | 0.01 | 最终学习率因子 |
| cos_lr | True | 余弦学习率调度 |
| patience | 30 | 早停轮数 |
| warmup_epochs | 2 | 预热轮数 |
| amp | 自动 | PyTorch ≥2.8 自动禁用 |

## 与水果模型的配合

本模型是双模型方案的一部分：

```
Camera → Hand Model → hand detected?
  ├─ YES → "请移开双手"
  └─ NO  → Fruit Model → 称重计价
```

- **水果模型** (fruit_5cls): Blueberries, apple, grape, orange, pear — 在 `scripts/` 中
- **手部模型** (hand_1cls): hand — 本目录

联合推理脚本：`scripts/detect_two_models.py`

## 硬件兼容

| GPU 显存 | batch | 适用场景 |
|----------|-------|----------|
| ≥24 GB  | 32    | 云端训练 (RTX 5090 / A100) |
| ≥12 GB  | 16    | 中端 GPU |
| ≤8 GB   | 8     | 笔记本 (RTX 4060) |

## 环境

- Python ≥3.10
- ultralytics ≥8.0
- PyTorch ≥2.0
- CUDA (推荐)

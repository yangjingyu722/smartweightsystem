#!/usr/bin/env python3
"""
手部检测模型训练 — YOLOv8n
============================
类别: [hand] (nc=1)
数据: hand_model/data/ (全量手部数据，保持原始 train/val 划分)

用法:
  python train.py                              # 默认配置训练
  python train.py hand_full_v1 200             # 自定义实验名和轮数
  python train.py hand_full_v1 200 yolov8s.pt  # 用更大的模型
  python train.py hand_full_v1 200 yolov8n.pt 128  # 手动指定 batch
"""

import sys
import time
from pathlib import Path

from ultralytics import YOLO

# ── 路径 ──────────────────────────────────────
ROOT = Path(__file__).resolve().parent
DATA_YAML = str(ROOT / "data" / "data.yaml")
PROJECT = str(ROOT / "outputs")

# ── 命令行参数 ────────────────────────────────
NAME   = sys.argv[1] if len(sys.argv) > 1 else "hand_full_v1"
EPOCHS = int(sys.argv[2]) if len(sys.argv) > 2 else 150
MODEL  = sys.argv[3] if len(sys.argv) > 3 else "yolov8n.pt"
BATCH_OVERRIDE = int(sys.argv[4]) if len(sys.argv) > 4 else None

OUT_DIR = f"{PROJECT}/{NAME}"

# ── 环境检查 ──────────────────────────────────
import torch

print("=" * 60)
print("  ✋ 手部检测模型训练 — 全量数据")
print(f"  类别: hand (nc=1)")
print(f"  数据: {DATA_YAML}")
print(f"  基础模型: {MODEL}")
print(f"  轮数: {EPOCHS}")
print(f"  输出: {OUT_DIR}")
print("=" * 60)

if not Path(DATA_YAML).exists():
    print(f"\n❌ 数据文件不存在: {DATA_YAML}")
    print("   请先运行: python build_dataset.py")
    sys.exit(1)

# ── GPU / batch / amp 检测 ────────────────────
gpu_mem = 0
torch_ver = tuple(int(x) for x in torch.__version__.split(".")[:2])

if torch.cuda.is_available():
    gpu_name = torch.cuda.get_device_name(0)
    gpu_mem = torch.cuda.get_device_properties(0).total_memory / 1024**3
    print(f"\n🖥️  GPU: {gpu_name} ({gpu_mem:.0f}GB)")
    print(f"   PyTorch: {torch.__version__}  CUDA: {torch.version.cuda}")
else:
    print("\n⚠️  未检测到 GPU，将使用 CPU（非常慢！）")

# batch size (yolov8n 显存占用小，大 GPU 可以开更大)
if BATCH_OVERRIDE:
    BATCH = BATCH_OVERRIDE
elif gpu_mem >= 24:
    BATCH = 64
elif gpu_mem >= 12:
    BATCH = 16
else:
    BATCH = 8

# AMP — PyTorch 2.8+ 已知兼容性问题
USE_AMP = True
if torch_ver >= (2, 8):
    print("   ⚠️  PyTorch >= 2.8 检测到，自动禁用 AMP（已知兼容性问题）")
    USE_AMP = False

print(f"   batch_size = {BATCH}")
print(f"   amp = {USE_AMP}")

# ── 训练 ──────────────────────────────────────
print(f"\n🚀 开始训练...\n")
t_start = time.time()

model = YOLO(MODEL)

results = model.train(
    data=DATA_YAML,
    epochs=EPOCHS,
    imgsz=640,
    batch=BATCH,
    device=0 if torch.cuda.is_available() else "cpu",
    amp=USE_AMP,
    patience=30,            # 与原版 train_hand.py 一致
    save=True,
    save_period=20,
    project=PROJECT,
    name=NAME,
    exist_ok=True,
    pretrained=True,
    optimizer="auto",
    verbose=True,
    plots=True,
    cos_lr=True,
    warmup_epochs=2,        # 与原版 train_hand.py 一致
    lr0=0.01,
    lrf=0.01,
    cls=0.5,
)

elapsed = (time.time() - t_start) / 60
print(f"\n{'=' * 60}")
print(f"✅ 训练完成! 耗时: {elapsed:.0f} 分钟")
print(f"   最佳模型: {results.save_dir}/weights/best.pt")
print(f"   最后模型: {results.save_dir}/weights/last.pt")
print(f"{'=' * 60}")

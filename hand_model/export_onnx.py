#!/usr/bin/env python3
"""
手部模型 → ONNX 导出
====================
将训练好的 best.pt 导出为 ONNX 格式，用于生产部署。

用法:
  python export_onnx.py                                    # 自动查找 best.pt
  python export_onnx.py outputs/hand_full_v1/weights/best.pt  # 指定模型
  python export_onnx.py my_model.pt --half                 # FP16 导出

输出:
  hand_model/outputs/<exp_name>/weights/best.onnx
"""

import argparse
import sys
from pathlib import Path

from ultralytics import YOLO

ROOT = Path(__file__).resolve().parent


def find_best_pt() -> str | None:
    """自动搜索最佳模型"""
    candidates = [
        ROOT / "outputs" / "hand_full_v1" / "weights" / "best.pt",
    ]
    for c in candidates:
        if c.exists():
            return str(c)

    # 扫描 outputs 目录
    outputs_dir = ROOT / "outputs"
    if outputs_dir.exists():
        for exp_dir in sorted(outputs_dir.iterdir(), reverse=True):
            if exp_dir.is_dir():
                pt = exp_dir / "weights" / "best.pt"
                if pt.exists():
                    return str(pt)
    return None


def main():
    parser = argparse.ArgumentParser(description="手部模型导出 ONNX")
    parser.add_argument(
        "model", nargs="?", default=None,
        help="模型路径 (.pt)，默认自动查找"
    )
    parser.add_argument(
        "--half", action="store_true",
        help="导出 FP16 精度（减小体积，加速推理）"
    )
    parser.add_argument(
        "--imgsz", type=int, default=640,
        help="输入尺寸 (默认 640)"
    )
    parser.add_argument(
        "--opset", type=int, default=12,
        help="ONNX opset 版本 (默认 12)"
    )
    parser.add_argument(
        "--simplify", action="store_true", default=True,
        help="简化 ONNX 图 (默认开启)"
    )
    parser.add_argument(
        "--no-simplify", action="store_true",
        help="不简化 ONNX 图"
    )
    args = parser.parse_args()

    model_path = args.model or find_best_pt()
    if model_path is None:
        print("❌ 未找到模型！请先训练或手动指定路径")
        sys.exit(1)

    model_path = Path(model_path)
    if not model_path.exists():
        print(f"❌ 模型文件不存在: {model_path}")
        sys.exit(1)

    print("=" * 60)
    print("  ✋ 手部模型 → ONNX 导出")
    print(f"  输入: {model_path}")
    print(f"  FP16: {args.half}")
    print(f"  imgsz: {args.imgsz}")
    print(f"  opset: {args.opset}")
    print("=" * 60)

    # 加载模型
    model = YOLO(str(model_path))
    print(f"\n📦 模型类别: {list(model.names.values())}")

    # 导出
    onnx_path = model.export(
        format="onnx",
        imgsz=args.imgsz,
        half=args.half,
        opset=args.opset,
        simplify=args.simplify and not args.no_simplify,
    )

    print(f"\n{'=' * 60}")
    print(f"✅ 导出成功!")
    print(f"   ONNX: {onnx_path}")
    if args.half:
        print(f"   精度: FP16")
    else:
        print(f"   精度: FP32")
    size_mb = Path(onnx_path).stat().st_size / 1024 / 1024
    print(f"   大小: {size_mb:.1f} MB")
    print(f"{'=' * 60}")


if __name__ == "__main__":
    main()

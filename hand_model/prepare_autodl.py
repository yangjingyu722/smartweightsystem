#!/usr/bin/env python3
"""
打包手部模型工程 → AutoDL 云端训练包
=====================================
产出: hand_model_autodl.tar.gz （自包含，可直接上传 AutoDL）

包含:
  - train.py / detect.py / export_onnx.py   # 源码
  - run.sh                                   # 一键训练脚本
  - data/                                    # 全量手部数据（实体文件）
  - outputs/                                 # 空目录，训练产出放这里

用法:
  python prepare_autodl.py                   # 默认打包
  python prepare_autodl.py --name hand_v2    # 自定义包名
"""

import argparse
import shutil
import subprocess
import sys
import tarfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent
PROJECT_ROOT = ROOT.parent

# 需要打包的源码文件
SOURCE_FILES = ["train.py", "detect.py", "export_onnx.py"]


def build_data_into(tmp_dir: Path):
    """用 build_dataset.py --copy --dst <tmp_dir/data> 直接构建到临时目录（不动本地 data/）"""
    print("📦 构建数据集（--copy → 临时目录）...")
    result = subprocess.run(
        [sys.executable, str(ROOT / "build_dataset.py"),
         "--copy", "--dst", str(tmp_dir / "data")],
        cwd=str(ROOT),
        capture_output=True, text=True,
    )
    print(result.stdout)
    if result.returncode != 0:
        print("❌ 构建失败!")
        print(result.stderr)
        sys.exit(1)


def write_run_sh(dst: Path, pkg_name: str):
    """生成云端一键训练脚本"""
    script = f"""#!/bin/bash
# ============================================
#  手部检测模型 — AutoDL 一键训练
#  类别: hand (nc=1)
#  数据: {pkg_name}/data/ (全量)
# ============================================
set -e

echo "============================================"
echo "  ✋ Hand Detection — AutoDL Training"
echo "  类别: hand (nc=1)"
echo "============================================"

# ── 检查数据 ────────────────────────────────
if [ ! -f "data/data.yaml" ]; then
    echo ""
    echo "❌ 数据不存在! 请确保已解压 {pkg_name}.tar.gz"
    echo "   tar xzf {pkg_name}.tar.gz"
    echo "   cd {pkg_name}"
    exit 1
fi

echo ""
echo "📊 数据统计:"
echo "   Train: $(ls data/images/train/ 2>/dev/null | wc -l) 张"
echo "   Val:   $(ls data/images/val/ 2>/dev/null | wc -l) 张"

# ── 安装依赖 ────────────────────────────────
echo ""
echo "📦 检查依赖..."

python3 -c "import torch; print(f'   PyTorch {{torch.__version__}}, CUDA: {{torch.cuda.is_available()}}')" 2>/dev/null || {{
    echo "   安装 PyTorch..."
    pip3 install torch torchvision --index-url https://download.pytorch.org/whl/cu121
}}

python3 -c "import ultralytics; print(f'   ultralytics {{ultralytics.__version__}}')" 2>/dev/null || {{
    echo "   安装 ultralytics..."
    pip3 install ultralytics opencv-python-headless
}}

# ── 训练 ────────────────────────────────────
echo ""
echo "🚀 开始训练..."
echo ""

python3 train.py hand_full_v1 150

# ── 导出 ONNX ───────────────────────────────
echo ""
echo "📦 导出 ONNX..."
python3 export_onnx.py --half || echo "   ⚠ ONNX 导出失败（可稍后手动导出）"

# ── 完成 ────────────────────────────────────
echo ""
echo "============================================"
echo "✅ 训练完成!"
echo "   产物: outputs/hand_full_v1/weights/"
echo "============================================"
ls -lh outputs/hand_full_v1/weights/ 2>/dev/null || echo "   (检查 outputs/ 目录)"
"""
    (dst / "run.sh").write_text(script)
    (dst / "run.sh").chmod(0o755)
    print("  ✓ run.sh")


def main():
    parser = argparse.ArgumentParser(description="打包手部模型工程 → AutoDL")
    parser.add_argument("--name", default="hand_model_autodl",
                        help="包名 (默认: hand_model_autodl)")
    parser.add_argument("--no-build", action="store_true",
                        help="跳过 build_dataset.py（如果 data/ 已就绪）")
    args = parser.parse_args()

    pkg_name = args.name
    tmp_dir = Path(f"/tmp/{pkg_name}")
    tarball = PROJECT_ROOT / f"{pkg_name}.tar.gz"

    print("=" * 60)
    print("  ✋ 打包手部模型工程 → AutoDL")
    print(f"  包名: {pkg_name}.tar.gz")
    print(f"  输出: {tarball}")
    print("=" * 60)

    # ── 清理临时目录 ──────────────────────────
    if tmp_dir.exists():
        shutil.rmtree(tmp_dir)
    tmp_dir.mkdir(parents=True)

    # ── Step 1: 构建数据到临时目录 ────────────
    if not args.no_build:
        build_data_into(tmp_dir)
    else:
        print("⏭️  跳过数据集构建（--no-build）")
        # 手动从本地复制
        data_src = ROOT / "data"
        if data_src.exists():
            print(f"  从 {data_src} 复制...")
            shutil.copytree(data_src, tmp_dir / "data", symlinks=False)

    # ── Step 2: 复制源码 ──────────────────────
    print("\n📋 复制源码...")
    for fname in SOURCE_FILES:
        src = ROOT / fname
        if src.exists():
            shutil.copy2(src, tmp_dir / fname)
            print(f"  ✓ {fname}")
        else:
            print(f"  ⚠ 缺少: {fname}")

    # ── Step 3: 生成 run.sh ───────────────────
    print("\n📝 生成 run.sh...")
    write_run_sh(tmp_dir, pkg_name)

    # ── Step 4: 验证数据 ──────────────────────
    print("\n📦 验证数据...")
    data_dir = tmp_dir / "data"
    if not data_dir.exists():
        print("❌ data/ 不存在！")
        sys.exit(1)
    for split in ["train", "val"]:
        n_img = len(list((data_dir / "images" / split).glob("*")))
        n_lbl = len(list((data_dir / "labels" / split).glob("*")))
        print(f"   {split}: {n_img} images, {n_lbl} labels")

    # ── Step 5: 创建 outputs 目录 ──────────────
    (tmp_dir / "outputs").mkdir(exist_ok=True)
    (tmp_dir / "outputs" / ".gitkeep").touch()

    # ── Step 6: 数据统计 ──────────────────────
    data_total = sum(
        f.stat().st_size
        for f in data_dir.rglob("*") if f.is_file()
    )
    print(f"\n📊 数据总大小: {data_total / 1024**2:.0f} MB")

    # ── Step 7: 压缩 ──────────────────────────
    print(f"\n🗜️  压缩 {pkg_name}.tar.gz ...")
    if tarball.exists():
        tarball.unlink()

    with tarfile.open(tarball, "w:gz") as tar:
        tar.add(tmp_dir, arcname=pkg_name)

    size_mb = tarball.stat().st_size / 1024**2
    print(f"   ✅ {tarball} ({size_mb:.0f} MB)")

    # ── 清理临时目录 ──────────────────────────
    shutil.rmtree(tmp_dir)
    print("   🧹 临时目录已清理")

    # ── 完成 ──────────────────────────────────
    print(f"""
{'=' * 60}
📋 AutoDL 使用步骤:

  1. 上传 {tarball.name} 到 AutoDL 实例
     （网盘或 scp）

  2. 在 AutoDL 终端:
     tar xzf {pkg_name}.tar.gz
     cd {pkg_name}
     bash run.sh

  3. 训练完成后下载产物:
     outputs/hand_full_v1/weights/best.pt
     outputs/hand_full_v1/weights/best.onnx
{'=' * 60}
""")


if __name__ == "__main__":
    main()

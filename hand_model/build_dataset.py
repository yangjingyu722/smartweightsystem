#!/usr/bin/env python3
"""
从 17 类源数据集提取全量手部数据，保持原始 train/val 划分。

源数据: /mnt/E/datasets/fruit_hand (train + val + test)
  - 扫描所有标签，找到包含 class 0 (hand) 的图片
  - 只保留 hand 标签行，丢弃其他 16 类
  - 保持原始 train/val 划分不变
  - 默认 soft link 图片；--copy 则复制实体文件（给 AutoDL 打包用）

输出: hand_model/data/
  ├── images/train/
  ├── images/val/
  ├── labels/train/    # 只含 hand (class 0)
  ├── labels/val/
  └── data.yaml

用法:
  python build_dataset.py              # 软链接模式（本地训练）
  python build_dataset.py --copy       # 复制模式（给 AutoDL 打包）
"""

import argparse
import shutil
from pathlib import Path

# ── 路径配置 ──────────────────────────────────
SRC = Path("/mnt/E/datasets/fruit_hand")

# 类别: 只保留 hand (class 0)
HAND_CLASS_ID = 0
CLASSES = ["hand"]

# DST 在 main() 中根据参数设置


def find_image(split: str, stem: str) -> Path | None:
    """在源 split 目录中查找对应图片"""
    img_dir = SRC / "images" / split
    for ext in (".jpg", ".JPG", ".png", ".PNG", ".jpeg", ".JPEG", ".bmp", ".BMP"):
        p = img_dir / f"{stem}{ext}"
        if p.exists():
            return p
    return None


def build_split(split: str, copy_files: bool = False) -> tuple[int, int]:
    """
    处理一个 split (train/val/test)。
    copy_files=False → 软链接; True → 复制实体文件
    返回: (图片数, hand框数)
    """
    src_lbl_dir = SRC / "labels" / split

    dst_img_dir = DST / "images" / split
    dst_lbl_dir = DST / "labels" / split
    dst_img_dir.mkdir(parents=True, exist_ok=True)
    dst_lbl_dir.mkdir(parents=True, exist_ok=True)

    if not src_lbl_dir.exists():
        print(f"  ⚠ {split}: 源目录不存在，跳过")
        return 0, 0

    n_images = 0
    n_boxes = 0

    for lbl_file in sorted(src_lbl_dir.glob("*.txt")):
        stem = lbl_file.stem

        # 提取 hand 标签行
        hand_lines = []
        for line in lbl_file.read_text().strip().splitlines():
            line = line.strip()
            if not line:
                continue
            parts = line.split()
            if int(parts[0]) == HAND_CLASS_ID:
                hand_lines.append(" ".join(parts))

        if not hand_lines:
            continue

        # 查找对应图片
        img_path = find_image(split, stem)
        if img_path is None:
            print(f"  ⚠ 找不到图片: {stem} in {split}")
            continue

        # 图片: 软链接 or 复制
        dst_img = dst_img_dir / img_path.name
        if not dst_img.exists():
            if copy_files:
                shutil.copy2(img_path, dst_img)
            else:
                dst_img.symlink_to(img_path.resolve())

        # 写入标签 (只含 hand 行)
        dst_lbl = dst_lbl_dir / f"{stem}.txt"
        dst_lbl.write_text("\n".join(hand_lines) + "\n")

        n_images += 1
        n_boxes += len(hand_lines)

    return n_images, n_boxes


def merge_test_to_train(copy_files: bool = False):
    """把 test split 的数据合并到 train"""
    test_lbl_dir = DST / "labels" / "test"
    test_img_dir = DST / "images" / "test"
    train_lbl_dir = DST / "labels" / "train"
    train_img_dir = DST / "images" / "train"

    if not test_lbl_dir.exists():
        return 0, 0

    n_img, n_box = 0, 0

    for lbl in test_lbl_dir.glob("*.txt"):
        target = train_lbl_dir / lbl.name
        if not target.exists():
            shutil.copy(lbl, target)
        # 统计框数
        n_box += len([l for l in lbl.read_text().strip().splitlines() if l.strip()])
        n_img += 1

    for img in test_img_dir.iterdir():
        target = train_img_dir / img.name
        if not target.exists():
            if copy_files or not img.is_symlink():
                shutil.copy2(img.resolve() if img.is_symlink() else img, target)
            else:
                target.symlink_to(img.resolve())

    # 删除 test 目录
    shutil.rmtree(DST / "labels" / "test", ignore_errors=True)
    shutil.rmtree(DST / "images" / "test", ignore_errors=True)

    return n_img, n_box


def write_data_yaml(train_dir: str, val_dir: str):
    """生成 data.yaml"""
    yaml_path = DST / "data.yaml"
    # 注意: ultralytics 8.x 将 path 解析为相对于 CWD 而非 yaml 所在目录
    # data.yaml 在 data/ 下，运行时 CWD 是 hand_model/，所以 path 要指向 ./data
    content = (
        f"# 手部检测数据集 — 全量 hand 数据\n"
        f"# 自动生成 by hand_model/build_dataset.py\n"
        f"# 源数据: {SRC}\n"
        f"path: ./data\n"
        f"train: images/train\n"
        f"val: images/val\n"
        f"\n"
        f"nc: {len(CLASSES)}\n"
        f"names: {CLASSES}\n"
    )
    yaml_path.write_text(content)
    print(f"  ✓ {yaml_path}")


def main():
    parser = argparse.ArgumentParser(description="构建全量手部数据集")
    parser.add_argument(
        "--copy", action="store_true",
        help="复制实体图片文件（而非软链接），用于 AutoDL 打包",
    )
    parser.add_argument(
        "--dst", type=Path, default=(Path(__file__).resolve().parent / "data"),
        help="输出目录 (默认: hand_model/data/)",
    )
    parser.add_argument(
        "--no-merge-test", action="store_true",
        help="不合并 test 集，严格只用 train+val",
    )
    args = parser.parse_args()

    global DST
    DST = Path(args.dst)

    # 清理旧数据
    if DST.exists():
        shutil.rmtree(DST)
    DST.mkdir(parents=True)

    link_mode = "复制实体文件" if args.copy else "软链接"
    print("=" * 60)
    print("✋ 构建全量手部数据集")
    print(f"   源数据: {SRC}")
    print(f"   目标:   {DST}")
    print(f"   类别:   {CLASSES}")
    print(f"   模式:   {link_mode}")
    print("=" * 60)

    stats = {}

    # ── Train ──────────────────────────────────
    print("\n📦 Train")
    n_img, n_box = build_split("train", copy_files=args.copy)
    stats["train"] = (n_img, n_box)
    print(f"   {n_img} images, {n_box} hand boxes")

    # ── Val ────────────────────────────────────
    print("\n📦 Val")
    n_img, n_box = build_split("val", copy_files=args.copy)
    stats["val"] = (n_img, n_box)
    print(f"   {n_img} images, {n_box} hand boxes")

    # ── Test (可选合并到 train) ────────────────
    if not args.no_merge_test:
        print("\n📦 Test → 合并到 Train")
        n_img, n_box = build_split("test", copy_files=args.copy)
        if n_img > 0:
            add_img, add_box = merge_test_to_train(copy_files=args.copy)
            old_train_n, old_train_box = stats["train"]
            stats["train"] = (old_train_n + add_img, old_train_box + add_box)
            print(f"   test → train: +{add_img} images, +{add_box} boxes")
            print(f"   train 合计: {stats['train'][0]} images, {stats['train'][1]} boxes")

    # ── 写入 data.yaml ─────────────────────────
    print(f"\n📝 生成 data.yaml")
    write_data_yaml("images/train", "images/val")

    # ── 汇总 ────────────────────────────────────
    train_n, train_box = stats["train"]
    val_n, val_box = stats["val"]
    total_n = train_n + val_n
    total_box = train_box + val_box

    print(f"\n{'=' * 60}")
    print(f"✅ 全量手部数据集构建完成")
    print(f"   Train: {train_n} images, {train_box} boxes")
    print(f"   Val:   {val_n} images, {val_box} boxes")
    print(f"   Total: {total_n} images, {total_box} boxes")
    print(f"   路径: {DST}")
    print(f"{'=' * 60}")


if __name__ == "__main__":
    main()

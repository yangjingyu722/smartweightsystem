#!/bin/bash
# ============================================
#  手部检测模型 — 本地一键训练
#  用法: bash run.sh [实验名] [epochs]
#  示例: bash run.sh hand_full_v1 150
# ============================================
set -e

NAME="${1:-hand_full_v1}"
EPOCHS="${2:-150}"

echo "============================================"
echo "  ✋ Hand Detection — Local Training"
echo "  实验: $NAME"
echo "  轮数: $EPOCHS"
echo "============================================"

# ── 检查数据 ────────────────────────────────
if [ ! -f "data/data.yaml" ]; then
    echo ""
    echo "❌ 数据不存在! 请先构建数据集:"
    echo "   python3 build_dataset.py"
    exit 1
fi

echo ""
echo "📊 数据统计:"
echo "   Train: $(ls data/images/train/ 2>/dev/null | wc -l) 张"
echo "   Val:   $(ls data/images/val/ 2>/dev/null | wc -l) 张"

# ── 训练 ────────────────────────────────────
echo ""
echo "🚀 开始训练..."
echo ""

python3 train.py "$NAME" "$EPOCHS"

# ── 完成 ────────────────────────────────────
echo ""
echo "============================================"
echo "✅ 训练完成!"
echo "   产物: outputs/$NAME/weights/"
echo "============================================"
ls -lh "outputs/$NAME/weights/" 2>/dev/null || echo "   (检查 outputs/ 目录)"

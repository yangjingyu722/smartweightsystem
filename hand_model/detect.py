#!/usr/bin/env python3
"""
手部检测 — 实时摄像头演示
==========================
加载训练好的手部模型，实时检测并显示。

用法:
  python detect.py                                    # 自动查找最佳模型
  python detect.py outputs/hand_full_v1/weights/best.pt  # 指定模型
  python detect.py my_model.pt 0 0.5                   # 指定模型、摄像头、阈值

按键:
  q — 退出
  s — 截图
  ↑ — 提高置信度阈值 (+0.05)
  ↓ — 降低置信度阈值 (-0.05)
"""

import sys
import time
from pathlib import Path

import cv2
from ultralytics import YOLO

# ── 默认模型搜索 ──────────────────────────────
ROOT = Path(__file__).resolve().parent

MODEL_CANDIDATES = [
    ROOT / "outputs" / "hand_full_v1" / "weights" / "best.pt",
    ROOT / "outputs" / "hand_full_v1" / "weights" / "last.pt",
    # 遍历 outputs 下所有子目录找 best.pt
]


def find_model() -> str | None:
    """自动搜索最佳模型"""
    # 先检查已知路径
    for c in MODEL_CANDIDATES:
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


# ── 命令行参数 ────────────────────────────────
MODEL_PATH = sys.argv[1] if len(sys.argv) > 1 else find_model()
CAM_ID = int(sys.argv[2]) if len(sys.argv) > 2 else 0
CONF = float(sys.argv[3]) if len(sys.argv) > 3 else 0.4

if MODEL_PATH is None:
    print("❌ 未找到手部模型！")
    print("   请先训练: python train.py")
    print("   或手动指定: python detect.py <模型路径.pt>")
    sys.exit(1)

if not Path(MODEL_PATH).exists():
    print(f"❌ 模型文件不存在: {MODEL_PATH}")
    sys.exit(1)

# ── 颜色配置 ──────────────────────────────────
CLASS_COLORS = [
    (255, 128, 0),  # hand — 橙蓝色 (BGR)
]

# ── 加载模型 ──────────────────────────────────
print(f"📦 手部模型: {MODEL_PATH}")
model = YOLO(MODEL_PATH)
print(f"   类别: {list(model.names.values())}")

# ── 打开摄像头 ────────────────────────────────
print(f"📷 摄像头 {CAM_ID}")
cap = cv2.VideoCapture(CAM_ID)
if not cap.isOpened():
    print(f"❌ 无法打开摄像头 {CAM_ID}")
    sys.exit(1)

cap.set(cv2.CAP_PROP_FRAME_WIDTH, 640)
cap.set(cv2.CAP_PROP_FRAME_HEIGHT, 480)

WINDOW = f"手部检测 | hand | conf>{CONF:.2f} | q=退出 s=截图"
cv2.namedWindow(WINDOW, cv2.WINDOW_NORMAL)
cv2.resizeWindow(WINDOW, 960, 720)

print(f"\n  conf > {CONF:.2f}  |  [q]退出 [s]截图 [↑/↓]调阈值")
print("=" * 60)

# ── 主循环 ────────────────────────────────────
fps_times = []
frame_count = 0

while True:
    ok, frame = cap.read()
    if not ok:
        time.sleep(0.1)
        continue

    frame_count += 1
    t0 = time.time()

    # 推理
    results = model(frame, conf=CONF, verbose=False)
    infer_ms = (time.time() - t0) * 1000

    # ── 绘制检测框 ────────────────────────────
    total_objs = 0
    r = results[0]

    if r.boxes is not None and len(r.boxes) > 0:
        boxes = r.boxes.xyxy.cpu().numpy()
        confs = r.boxes.conf.cpu().numpy()
        clss = r.boxes.cls.cpu().numpy().astype(int)

        for box, conf, cls_id in zip(boxes, confs, clss):
            x1, y1, x2, y2 = map(int, box)
            label = model.names.get(cls_id, f"cls{cls_id}")
            color = CLASS_COLORS[cls_id % len(CLASS_COLORS)]

            # 画框
            cv2.rectangle(frame, (x1, y1), (x2, y2), color, 2)

            # 文字背景 + 文字
            text = f"{label} {conf:.2f}"
            (tw, th), _ = cv2.getTextSize(text, cv2.FONT_HERSHEY_SIMPLEX, 0.5, 2)
            cv2.rectangle(frame, (x1, y1 - th - 6), (x1 + tw + 4, y1), color, -1)
            cv2.putText(frame, text, (x1 + 2, y1 - 4),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 255, 255), 2)
            total_objs += 1

    # ── HUD ────────────────────────────────────
    fps_times.append(time.time())
    fps_times = [t for t in fps_times if t > fps_times[-1] - 1.0]
    fps = len(fps_times)

    cv2.putText(frame,
                f"FPS:{fps}  infer:{infer_ms:.0f}ms  hands:{total_objs}  conf>{CONF:.2f}",
                (8, 22), cv2.FONT_HERSHEY_SIMPLEX, 0.45, (0, 255, 0), 2)

    if total_objs == 0:
        cv2.putText(frame, "no hand detected", (8, 46),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.5, (0, 0, 255), 2)

    cv2.imshow(WINDOW, frame)

    # ── 键盘 ───────────────────────────────────
    key = cv2.waitKey(1) & 0xFF

    if key == ord("q"):
        break
    elif key == ord("s"):
        fname = f"screenshot_{time.strftime('%Y%m%d_%H%M%S')}.jpg"
        cv2.imwrite(fname, frame)
        print(f"📸 {fname}")
    elif key == ord("."):  # ↑ 提高阈值
        CONF = min(0.95, CONF + 0.05)
        cv2.setWindowTitle(WINDOW,
                           f"手部检测 | hand | conf>{CONF:.2f} | q=退出 s=截图")
        print(f"  置信度阈值 → {CONF:.2f}")
    elif key == ord(","):  # ↓ 降低阈值
        CONF = max(0.1, CONF - 0.05)
        cv2.setWindowTitle(WINDOW,
                           f"手部检测 | hand | conf>{CONF:.2f} | q=退出 s=截图")
        print(f"  置信度阈值 → {CONF:.2f}")

cap.release()
cv2.destroyAllWindows()
print(f"\n✅ 结束。共 {frame_count} 帧")

#!/usr/bin/env python3
"""检查 HandDetector ONNX 模型的输入/输出规格"""
import onnxruntime as ort
import numpy as np

model_path = "hand_model/outputs/hand_full_v1/weights/best.onnx"
print(f"Loading: {model_path}")

sess = ort.InferenceSession(model_path, providers=['CPUExecutionProvider'])

print("\n=== Inputs ===")
for inp in sess.get_inputs():
    print(f"  name: {inp.name}")
    print(f"  shape: {inp.shape}")
    print(f"  type: {inp.type}")

print("\n=== Outputs ===")
for out in sess.get_outputs():
    print(f"  name: {out.name}")
    print(f"  shape: {out.shape}")
    print(f"  type: {out.type}")

# 尝试用 1x3x320x320 推理
print("\n=== Test inference 1x3x320x320 ===")
try:
    dummy = np.random.randn(1, 3, 320, 320).astype(np.float32)
    result = sess.run(None, {sess.get_inputs()[0].name: dummy})
    print(f"  Output[0] shape: {result[0].shape}")
    if len(result) > 1:
        print(f"  Output[1] shape: {result[1].shape}")
except Exception as e:
    print(f"  FAILED: {e}")

# 尝试用 1x3x640x640 推理（YOLO 标准输入）
print("\n=== Test inference 1x3x640x640 ===")
try:
    dummy = np.random.randn(1, 3, 640, 640).astype(np.float32)
    result = sess.run(None, {sess.get_inputs()[0].name: dummy})
    print(f"  Output[0] shape: {result[0].shape}")
except Exception as e:
    print(f"  FAILED: {e}")

# 尝试用 1x3x256x256 推理
print("\n=== Test inference 1x3x256x256 ===")
try:
    dummy = np.random.randn(1, 3, 256, 256).astype(np.float32)
    result = sess.run(None, {sess.get_inputs()[0].name: dummy})
    print(f"  Output[0] shape: {result[0].shape}")
except Exception as e:
    print(f"  FAILED: {e}")

#!/usr/bin/env python3
"""检查 ONNX 模型的输入/输出规格"""
import onnxruntime as ort

model_path = "ai-models/fruit-classifier/new_by.onnx"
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

# 尝试用 1x3x112x112 推理
import numpy as np
print("\n=== Test inference 1x3x112x112 ===")
try:
    dummy = np.random.randn(1, 3, 112, 112).astype(np.float32)
    result = sess.run(None, {sess.get_inputs()[0].name: dummy})
    print(f"  Output shape: {result[0].shape}")
    print(f"  Output values: {result[0][0]}")
except Exception as e:
    print(f"  FAILED: {e}")

# 尝试用 1x3x224x224 推理
print("\n=== Test inference 1x3x224x224 ===")
try:
    dummy = np.random.randn(1, 3, 224, 224).astype(np.float32)
    result = sess.run(None, {sess.get_inputs()[0].name: dummy})
    print(f"  Output shape: {result[0].shape}")
    print(f"  Output values: {result[0][0]}")
except Exception as e:
    print(f"  FAILED: {e}")

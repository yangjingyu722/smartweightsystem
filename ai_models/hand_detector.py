"""
手部检测模块
基于 YOLOv8n 的手部检测模型
"""

import numpy as np
import cv2
from pathlib import Path

try:
    import onnxruntime as ort
except ImportError:
    ort = None
    print("[HandDetector] 警告: onnxruntime 未安装，将使用模拟模式")


class HandDetector:
    """手部检测器 - YOLOv8n 单分类 (hand)"""

    # 类别名称
    CLASS_NAMES = {0: "hand"}

    def __init__(self, model_path=None, conf_threshold=0.005, iou_threshold=0.45, input_size=640):
        """
        初始化手部检测器

        Args:
            model_path: ONNX 模型路径，默认查找 hand_model/outputs/hand_full_v1/weights/best.onnx
            conf_threshold: 置信度阈值
            iou_threshold: NMS IoU 阈值
            input_size: 输入尺寸 (降低到 320 加速推理)
        """
        self.conf_threshold = conf_threshold
        self.iou_threshold = iou_threshold
        self.input_size = input_size  # 降低输入尺寸加速推理
        self.session = None
        self.input_name = None
        self.output_names = None
        self.mock_mode = False

        # 默认模型路径
        if model_path is None:
            base_dir = Path(__file__).parent.parent
            model_path = base_dir / "hand_model" / "outputs" / "hand_full_v1" / "weights" / "best.onnx"

        self.model_path = Path(model_path)
        self._load_model()

    def _load_model(self):
        """加载 ONNX 模型"""
        if ort is None:
            print("[HandDetector] onnxruntime 未安装，启用模拟模式")
            self.mock_mode = True
            return

        if not self.model_path.exists():
            print(f"[HandDetector] 模型文件不存在: {self.model_path}，启用模拟模式")
            self.mock_mode = True
            return

        try:
            # 根据平台选择执行提供者
            providers = ['CPUExecutionProvider']
            if ort.get_device() == 'GPU':
                providers.insert(0, 'CUDAExecutionProvider')

            self.session = ort.InferenceSession(
                str(self.model_path),
                providers=providers
            )
            self.input_name = self.session.get_inputs()[0].name
            self.output_names = [o.name for o in self.session.get_outputs()]
            print(f"[HandDetector] 模型加载成功: {self.model_path}")
            print(f"[HandDetector] 输入: {self.session.get_inputs()[0].shape}")
            print(f"[HandDetector] 提供者: {self.session.get_providers()}")
        except Exception as e:
            print(f"[HandDetector] 模型加载失败: {e}，启用模拟模式")
            self.mock_mode = True

    def preprocess(self, image):
        """
        预处理图像

        Args:
            image: BGR 格式的 numpy 数组

        Returns:
            预处理后的张量
        """
        # BGR → RGB
        img = cv2.cvtColor(image, cv2.COLOR_BGR2RGB)

        # 保持宽高比缩放
        h, w = img.shape[:2]
        scale = self.input_size / max(h, w)
        new_w, new_h = int(w * scale), int(h * scale)
        img = cv2.resize(img, (new_w, new_h))

        # 填充到正方形
        pad_w = self.input_size - new_w
        pad_h = self.input_size - new_h
        top, left = pad_h // 2, pad_w // 2
        img = cv2.copyMakeBorder(img, top, pad_h - top, left, pad_w - left,
                                  cv2.BORDER_CONSTANT, value=(114, 114, 114))

        # 归一化 + 转换维度
        img = img.astype(np.float32) / 255.0
        img = img.transpose(2, 0, 1)  # HWC → CHW
        img = np.expand_dims(img, axis=0)  # 添加 batch 维度

        return img, scale, (left, top)

    def postprocess(self, output, scale, pad, orig_shape):
        """
        后处理模型输出

        Args:
            output: 模型输出
            scale: 缩放比例
            pad: 填充偏移 (left, top)
            orig_shape: 原始图像尺寸 (h, w)

        Returns:
            检测结果列表 [{"bbox": [x1,y1,x2,y2], "conf": float, "class": int, "name": str}]
        """
        # YOLOv8 输出格式处理
        predictions = output[0]

        # 处理不同的输出格式
        if len(predictions.shape) == 3:
            # [1, N, 5] 或 [1, 5, N]
            predictions = predictions[0]  # 移除 batch 维度

        # 确保是 [N, 5] 格式
        if predictions.shape[0] == 5 and predictions.shape[1] != 5:
            predictions = predictions.T  # [5, N] -> [N, 5]

        print(f"[HandDetector] 输出形状: {predictions.shape}")

        # 过滤低置信度
        raw_scores = predictions[:, 4].astype(np.float32)

        # 有些导出的 ONNX 已经输出 0~1 概率，重复做 sigmoid 会把 0 拉到 0.5，
        # 导致空白画面也出现大量误检。只有明显超出 0~1 时才按 logits 处理。
        if raw_scores.size == 0:
            return []

        if raw_scores.min() < 0.0 or raw_scores.max() > 1.0:
            scores = 1 / (1 + np.exp(-np.clip(raw_scores, -20, 20)))
        else:
            scores = raw_scores

        print(f"[HandDetector] 原始分数范围: [{raw_scores.min():.4f}, {raw_scores.max():.4f}]")
        print(f"[HandDetector] 最高置信度: {scores.max():.4f}, 阈值: {self.conf_threshold}")

        mask = scores > self.conf_threshold
        predictions = predictions[mask]
        scores = scores[mask]

        if len(predictions) == 0:
            return []

        # 转换边界框格式 (cx, cy, w, h) -> (x1, y1, x2, y2)
        boxes = predictions[:, :4]
        boxes[:, 0] -= boxes[:, 2] / 2  # x1
        boxes[:, 1] -= boxes[:, 3] / 2  # y1
        boxes[:, 2] = boxes[:, 0] + boxes[:, 2]  # x2
        boxes[:, 3] = boxes[:, 1] + boxes[:, 3]  # y2

        # 移除填充偏移
        boxes[:, [0, 2]] -= pad[0]
        boxes[:, [1, 3]] -= pad[1]

        # 缩放回原始尺寸
        boxes /= scale

        # 裁剪到图像范围
        h, w = orig_shape
        boxes[:, [0, 2]] = np.clip(boxes[:, [0, 2]], 0, w)
        boxes[:, [1, 3]] = np.clip(boxes[:, [1, 3]], 0, h)

        # NMS
        indices = cv2.dnn.NMSBoxes(
            boxes.tolist(),
            scores.tolist(),
            self.conf_threshold,
            self.iou_threshold
        )

        results = []
        if len(indices) > 0:
            for i in indices.flatten():
                results.append({
                    "bbox": boxes[i].astype(int).tolist(),
                    "conf": float(scores[i]),
                    "class": 0,
                    "name": "hand"
                })

        return results

    def detect(self, image):
        """
        检测图像中的手部

        Args:
            image: BGR 格式的 numpy 数组

        Returns:
            检测结果列表 [{"bbox": [x1,y1,x2,y2], "conf": float, "class": int, "name": str}]
        """
        if self.mock_mode:
            return self._mock_detect(image)

        orig_shape = image.shape[:2]
        input_tensor, scale, pad = self.preprocess(image)

        # 推理
        outputs = self.session.run(self.output_names, {self.input_name: input_tensor})

        # 调试：打印输出形状
        print(f"[HandDetector] 模型输出形状: {outputs[0].shape}")

        # 后处理
        results = self.postprocess(outputs[0], scale, pad, orig_shape)
        print(f"[HandDetector] 检测到 {len(results)} 个手部")

        return results

    def _mock_detect(self, image):
        """模拟检测（用于测试）"""
        import random
        # 30% 概率检测到手
        if random.random() < 0.3:
            h, w = image.shape[:2]
            x1 = random.randint(0, w // 2)
            y1 = random.randint(0, h // 2)
            x2 = x1 + random.randint(50, 150)
            y2 = y1 + random.randint(50, 150)
            return [{
                "bbox": [x1, y1, min(x2, w), min(y2, h)],
                "conf": 0.75 + random.random() * 0.2,
                "class": 0,
                "name": "hand"
            }]
        return []

    def draw_detections(self, image, detections):
        """
        在图像上绘制检测结果

        Args:
            image: BGR 格式的 numpy 数组
            detections: 检测结果列表

        Returns:
            绘制后的图像
        """
        img = image.copy()

        for det in detections:
            x1, y1, x2, y2 = det["bbox"]
            conf = det["conf"]
            name = det["name"]

            # 红色边框表示手部
            color = (0, 0, 255)
            cv2.rectangle(img, (x1, y1), (x2, y2), color, 2)

            # 标签背景
            label = f"{name}: {conf:.2f}"
            (tw, th), _ = cv2.getTextSize(label, cv2.FONT_HERSHEY_SIMPLEX, 0.6, 1)
            cv2.rectangle(img, (x1, y1 - th - 10), (x1 + tw, y1), color, -1)
            cv2.putText(img, label, (x1, y1 - 5), cv2.FONT_HERSHEY_SIMPLEX,
                        0.6, (255, 255, 255), 1)

        return img


if __name__ == "__main__":
    # 测试
    detector = HandDetector()
    print(f"模拟模式: {detector.mock_mode}")

    # 创建测试图像
    test_img = np.zeros((480, 640, 3), dtype=np.uint8)
    results = detector.detect(test_img)
    print(f"检测结果: {results}")

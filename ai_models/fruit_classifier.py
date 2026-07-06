"""
水果分类模块
轻量级水果分类模型 (apple, banana, orange, pear, purple/grape)
"""

import numpy as np
import cv2
from pathlib import Path

try:
    import onnxruntime as ort
except ImportError:
    ort = None
    print("[FruitClassifier] 警告: onnxruntime 未安装，将使用模拟模式")


class FruitClassifier:
    """水果分类器 - 5 种水果"""

    # 类别名称映射
    CLASS_NAMES = {
        0: "apple",
        1: "banana",
        2: "orange",
        3: "pear",
        4: "purple"
    }

    # 中文名称映射
    CLASS_NAMES_CN = {
        0: "苹果",
        1: "香蕉",
        2: "橙子",
        3: "梨",
        4: "葡萄"
    }

    # 商品ID映射（与数据库 goods 表 id 对应）
    GOODS_IDS = {
        0: 1,   # apple -> 苹果 (id=1)
        1: 2,   # banana -> 香蕉 (id=2)
        2: 3,   # orange -> 橙子 (id=3)
        3: 4,   # pear -> 梨 (id=4)
        4: 5    # purple -> 葡萄 (id=5)
    }

    def __init__(self, model_path=None):
        """
        初始化水果分类器

        Args:
            model_path: ONNX 模型路径，默认查找 ai-models/fruit-classifier/new_by.onnx
        """
        self.input_size = 112  # 模型输入尺寸(原始训练尺寸)
        self.session = None
        self.input_name = None
        self.output_names = None
        self.mock_mode = False

        # 默认模型路径
        if model_path is None:
            base_dir = Path(__file__).parent.parent
            model_path = base_dir / "ai-models" / "fruit-classifier" / "new_by.onnx"

        self.model_path = Path(model_path)
        self._load_model()

    def _load_model(self):
        """加载 ONNX 模型"""
        if ort is None:
            print("[FruitClassifier] onnxruntime 未安装，启用模拟模式")
            self.mock_mode = True
            return

        if not self.model_path.exists():
            print(f"[FruitClassifier] 模型文件不存在: {self.model_path}，启用模拟模式")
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
            print(f"[FruitClassifier] 模型加载成功: {self.model_path}")
            print(f"[FruitClassifier] 输入: {self.session.get_inputs()[0].shape}")
            print(f"[FruitClassifier] 提供者: {self.session.get_providers()}")
        except Exception as e:
            print(f"[FruitClassifier] 模型加载失败: {e}，启用模拟模式")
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

        # 缩放到输入尺寸
        img = cv2.resize(img, (self.input_size, self.input_size))

        # 归一化到 [0, 1]
        img = img.astype(np.float32) / 255.0

        # 标准化 (ImageNet 均值和标准差)
        mean = np.array([0.485, 0.456, 0.406], dtype=np.float32)
        std = np.array([0.229, 0.224, 0.225], dtype=np.float32)
        img = (img - mean) / std

        # HWC → CHW
        img = img.transpose(2, 0, 1)

        # 添加 batch 维度
        img = np.expand_dims(img, axis=0)

        return img

    def classify(self, image):
        """
        分类图像中的水果

        Args:
            image: BGR 格式的 numpy 数组

        Returns:
            分类结果 {"class_id": int, "name": str, "name_cn": str, "confidence": float, "goods_id": int}
        """
        if self.mock_mode:
            return self._mock_classify(image)

        input_tensor = self.preprocess(image)

        # 推理
        outputs = self.session.run(self.output_names, {self.input_name: input_tensor})

        # 处理输出
        logits = outputs[0][0]  # [1, 5] -> [5]

        # Softmax
        exp_logits = np.exp(logits - np.max(logits))
        probs = exp_logits / exp_logits.sum()

        # 获取最高置信度类别
        class_id = int(np.argmax(probs))
        confidence = float(probs[class_id])

        return {
            "class_id": class_id,
            "name": self.CLASS_NAMES.get(class_id, "unknown"),
            "name_cn": self.CLASS_NAMES_CN.get(class_id, "未知"),
            "confidence": confidence,
            "goods_id": self.GOODS_IDS.get(class_id, 0)
        }

    def classify_region(self, image, bbox=None):
        """
        分类图像区域中的水果

        Args:
            image: BGR 格式的 numpy 数组
            bbox: 边界框 [x1, y1, x2, y2]，None 表示整个图像

        Returns:
            分类结果
        """
        if bbox is not None:
            x1, y1, x2, y2 = bbox
            # 确保坐标在图像范围内
            h, w = image.shape[:2]
            x1 = max(0, min(x1, w - 1))
            y1 = max(0, min(y1, h - 1))
            x2 = max(0, min(x2, w - 1))
            y2 = max(0, min(y2, h - 1))

            if x2 <= x1 or y2 <= y1:
                return self._mock_classify(image)

            region = image[y1:y2, x1:x2]
            return self.classify(region)

        return self.classify(image)

    def _mock_classify(self, image):
        """模拟分类（用于测试）"""
        import random

        # 随机选择一个类别
        class_id = random.randint(0, 4)
        confidence = 0.7 + random.random() * 0.25

        return {
            "class_id": class_id,
            "name": self.CLASS_NAMES.get(class_id, "unknown"),
            "name_cn": self.CLASS_NAMES_CN.get(class_id, "未知"),
            "confidence": confidence,
            "goods_id": self.GOODS_IDS.get(class_id, 0)
        }

    def draw_classification(self, image, result, bbox=None):
        """
        在图像上绘制分类结果

        Args:
            image: BGR 格式的 numpy 数组
            result: 分类结果
            bbox: 边界框 [x1, y1, x2, y2]，None 表示整个图像

        Returns:
            绘制后的图像
        """
        img = image.copy()
        h, w = img.shape[:2]

        # 如果没有边界框，创建一个覆盖整个图像的框
        if bbox is None:
            bbox = [10, 10, w - 10, h - 10]

        x1, y1, x2, y2 = bbox
        name = result.get("name_cn", result.get("name", "unknown"))
        conf = result.get("confidence", 0)

        # 绿色边框表示水果
        color = (0, 255, 0)
        cv2.rectangle(img, (x1, y1), (x2, y2), color, 2)

        # 标签背景
        label = f"{name}: {conf:.2f}"
        (tw, th), _ = cv2.getTextSize(label, cv2.FONT_HERSHEY_SIMPLEX, 0.6, 1)
        cv2.rectangle(img, (x1, y1 - th - 10), (x1 + tw, y1), color, -1)
        cv2.putText(img, label, (x1, y1 - 5), cv2.FONT_HERSHEY_SIMPLEX,
                    0.6, (0, 0, 0), 1)

        return img


if __name__ == "__main__":
    # 测试
    classifier = FruitClassifier()
    print(f"模拟模式: {classifier.mock_mode}")

    # 创建测试图像
    test_img = np.zeros((112, 112, 3), dtype=np.uint8)
    result = classifier.classify(test_img)
    print(f"分类结果: {result}")

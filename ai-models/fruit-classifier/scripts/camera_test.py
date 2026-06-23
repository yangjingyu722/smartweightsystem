# 摄像头实时测试水果分类模型
import mindspore
import mindspore.nn as nn
import numpy as np
from PIL import Image, ImageOps
import cv2
import os
import argparse
import sys
import time

# 添加项目根目录到Python路径
sys.path.append(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

# 导入项目配置
from config.config import DATASET_CONFIG, MODEL_CONFIG, EVAL_CONFIG
# 移除quantization模块引用，兼容低版本MindSpore

class Config:
    """配置管理类"""
    def __init__(self):
        # 获取脚本所在目录和项目根目录
        script_dir = os.path.dirname(os.path.abspath(__file__))
        project_root = os.path.dirname(script_dir)
        
        # 默认配置 - 使用最新的全量训练模型
        self.model_path = os.path.join(project_root, "fruit_classifier_lightweight_final.ckpt")
        self.labels = ["apple", "banana", "orange", "pear", "purple"]
        self.img_size = DATASET_CONFIG.get('img_size', 112)
        self.confidence_threshold = EVAL_CONFIG.get('confidence_threshold', 0.3)
        self.debug_mode = False
        self.camera_id = 0
        self.save_path = os.path.join(project_root, "camera_captures")
        # 新增int4相关配置
        self.quant_mode = False  # 是否使用int4量化模式
        self.quant_type = "default"  # 量化类型
        self.use_mindir = False  # 是否使用MindIR模型
        
        # 检查默认模型文件是否存在，如果不存在，尝试其他可能的模型文件
        if not os.path.exists(self.model_path):
            possible_models = [
                # 最新的全量训练模型 - 优先选择
                os.path.join(project_root, "fruit_classifier_lightweight_final.ckpt"),
                os.path.join(project_root, "best_lightweight_model.ckpt"),
                os.path.join(project_root, "fruit_classifier_lightweight.mindir"),
                # 输出目录中的模型
                os.path.join(project_root, "output", "fruit_classifier_lightweight_final.ckpt"),
                os.path.join(project_root, "output", "best_lightweight_model.ckpt"),
                os.path.join(project_root, "output", "fruit_classifier_lightweight.mindir"),
                # 兼容旧模型
                os.path.join(project_root, "best_improved_model.ckpt"),
                os.path.join(project_root, "fruit_classifier_improved.mindir"),
                os.path.join(project_root, "output", "best_improved_model.ckpt"),
                os.path.join(project_root, "output", "fruit_classifier_improved.mindir")
            ]
            
            # 展开通配符路径
            expanded_models = []
            for model_path in possible_models:
                if "*" in model_path:
                    import glob
                    expanded_models.extend(glob.glob(model_path))
                else:
                    expanded_models.append(model_path)
            
            for model_path in expanded_models:
                if os.path.exists(model_path):
                    self.model_path = model_path
                    break
    
    def update_from_args(self, args):
        """从命令行参数更新配置"""
        if args.model_path:
            self.model_path = args.model_path
        if args.labels:
            self.labels = args.labels
        if args.img_size:
            self.img_size = args.img_size
        if args.confidence_threshold:
            self.confidence_threshold = args.confidence_threshold
        if args.debug:
            self.debug_mode = args.debug
        if args.camera_id:
            self.camera_id = args.camera_id
        if args.save_path:
            self.save_path = args.save_path

class ImageProcessor:
    """图像处理类"""
    def __init__(self, img_size, debug_mode=False):
        self.img_size = img_size
        self.debug_mode = debug_mode
    
    def preprocess(self, image):
        """预处理图像"""
        try:
            # 转换为PIL图像
            img = Image.fromarray(cv2.cvtColor(image, cv2.COLOR_BGR2RGB))
            
            # 调试信息
            if self.debug_mode:
                print(f"原始图像大小: {img.size}, 模式: {img.mode}")
            
            # 调整大小
            img = img.resize((self.img_size, self.img_size), Image.Resampling.LANCZOS)
            
            # 转换为numpy数组
            img_array = np.array(img, dtype=np.float32) / 255.0
            
            # 调试信息
            if self.debug_mode:
                print(f"预处理后图像形状: {img_array.shape}, 像素范围: [{img_array.min():.4f}, {img_array.max():.4f}]")
            
            # 转换为CHW格式
            img_array = img_array.transpose(2, 0, 1)
            
            # 添加批次维度
            img_array = np.expand_dims(img_array, axis=0)
            
            # 转换为MindSpore张量
            return mindspore.Tensor(img_array, dtype=mindspore.float32)
        except Exception as e:
            if self.debug_mode:
                print(f"图像处理失败: {e}")
            return None

class ModelPredictor:
    """模型预测类"""
    def __init__(self, config):
        self.config = config
        self.model = self._load_model()
    
    def _load_model(self):
        """加载模型
        
        支持两种模型格式：
        1. .mindir：使用mindspore.load()直接加载
        2. .ckpt：需要先创建模型结构，然后加载权重
        """
        if not os.path.exists(self.config.model_path):
            # 提供更详细的错误信息和解决方案
            error_msg = f"模型文件不存在: {self.config.model_path}\n"
            error_msg += "请确保已成功训练模型，或使用 --model-path 参数指定正确的模型文件路径\n"
            error_msg += "可能的模型文件包括：\n"
            error_msg += "  - best_incremental_banana_lightweight_model.ckpt (最新香蕉增量训练模型)\n"
            error_msg += "  - incremental_simple_banana_purple_lightweight.mindir (香蕉和紫色增量训练模型)\n"
            error_msg += "  - fruit_classifier_lightweight.mindir\n"
            error_msg += "  - best_lightweight_model.ckpt\n"
            error_msg += "  - incremental_pear_lightweight_final.ckpt\n"
            error_msg += "  - best_incremental_pear_lightweight_model.ckpt\n"
            raise FileNotFoundError(error_msg)
        
        try:
            # 获取文件扩展名
            _, ext = os.path.splitext(self.config.model_path)
            
            if ext == '.mindir':
                # 加载.mindir模型
                import mindspore
                graph = mindspore.load(self.config.model_path)
                model = nn.GraphCell(graph)
            else:
                # 处理.ckpt模型文件 - 加载int4模型
                from models import LightweightInt4Net
                from utils.model_utils import create_model
                import mindspore
                
                # 根据文件名选择模型类型
                model_name = 'lightweight'  # 默认轻量级模型
                
                # 增量训练只增强banana识别，保持原有5个输出类别
                num_classes = len(self.config.labels)
                print(f"使用指定的输出类别数: {num_classes}")
                
                # 创建模型
                model = create_model(model_name, num_classes=num_classes)
                
                # 加载模型权重
                param_dict = mindspore.load_checkpoint(self.config.model_path)
                mindspore.load_param_into_net(model, param_dict)
            
            if self.config.debug_mode:
                print(f"模型加载成功: {self.config.model_path}")
                print(f"模型类型: {model_name if 'model_name' in locals() else 'mindir'}")
            return model
        except Exception as e:
            # 提供更详细的错误信息
            error_msg = f"模型加载失败: {e}\n"
            error_msg += f"模型文件路径: {self.config.model_path}\n"
            error_msg += "可能的原因：\n"
            error_msg += "  1. 模型文件损坏\n"
            error_msg += "  2. MindSpore版本不兼容\n"
            error_msg += "  3. 模型格式不正确\n"
            error_msg += "  4. 模型类型与文件名不匹配\n"
            error_msg += "解决方案：\n"
            error_msg += "  - 确保使用正确的模型文件\n"
            error_msg += "  - 尝试使用 --model-path 参数指定完整路径\n"
            error_msg += "  - 检查MindSpore版本是否与训练时一致\n"
            raise RuntimeError(error_msg)
    
    def predict(self, image, preprocessed=False):
        """预测图像"""
        try:
            processor = ImageProcessor(self.config.img_size, self.config.debug_mode)
            
            if not preprocessed:
                input_tensor = processor.preprocess(image)
                if input_tensor is None:
                    return None, 0.0, 0, None
            else:
                input_tensor = image
            
            # 模型预测
            output = self.model(input_tensor)
            
            # 转换为numpy数组
            output_np = output.asnumpy()
            
            # 调试信息
            if self.config.debug_mode:
                print(f"模型输出形状: {output_np.shape}")
                print(f"模型输出: {output_np}")
            
            # 获取所有类别的置信度
            all_confidences = output_np[0]
            
            # 获取预测类别索引和置信度
            pred_idx = np.argmax(output_np, axis=1)[0]
            pred_confidence = all_confidences[pred_idx]
            
            # 获取预测类别名称
            pred_label = self.config.labels[pred_idx]
            
            # 调试信息
            if self.config.debug_mode:
                print(f"预测结果: {pred_label} (索引: {pred_idx}), 置信度: {pred_confidence:.4f}")
                for i, (label, confidence) in enumerate(zip(self.config.labels, all_confidences)):
                    print(f"  {label}: {confidence:.4f}")
            
            return pred_label, pred_confidence, pred_idx, all_confidences
        except Exception as e:
            if self.config.debug_mode:
                print(f"预测失败: {e}")
            return None, 0.0, 0, None

class CameraUI:
    """摄像头UI类"""
    def __init__(self, config, predictor):
        self.config = config
        self.predictor = predictor
        self.cap = None
        self.stats = {
            'total_predictions': 0,
            'correct_predictions': 0,
            'class_stats': {label: {'total': 0, 'correct': 0} for label in config.labels}
        }
    
    def init_camera(self):
        """初始化摄像头"""
        self.cap = cv2.VideoCapture(self.config.camera_id)
        if not self.cap.isOpened():
            raise RuntimeError(f"无法打开摄像头 {self.config.camera_id}")
        if self.config.debug_mode:
            print(f"摄像头 {self.config.camera_id} 已打开")
        return self.cap
    
    def display_results(self, frame, pred_label, pred_confidence, pred_idx, all_confidences):
        """显示预测结果"""
        display_frame = frame.copy()
        
        # 添加置信度和标签
        if pred_confidence >= self.config.confidence_threshold:
            text = f"{pred_label}: {pred_confidence:.2f}"
            color = (0, 255, 0)  # 绿色
        else:
            text = f"Unknown: {pred_confidence:.2f}"
            color = (0, 0, 255)  # 红色
        
        # 绘制背景矩形
        cv2.rectangle(display_frame, (5, 5), (300, 40), (0, 0, 0), -1)
        cv2.putText(display_frame, text, (10, 30), cv2.FONT_HERSHEY_SIMPLEX, 1, color, 2)
        
        # 添加所有类别的置信度（显示前3个最高的）
        sorted_indices = np.argsort(all_confidences)[::-1][:3]  # 获取前3个最高置信度的索引
        for i, idx in enumerate(sorted_indices):
            label = self.config.labels[idx]
            confidence = all_confidences[idx]
            y_pos = 60 + (i + 1) * 30
            text = f"{label}: {confidence:.2f}"
            # 绘制背景矩形
            cv2.rectangle(display_frame, (5, y_pos - 25), (200, y_pos + 5), (0, 0, 0), -1)
            cv2.putText(display_frame, text, (10, y_pos), cv2.FONT_HERSHEY_SIMPLEX, 0.7, (255, 255, 255), 2)
        
        # 添加统计信息
        stats_text = f"Total: {self.stats['total_predictions']}, Correct: {self.stats['correct_predictions']}, Accuracy: {self.stats['correct_predictions']/self.stats['total_predictions']:.2f}%" if self.stats['total_predictions'] > 0 else "Total: 0"
        # 绘制背景矩形
        cv2.rectangle(display_frame, (5, display_frame.shape[0] - 45), (300, display_frame.shape[0] - 15), (0, 0, 0), -1)
        cv2.putText(display_frame, stats_text, (10, display_frame.shape[0] - 30), cv2.FONT_HERSHEY_SIMPLEX, 0.7, (255, 255, 255), 2)
        
        # 添加操作提示
        cv2.rectangle(display_frame, (5, display_frame.shape[0] - 25), (450, display_frame.shape[0] - 5), (0, 0, 0), -1)
        cv2.putText(display_frame, "Press 0-5 to label, s to save, q to quit, c to clear stats", (10, display_frame.shape[0] - 10), cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 255, 255), 1)
        
        return display_frame
    
    def update_stats(self, pred_idx, actual_idx):
        """更新统计信息"""
        actual_label = self.config.labels[actual_idx]
        
        # 更新统计信息
        self.stats['total_predictions'] += 1
        self.stats['class_stats'][actual_label]['total'] += 1
        
        if actual_idx == pred_idx:
            self.stats['correct_predictions'] += 1
            self.stats['class_stats'][actual_label]['correct'] += 1
            if self.config.debug_mode:
                print(f"✅ 预测正确: {self.config.labels[pred_idx]}, 实际: {actual_label}, 置信度: {self.predictor.predict(self.cap.read()[1])[1]:.2f}")
        else:
            if self.config.debug_mode:
                print(f"❌ 预测错误: {self.config.labels[pred_idx]}, 实际: {actual_label}, 置信度: {self.predictor.predict(self.cap.read()[1])[1]:.2f}")
        
        # 显示各类别统计
        if self.config.debug_mode:
            print("类别统计:")
            for label, stats in self.stats['class_stats'].items():
                if stats["total"] > 0:
                    accuracy = stats["correct"] / stats["total"]
                    print(f"  {label}: 总预测数: {stats['total']}, 正确数: {stats['correct']}, 精度: {accuracy:.2f}")
            
            # 显示总体精度
            if self.stats['total_predictions'] > 0:
                overall_accuracy = self.stats['correct_predictions'] / self.stats['total_predictions']
                print(f"总体精度: {overall_accuracy:.2f}")
    
    def save_result(self, frame, pred_label, pred_confidence, pred_idx):
        """保存结果"""
        try:
            os.makedirs(self.config.save_path, exist_ok=True)
            filename = f"{self.config.save_path}/capture_{self.stats['total_predictions']}.jpg"
            cv2.imwrite(filename, frame)
            with open(f"{self.config.save_path}/capture_{self.stats['total_predictions']}_result.txt", "w") as f:
                f.write(f"Prediction: {pred_label}\nConfidence: {pred_confidence:.4f}\nIndex: {pred_idx}\n")
            if self.config.debug_mode:
                print(f"已保存: {filename}")
            return True
        except Exception as e:
            if self.config.debug_mode:
                print(f"保存失败: {e}")
            return False
    
    def run(self):
        """运行摄像头测试"""
        try:
            self.init_camera()
            
            print("水果分类模型摄像头测试")
            print("=" * 50)
            print(f"模型文件: {self.config.model_path}")
            print(f"标签列表: {self.config.labels}")
            print(f"图像大小: {self.config.img_size}")
            print(f"置信度阈值: {self.config.confidence_threshold}")
            print(f"摄像头ID: {self.config.camera_id}")
            print("=" * 50)
            print("按 'q' 退出测试")
            print("按 's' 保存当前帧和预测结果")
            print("按 'c' 清除统计信息")
            print("按 '0-5' 手动标注实际类别")
            print("=" * 50)
            
            while True:
                # 读取帧
                ret, frame = self.cap.read()
                if not ret:
                    print("无法读取帧")
                    break
                
                # 预测图像
                pred_label, pred_confidence, pred_idx, all_confidences = self.predictor.predict(frame)
                if pred_label is None:
                    continue
                
                # 显示结果
                display_frame = self.display_results(frame, pred_label, pred_confidence, pred_idx, all_confidences)
                
                # 显示图像
                cv2.imshow("水果分类测试", display_frame)
                
                # 等待按键
                key = cv2.waitKey(1) & 0xFF
                
                # 退出
                if key == ord('q'):
                    break
                
                # 保存当前帧和预测结果
                elif key == ord('s'):
                    self.save_result(frame, pred_label, pred_confidence, pred_idx)
                
                # 清除统计信息
                elif key == ord('c'):
                    self.stats = {
                        'total_predictions': 0,
                        'correct_predictions': 0,
                        'class_stats': {label: {'total': 0, 'correct': 0} for label in self.config.labels}
                    }
                    if self.config.debug_mode:
                        print("统计信息已清除")
                
                # 手动标注正确结果
                elif key in [ord(str(i)) for i in range(len(self.config.labels))]:
                    actual_idx = int(chr(key))
                    self.update_stats(pred_idx, actual_idx)
        
        except Exception as e:
            print(f"错误: {e}")
            if self.config.debug_mode:
                import traceback
                traceback.print_exc()
        finally:
            # 释放资源
            if self.cap is not None:
                self.cap.release()
            cv2.destroyAllWindows()
            print("测试结束")

def parse_args():
    """解析命令行参数"""
    parser = argparse.ArgumentParser(description='水果分类模型摄像头测试和批量验证')
    
    # 子命令解析
    subparsers = parser.add_subparsers(dest='command', help='命令类型')
    
    # 摄像头测试命令
    camera_parser = subparsers.add_parser('camera', help='摄像头实时测试')
    camera_parser.add_argument('--model_path', type=str, help='模型文件路径')
    camera_parser.add_argument('--labels', type=str, nargs='+', default=["apple", "banana", "orange", "pear", "purple"], help='标签列表')
    camera_parser.add_argument('--img_size', type=int, default=112, help='图像大小')
    camera_parser.add_argument('--confidence_threshold', type=float, help='置信度阈值')
    camera_parser.add_argument('--debug', action='store_true', help='开启调试模式')
    camera_parser.add_argument('--camera_id', type=int, help='摄像头ID')
    camera_parser.add_argument('--save_path', type=str, help='保存路径')
    
    # 批量验证命令
    validate_parser = subparsers.add_parser('validate', help='批量图像验证')
    validate_parser.add_argument('--model_path', type=str, required=True, help='模型文件路径')
    validate_parser.add_argument('--image_dir', type=str, required=True, help='测试图像目录')
    validate_parser.add_argument('--labels', type=str, nargs='+', default=["apple", "banana", "orange", "pear", "purple"], help='标签列表')
    validate_parser.add_argument('--img_size', type=int, default=112, help='图像大小')
    validate_parser.add_argument('--output_file', type=str, default='validation_results.json', help='验证结果保存文件')
    validate_parser.add_argument('--debug', action='store_true', help='开启调试模式')
    
    return parser.parse_args()

def validate_model(args):
    """批量验证模型性能，特别是pear类别的表现"""
    print("=" * 60)
    print("水果分类模型批量验证")
    print("=" * 60)
    
    # 创建配置
    config = Config()
    config.model_path = args.model_path
    config.labels = args.labels
    config.img_size = args.img_size
    config.debug_mode = args.debug
    
    try:
        # 创建预测器
        predictor = ModelPredictor(config)
        
        # 获取图像文件列表
        import glob
        image_extensions = ['.jpg', '.jpeg', '.png', '.bmp']
        image_files = []
        
        # 检查目录结构
        if os.path.isdir(args.image_dir):
            # 支持两种目录结构：
            # 1. 直接包含所有图像文件
            # 2. 按类别组织的子目录
            
            # 检查是否包含子目录
            has_subdirs = any(os.path.isdir(os.path.join(args.image_dir, d)) for d in os.listdir(args.image_dir))
            
            if has_subdirs:
                # 按类别组织的子目录结构
                for label in args.labels:
                    label_dir = os.path.join(args.image_dir, label)
                    if os.path.exists(label_dir):
                        for ext in image_extensions:
                            image_files.extend(glob.glob(os.path.join(label_dir, f"*{ext}")))
            else:
                # 直接包含所有图像文件
                for ext in image_extensions:
                    image_files.extend(glob.glob(os.path.join(args.image_dir, f"*{ext}")))
        
        print(f"模型文件: {config.model_path}")
        print(f"测试图像目录: {args.image_dir}")
        print(f"标签列表: {args.labels}")
        print(f"图像大小: {args.img_size}")
        print(f"找到 {len(image_files)} 个图像文件")
        print("=" * 60)
        
        # 批量验证
        results = []
        total = 0
        correct = 0
        class_correct = {label: 0 for label in args.labels}
        class_total = {label: 0 for label in args.labels}
        
        # 针对pear类别的特殊统计
        pear_correct = 0
        pear_total = 0
        pear_predictions = []
        
        print("开始批量验证...")
        
        for i, img_path in enumerate(image_files):
            print(f"处理图像 {i+1}/{len(image_files)}: {os.path.basename(img_path)}")
            
            # 预处理图像
            from PIL import Image
            try:
                img = Image.open(img_path).convert('RGB')
                img = img.resize((config.img_size, config.img_size))
                img_array = np.array(img, dtype=np.float32) / 255.0
                img_array = img_array.transpose(2, 0, 1)
                img_array = np.expand_dims(img_array, axis=0)
                input_tensor = mindspore.Tensor(img_array, dtype=mindspore.float32)
            except Exception as e:
                print(f"  ❌ 图像预处理失败: {e}")
                continue
            
            # 预测
            try:
                pred_label, pred_confidence, pred_idx, all_confidences = predictor.predict(input_tensor, preprocessed=True)
                if pred_label is None:
                    continue
            except Exception as e:
                print(f"  ❌ 预测失败: {e}")
                continue
            
            # 获取真实标签（从文件名或目录结构中提取）
            true_label = None
            img_name = os.path.basename(img_path)
            img_dir = os.path.dirname(img_path)
            
            # 从目录名提取真实标签
            if has_subdirs:
                true_label = os.path.basename(img_dir)
            else:
                # 从文件名提取真实标签
                for label in args.labels:
                    if label.lower() in img_name.lower():
                        true_label = label
                        break
            
            if true_label is None:
                # 如果无法提取真实标签，跳过统计
                print(f"  ⚠️  无法确定真实标签: {img_name}")
                result = {
                    'image': img_name,
                    'pred_label': pred_label,
                    'pred_confidence': float(pred_confidence),
                    'all_confidences': all_confidences.tolist(),
                    'true_label': None,
                    'correct': None
                }
            else:
                # 统计准确率
                total += 1
                
                # 更新类别统计
                if true_label in class_total:
                    class_total[true_label] += 1
                
                # 检查预测是否正确
                is_correct = (pred_label == true_label)
                if is_correct:
                    correct += 1
                    if true_label in class_correct:
                        class_correct[true_label] += 1
                
                # 针对pear类别的特殊统计
                if true_label == 'pear':
                    pear_total += 1
                    if is_correct:
                        pear_correct += 1
                        pear_predictions.append({
                            'image': img_name,
                            'confidence': float(pred_confidence),
                            'correct': True
                        })
                    else:
                        pear_predictions.append({
                            'image': img_name,
                            'confidence': float(pred_confidence),
                            'correct': False,
                            'predicted_as': pred_label
                        })
                
                result = {
                    'image': img_name,
                    'pred_label': pred_label,
                    'pred_confidence': float(pred_confidence),
                    'all_confidences': all_confidences.tolist(),
                    'true_label': true_label,
                    'correct': is_correct
                }
            
            results.append(result)
            
            if config.debug_mode:
                status = "✅" if result['correct'] else "❌"
                true_info = f"真实: {true_label}" if true_label else "无法确定真实标签"
                print(f"  {status} {pred_label} ({pred_confidence:.4f}) - {true_info}")
        
        # 计算准确率
        overall_accuracy = correct / total if total > 0 else 0.0
        
        # 计算每个类别的准确率
        class_accuracies = {}
        for label in args.labels:
            if class_total[label] > 0:
                class_accuracies[label] = class_correct[label] / class_total[label]
            else:
                class_accuracies[label] = 0.0
        
        # 计算pear类别的准确率
        pear_accuracy = pear_correct / pear_total if pear_total > 0 else 0.0
        
        # 保存结果到文件
        import json
        output_data = {
            'config': {
                'model_path': config.model_path,
                'labels': config.labels,
                'img_size': config.img_size,
                'image_dir': args.image_dir,
                'timestamp': time.strftime("%Y-%m-%d %H:%M:%S")
            },
            'results': results,
            'metrics': {
                'overall_accuracy': overall_accuracy,
                'class_accuracies': class_accuracies,
                'class_total': class_total,
                'class_correct': class_correct,
                'total_images': total,
                'correct_predictions': correct,
                'pear_specific': {
                    'pear_accuracy': pear_accuracy,
                    'pear_total': pear_total,
                    'pear_correct': pear_correct,
                    'pear_predictions': pear_predictions
                }
            }
        }
        
        # 保存结果
        with open(args.output_file, 'w', encoding='utf-8') as f:
            json.dump(output_data, f, ensure_ascii=False, indent=2)
        
        # 输出详细评估结果
        print("\n" + "=" * 60)
        print("验证结果总结")
        print("=" * 60)
        print(f"总图像数: {total}")
        print(f"正确预测: {correct}")
        print(f"总体准确率: {overall_accuracy:.4f} ({correct}/{total})")
        print("\n各类别准确率:")
        for label in args.labels:
            accuracy = class_accuracies[label]
            total_count = class_total[label]
            correct_count = class_correct[label]
            print(f"  {label}: {accuracy:.4f} ({correct_count}/{total_count})")
        
        # 重点显示pear类别的表现
        print("\n" + "=" * 60)
        print("🔍 Pear类别专项评估")
        print("=" * 60)
        print(f"Pear类别准确率: {pear_accuracy:.4f} ({pear_correct}/{pear_total})")
        
        if pear_total > 0:
            print(f"Pear类别样本数: {pear_total}")
            print(f"Pear正确预测数: {pear_correct}")
            
            # 计算pear被误分为其他类别的情况
            pear_misclassified = []
            for result in results:
                if result['true_label'] == 'pear' and not result['correct']:
                    pear_misclassified.append(result)
            
            if pear_misclassified:
                print(f"\nPear被误分类情况 ({len(pear_misclassified)}次):")
                misclass_counts = {}
                for result in pear_misclassified:
                    wrong_label = result['pred_label']
                    misclass_counts[wrong_label] = misclass_counts.get(wrong_label, 0) + 1
                
                for wrong_label, count in misclass_counts.items():
                    print(f"  被误分为{wrong_label}: {count}次")
        
        print(f"\n验证结果已保存到: {args.output_file}")
        print("🎉 批量验证完成!")
        
    except Exception as e:

        print(f"❌ 验证失败: {e}")
        if config.debug_mode:
            import traceback
            traceback.print_exc()
        sys.exit(1)


def main():
    """主函数"""
    # 解析命令行参数
    args = parse_args()
    
    # 检查是否提供了命令
    if args.command is None:
        print("请指定命令类型，使用 --help 查看帮助")
        sys.exit(1)
    
    if args.command == 'camera':
        # 摄像头实时测试
        print("启动摄像头实时测试...")
        config = Config()
        config.update_from_args(args)
        
        try:
            # 创建预测器
            predictor = ModelPredictor(config)
            
            # 创建UI并运行
            ui = CameraUI(config, predictor)
            ui.run()
        except Exception as e:
            print(f"启动失败: {e}")
            sys.exit(1)
    
    elif args.command == 'validate':
        # 批量验证模型
        validate_model(args)
    
    else:
        print(f"未知命令: {args.command}")
        print("可用命令: camera, validate")
        sys.exit(1)

if __name__ == "__main__":
    main()

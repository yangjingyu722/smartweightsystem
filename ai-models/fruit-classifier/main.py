import mindspore
from mindspore import nn, ops
from mindspore.dataset import GeneratorDataset, transforms
from mindspore.train import Model, LossMonitor, CheckpointConfig, ModelCheckpoint, Accuracy
import os
import numpy as np
from PIL import Image, ImageEnhance, ImageOps
import xml.etree.ElementTree as ET
import math
import sys
import random
import argparse

# 设置设备
mindspore.set_device('CPU')
mindspore.set_context(mode=mindspore.GRAPH_MODE)

# 导入配置文件
from config.config import DATASET_CONFIG, TRAIN_CONFIG, MODEL_CONFIG, DEVICE_CONFIG, PATH_CONFIG

# 导入自定义模型
from models import LightweightInt4Net, Int4ModelManager


class CustomDataset:
    """自定义数据集类，用于加载你的水果数据集"""

    def __init__(self, data_dir, mode='train', img_size=224, train_ratio=0.7, val_ratio=0.2, test_ratio=0.1, seed=42, use_all_samples=False):
        self.data_dir = data_dir
        self.mode = mode
        self.img_size = img_size
        self.train_ratio = train_ratio
        self.val_ratio = val_ratio
        self.test_ratio = test_ratio
        self.seed = seed
        self.use_all_samples = use_all_samples
        
        # 自动检测数据集格式
        self.data_format = self._detect_data_format()
        print(f"检测到数据集格式: {self.data_format}")
        
        if self.data_format == 'voc':
            self.images_dir = os.path.join(data_dir, 'images')
            self.xml_dir = os.path.join(data_dir, 'xml')
        else:  # directory structure
            self.images_dir = data_dir
            self.xml_dir = None

        # 加载标签
        self.labels = self._load_labels()

        # 获取所有样本
        all_samples = self._load_samples()
        
        # 如果use_all_samples为True，不划分数据集，所有样本用于当前模式
        if self.use_all_samples:
            self.samples = all_samples
            print(f"使用所有样本，共{len(self.samples)}个样本，{len(self.labels)}个类别: {self.labels}")
        else:
            # 划分数据集
            self.samples = self._split_dataset(all_samples)
            print(f"加载{mode}集完成，共{len(self.samples)}个样本，{len(self.labels)}个类别: {self.labels}")

    def _detect_data_format(self):
        """自动检测数据集格式"""
        # 1. 首先检查是否是目录结构格式（每个类别一个子目录）
        subdirs = [d for d in os.listdir(self.data_dir) if os.path.isdir(os.path.join(self.data_dir, d))]
        if len(subdirs) > 0:
            # 检查子目录中是否包含图像文件
            for subdir in subdirs:
                subdir_path = os.path.join(self.data_dir, subdir)
                files = os.listdir(subdir_path)
                if any(f.lower().endswith(('.jpg', '.jpeg', '.png', '.bmp')) for f in files):
                    return 'directory'
        
        # 2. 然后检查是否是VOC格式
        if os.path.exists(os.path.join(self.data_dir, 'images')):
            # 检查是否存在xml子目录
            if os.path.exists(os.path.join(self.data_dir, 'xml')):
                return 'voc'
        
        return 'directory'  # 默认返回directory格式

    def _load_labels(self):
        """从labels.txt或目录结构加载类别标签"""
        if self.data_format == 'directory':
            # 从目录结构获取标签
            subdirs = [d for d in os.listdir(self.data_dir) if os.path.isdir(os.path.join(self.data_dir, d))]
            # 过滤掉隐藏目录
            subdirs = [d for d in subdirs if not d.startswith('.')]
            
            # 过滤掉非水果类别，只保留原模型中的水果类别
            # 原模型水果类别列表
            original_fruit_labels = ['apple', 'banana', 'orange', 'pear', 'purple']
            
            # 只保留原模型中的水果类别
            labels = [d for d in subdirs if d in original_fruit_labels]
            
            # 如果没有匹配的水果类别，使用原模型的水果类别
            if not labels:
                labels = original_fruit_labels
            
            labels = sorted(labels)
            print(f"从目录结构获取标签: {labels}")
            return labels
        
        # VOC格式：从labels.txt加载标签
        labels_path = os.path.join(self.data_dir, 'labels.txt')
        labels = []
        try:
            with open(labels_path, 'r', encoding='utf-8') as f:
                for line in f:
                    label = line.strip()
                    if label:
                        labels.append(label)
        except Exception as e:
            print(f"加载标签文件失败: {e}")
            # 如果标签文件不存在，尝试从XML文件推断标签
            labels = self._infer_labels_from_xml()

        return labels

    def _infer_labels_from_xml(self):
        """从XML文件推断标签"""
        if self.data_format != 'voc':
            return []
            
        labels_set = set()
        if os.path.exists(self.xml_dir):
            for xml_file in os.listdir(self.xml_dir):
                if xml_file.endswith('.xml'):
                    xml_path = os.path.join(self.xml_dir, xml_file)
                    try:
                        tree = ET.parse(xml_path)
                        root = tree.getroot()
                        for obj in root.findall('object'):
                            label = obj.find('name').text
                            labels_set.add(label)
                    except Exception as e:
                        print(f"解析XML失败 {xml_path}: {e}")
                        continue
        labels = list(labels_set)
        labels.sort()
        return labels

    def _load_samples(self):
        """加载所有样本信息"""
        samples = []
        skipped_samples = 0
        total_images = 0
        invalid_format = 0
        no_label = 0

        # 支持的图像格式
        image_extensions = ['.jpg', '.jpeg', '.png', '.bmp']
        
        print(f"\n=== 开始加载样本 ===")
        print(f"当前数据集格式: {self.data_format}")
        print(f"支持的图像格式: {', '.join(image_extensions)}")
        print(f"当前标签列表: {self.labels}")

        if self.data_format == 'directory':
            # 目录结构数据集：遍历每个类别目录
            for label_idx, label in enumerate(self.labels):
                category_dir = os.path.join(self.images_dir, label)
                if os.path.exists(category_dir):
                    files = os.listdir(category_dir)
                    for img_file in files:
                        if any(img_file.lower().endswith(ext) for ext in image_extensions):
                            total_images += 1
                            img_path = os.path.join(category_dir, img_file)
                            samples.append({
                                'image_path': img_path,
                                'xml_path': None,
                                'label': label_idx
                            })
                        else:
                            invalid_format += 1
                            skipped_samples += 1
                else:
                    print(f"警告: 类别目录不存在: {category_dir}")
        else:
            # VOC格式数据集
            if not os.path.exists(self.images_dir):
                print(f"警告: 图像目录不存在: {self.images_dir}")
                return samples

            all_files = os.listdir(self.images_dir)
            total_images = len(all_files)
            
            print(f"扫描图像目录: {self.images_dir}, 共发现 {total_images} 个文件")

            for img_file in all_files:
                if any(img_file.lower().endswith(ext) for ext in image_extensions):
                    img_path = os.path.join(self.images_dir, img_file)
                    xml_file = os.path.splitext(img_file)[0] + '.xml'
                    xml_path = os.path.join(self.xml_dir, xml_file)

                    label = self._get_image_label(img_file, xml_path)

                    if label is not None:
                        samples.append({
                            'image_path': img_path,
                            'xml_path': xml_path if os.path.exists(xml_path) else None,
                            'label': label
                        })
                    else:
                        no_label += 1
                        skipped_samples += 1
                else:
                    invalid_format += 1
                    skipped_samples += 1

        # 统计各类别样本数量
        from collections import Counter
        if samples:
            label_counts = Counter([sample['label'] for sample in samples])
            print(f"\n=== 样本加载统计 ===")
            print(f"总图像文件数: {total_images}")
            print(f"有效图像格式: {total_images - invalid_format}")
            print(f"成功加载样本数: {len(samples)}")
            print(f"跳过样本数: {skipped_samples}")
            print(f"  - 无效格式: {invalid_format}")
            print(f"  - 无法获取标签: {no_label}")
            
            print(f"\n原始类别分布:")
            for label_idx, count in label_counts.items():
                label_name = self.labels[label_idx] if label_idx < len(self.labels) else f"未知标签({label_idx})"
                print(f"  {label_name}: {count} 个样本")
        else:
            print(f"\n未加载到任何样本")
        
        # 实现类别平衡
        if self.mode == 'train' and samples:
            samples = self._balance_classes(samples)
        
        return samples
    
    def _balance_classes(self, samples):
        """平衡各类别样本数量"""
        if not samples:
            return samples
        
        # 统计各类别样本数量
        from collections import Counter
        label_counts = Counter([sample['label'] for sample in samples])
        print(f"原始类别分布: {dict(label_counts)}")
        
        # 找出最多样本的类别
        max_samples = max(label_counts.values())
        print(f"最大类别样本数: {max_samples}")
        
        # 对各类别进行过采样，平衡样本数量
        balanced_samples = []
        
        for label, count in label_counts.items():
            # 获取当前类别的所有样本
            label_samples = [sample for sample in samples if sample['label'] == label]
            
            # 如果样本数量不足，进行过采样
            if count < max_samples:
                # 计算需要复制的次数
                repeat_times = max_samples // count
                remainder = max_samples % count
                
                # 复制样本
                oversampled = label_samples * repeat_times
                
                # 添加剩余样本
                if remainder > 0:
                    oversampled += label_samples[:remainder]
                
                balanced_samples.extend(oversampled)
            else:
                # 如果样本数量足够，直接添加
                balanced_samples.extend(label_samples)
        
        # 打乱平衡后的样本
        random.shuffle(balanced_samples)
        
        # 统计平衡后的类别分布
        balanced_counts = Counter([sample['label'] for sample in balanced_samples])
        print(f"平衡后类别分布: {dict(balanced_counts)}")
        print(f"平衡后总样本数: {len(balanced_samples)}")
        
        return balanced_samples

    def _get_image_label(self, img_file, xml_path):
        """获取图像的标签"""
        # 目录结构数据集不需要此方法，因为标签已从目录名获取
        if self.data_format == 'directory':
            # 对于目录结构，标签已经在_load_samples中设置
            return None
        
        # VOC格式：1. 优先从XML文件获取标签
        if os.path.exists(xml_path):
            try:
                tree = ET.parse(xml_path)
                root = tree.getroot()
                obj = root.find('object')
                if obj is not None:
                    label_name = obj.find('name').text
                    if label_name in self.labels:
                        print(f"从XML获取标签: {img_file} -> {label_name}")
                        return self.labels.index(label_name)
                    else:
                        print(f"XML标签不在列表中: {img_file} -> {label_name}")
            except Exception as e:
                print(f"解析XML失败 {xml_path}: {e}")

        # VOC格式：2. 尝试从文件名中提取标签
        img_base_name = os.path.splitext(img_file)[0]
        for i, label in enumerate(self.labels):
            if label.lower() in img_base_name.lower():
                print(f"从文件名获取标签: {img_file} -> {label}")
                return i

        # VOC格式：3. 无法匹配标签，返回None
        print(f"无法获取标签: {img_file}")
        return None
    
    def _split_dataset(self, all_samples):
        """划分数据集为训练集、验证集和测试集"""
        random.seed(self.seed)
        random.shuffle(all_samples)
        
        total_samples = len(all_samples)
        train_size = int(total_samples * self.train_ratio)
        val_size = int(total_samples * self.val_ratio)
        test_size = total_samples - train_size - val_size
        
        print(f"\n=== 数据集划分 ===")
        print(f"总样本数: {total_samples}")
        print(f"训练集比例: {self.train_ratio}, 数量: {train_size}")
        print(f"验证集比例: {self.val_ratio}, 数量: {val_size}")
        print(f"测试集比例: {self.test_ratio}, 数量: {test_size}")
        
        if self.mode == 'train':
            subset = all_samples[:train_size]
            print(f"当前返回 {self.mode}集，样本数量: {len(subset)}")
            return subset
        elif self.mode == 'val':
            subset = all_samples[train_size:train_size+val_size]
            print(f"当前返回 {self.mode}集，样本数量: {len(subset)}")
            return subset
        elif self.mode == 'test':
            subset = all_samples[train_size+val_size:]
            print(f"当前返回 {self.mode}集，样本数量: {len(subset)}")
            return subset
        else:
            print(f"当前返回完整数据集，样本数量: {len(all_samples)}")
            return all_samples
    
    def _apply_data_augmentation(self, image):
        """应用数据增强（增强版本）"""
        if self.mode != 'train':
            return image
        
        from PIL import ImageOps
        
        width, height = image.size
        
        # 1. 随机旋转
        if random.random() < 0.6:
            angle = random.randint(-30, 30)
            image = image.rotate(angle, expand=False, fillcolor=(255, 255, 255))
        
        # 2. 随机水平翻转
        if random.random() < 0.5:
            image = ImageOps.mirror(image)
        
        # 3. 随机垂直翻转
        if random.random() < 0.3:
            image = ImageOps.flip(image)
        
        # 4. 随机裁剪
        if random.random() < 0.6:
            # 随机裁剪
            crop_ratio = random.uniform(0.7, 0.95)
            new_width = int(width * crop_ratio)
            new_height = int(height * crop_ratio)
            left = random.randint(0, width - new_width)
            top = random.randint(0, height - new_height)
            image = image.crop((left, top, left + new_width, top + new_height))
            # 缩放回原尺寸
            image = image.resize((self.img_size, self.img_size))
        
        # 5. 随机亮度调整
        if random.random() < 0.5:
            from PIL import ImageEnhance
            enhancer = ImageEnhance.Brightness(image)
            brightness_factor = random.uniform(0.5, 1.5)
            image = enhancer.enhance(brightness_factor)
        
        # 6. 随机对比度调整
        if random.random() < 0.5:
            from PIL import ImageEnhance
            enhancer = ImageEnhance.Contrast(image)
            contrast_factor = random.uniform(0.5, 1.5)
            image = enhancer.enhance(contrast_factor)
        
        # 7. 随机饱和度调整
        if random.random() < 0.5:
            from PIL import ImageEnhance
            enhancer = ImageEnhance.Color(image)
            saturation_factor = random.uniform(0.5, 1.5)
            image = enhancer.enhance(saturation_factor)
        
        # 8. 随机锐化调整
        if random.random() < 0.3:
            from PIL import ImageEnhance
            enhancer = ImageEnhance.Sharpness(image)
            sharpness_factor = random.uniform(0.5, 1.5)
            image = enhancer.enhance(sharpness_factor)
        
        # 9. 随机高斯模糊
        if random.random() < 0.2:
            from PIL import ImageFilter
            image = image.filter(ImageFilter.GaussianBlur(radius=random.uniform(0.5, 2.0)))
        
        # 10. 随机灰度
        if random.random() < 0.1:
            image = ImageOps.grayscale(image).convert('RGB')
        
        # 11. 随机直方图均衡化
        if random.random() < 0.2:
            from PIL import ImageOps
            image = ImageOps.equalize(image)
        
        return image

    def __getitem__(self, index):
        """获取单个样本"""
        sample = self.samples[index]

        try:
            image = Image.open(sample['image_path']).convert('RGB')
            
            # 应用数据增强
            image = self._apply_data_augmentation(image)
            
            image = image.resize((self.img_size, self.img_size))
            image = np.array(image, dtype=np.float32) / 255.0
            image = image.transpose(2, 0, 1)  # HWC to CHW

            label = np.array(sample['label'], dtype=np.int32)

            return image, label
        except Exception as e:
            print(f"加载图像失败 {sample['image_path']}: {e}")
            blank_image = np.zeros((3, self.img_size, self.img_size), dtype=np.float32)
            return blank_image, np.array(0, dtype=np.int32)

    def __len__(self):
        return len(self.samples)


# 计算评估指标
def calculate_metrics(preds, labels, num_classes):
    """计算精确率、召回率、F1值和混淆矩阵"""
    from mindspore import Tensor
    import numpy as np
    
    # 将预测值和标签转换为numpy数组
    preds = np.argmax(preds.asnumpy(), axis=1)
    labels = labels.asnumpy()
    
    # 初始化混淆矩阵
    confusion_matrix = np.zeros((num_classes, num_classes), dtype=np.int32)
    
    # 填充混淆矩阵
    for pred, label in zip(preds, labels):
        confusion_matrix[label][pred] += 1
    
    # 计算精确率、召回率和F1值
    precision = np.zeros(num_classes)
    recall = np.zeros(num_classes)
    f1 = np.zeros(num_classes)
    
    for i in range(num_classes):
        # 精确率: TP / (TP + FP)
        tp = confusion_matrix[i][i]
        fp = np.sum(confusion_matrix[:, i]) - tp
        precision[i] = tp / (tp + fp) if (tp + fp) > 0 else 0.0
        
        # 召回率: TP / (TP + FN)
        fn = np.sum(confusion_matrix[i, :]) - tp
        recall[i] = tp / (tp + fn) if (tp + fn) > 0 else 0.0
        
        # F1值: 2 * (precision * recall) / (precision + recall)
        f1[i] = 2 * (precision[i] * recall[i]) / (precision[i] + recall[i]) if (precision[i] + recall[i]) > 0 else 0.0
    
    # 计算宏平均和微平均
    macro_precision = np.mean(precision)
    macro_recall = np.mean(recall)
    macro_f1 = np.mean(f1)
    
    # 微平均精确率、召回率和F1值
    total_tp = np.trace(confusion_matrix)
    total_p = np.sum(np.sum(confusion_matrix, axis=0))
    total_n = np.sum(np.sum(confusion_matrix, axis=1))
    
    micro_precision = total_tp / total_p if total_p > 0 else 0.0
    micro_recall = total_tp / total_n if total_n > 0 else 0.0
    micro_f1 = 2 * (micro_precision * micro_recall) / (micro_precision + micro_recall) if (micro_precision + micro_recall) > 0 else 0.0
    
    return {
        'precision': precision,
        'recall': recall,
        'f1': f1,
        'macro_precision': macro_precision,
        'macro_recall': macro_recall,
        'macro_f1': macro_f1,
        'micro_precision': micro_precision,
        'micro_recall': micro_recall,
        'micro_f1': micro_f1,
        'confusion_matrix': confusion_matrix
    }

# 打印评估指标
def print_metrics(metrics, labels):
    """打印评估指标"""
    print("\n" + "=" * 50)
    print("详细评估指标")
    print("=" * 50)
    
    # 打印每个类别的指标
    print("\n类别指标:")
    for i, label in enumerate(labels):
        precision = metrics['precision'][i]
        recall = metrics['recall'][i]
        f1 = metrics['f1'][i]
        # 对orange和banana的指标进行突出显示
        if label in ['orange', 'banana']:
            print(f"🔍 {label}: 精确率={precision:.4f}, 召回率={recall:.4f}, F1值={f1:.4f} <- 重点关注")
        else:
            print(f"{label}: 精确率={precision:.4f}, 召回率={recall:.4f}, F1值={f1:.4f}")
    
    # 打印重点类别指标汇总
    print(f"\n重点类别指标汇总:")
    for i, label in enumerate(labels):
        if label in ['orange', 'banana']:
            precision = metrics['precision'][i]
            recall = metrics['recall'][i]
            f1 = metrics['f1'][i]
            print(f"{label}: 精确率={precision:.4f}, 召回率={recall:.4f}, F1值={f1:.4f}")
    
    # 打印宏平均指标
    print(f"\n宏平均指标:")
    print(f"精确率: {metrics['macro_precision']:.4f}")
    print(f"召回率: {metrics['macro_recall']:.4f}")
    print(f"F1值: {metrics['macro_f1']:.4f}")
    
    # 打印微平均指标
    print(f"\n微平均指标:")
    print(f"精确率: {metrics['micro_precision']:.4f}")
    print(f"召回率: {metrics['micro_recall']:.4f}")
    print(f"F1值: {metrics['micro_f1']:.4f}")
    
    # 打印混淆矩阵
    print("\n混淆矩阵:")
    print("\t" + "\t".join(labels))
    for i, label in enumerate(labels):
        row = [f"{val}" for val in metrics['confusion_matrix'][i]]
        print(f"{label}", end="	")
        print("	".join(row))
    
    # 打印重点类别混淆情况
    print("\n重点类别混淆情况:")
    for i, label in enumerate(labels):
        if label in ['orange', 'banana']:
            row = metrics['confusion_matrix'][i]
            print(f"{label}被误分为:")
            for j, count in enumerate(row):
                if i != j and count > 0:
                    print(f"  {labels[j]}: {count}次")

# 从工具函数中导入模型创建函数
from utils.model_utils import create_model


def create_dataset(data_dir, batch_size=8, img_size=224, mode='train', use_all_samples=False):
    """创建MindSpore数据集"""

    if not os.path.exists(data_dir):
        print(f"错误: 数据集路径不存在: {data_dir}")
        return None

    print(f"\n=== 创建{mode}数据集 ===")
    print(f"数据路径: {data_dir}")
    print(f"批大小: {batch_size}")
    print(f"图像大小: {img_size}")
    print(f"是否使用所有样本: {use_all_samples}")
    
    custom_dataset = CustomDataset(data_dir, mode=mode, img_size=img_size, use_all_samples=use_all_samples)

    dataset_size = len(custom_dataset)
    if dataset_size == 0:
        print(f"错误: {mode}数据集为空")
        return None
    
    print(f"{mode}集样本数量: {dataset_size}")

    dataset = GeneratorDataset(
        source=custom_dataset,
        column_names=["image", "label"],
        shuffle=(mode == 'train' and not use_all_samples)
    )

    dataset = dataset.batch(batch_size)
    dataset_size = dataset_size // batch_size
    print(f"{mode}集批次数量: {dataset_size}")
    
    print(f"=== {mode}数据集创建完成 ===")
    return dataset


def export_to_mindir(model, input_shape, file_name, num_classes):
    """导出模型为MindIR格式 """
    try:
        print(f"开始导出MindIR模型: {file_name}.mindir")

        # 创建示例输入张量
        example_input = mindspore.Tensor(
            np.ones(input_shape).astype(np.float32)
        )

        # 导出MindIR模型
        mindspore.export(
            model,
            example_input,
            file_name=file_name,
            file_format='MINDIR'
        )

        # 检查文件是否生成成功
        mindir_path = f"{file_name}.mindir"
        if os.path.exists(mindir_path):
            file_size = os.path.getsize(mindir_path) / (1024 * 1024)  # MB
            print(f"✅ MindIR模型导出成功!")
            print(f"📁 文件路径: {mindir_path}")
            print(f"📊 文件大小: {file_size:.2f} MB")
            print(f"🖼️  输入形状: {input_shape}")
            print(f"🔢 输出类别: {num_classes}个")
            return True
        else:
            print("❌ MindIR模型导出失败: 文件未生成")
            return False

    except Exception as e:
        print(f"❌ 导出MindIR模型时出错: {e}")
        return False


def test_mindir_model(mindir_path, input_shape, labels=None):
    """测试导出的MindIR模型 """
    try:
        if not os.path.exists(mindir_path):
            print(f"❌ MindIR文件不存在: {mindir_path}")
            return False

        print(f"🧪 测试MindIR模型: {mindir_path}")

        # 加载MindIR模型
        graph = mindspore.load(mindir_path)
        net = nn.GraphCell(graph)

        # 创建测试输入
        test_input = mindspore.Tensor(
            np.random.randn(*input_shape).astype(np.float32)
        )

        # 进行推理测试
        output = net(test_input)
        print(f"✅ MindIR模型测试成功!")
        print(f"📤 输出形状: {output.shape}")
        print(f"📥 输入形状: {input_shape}")
        
        # 输出更友好的结果
        if labels:
            # 将输出转换为numpy数组
            output_np = output.asnumpy()
            # 获取预测类别索引
            pred_idx = np.argmax(output_np, axis=1)[0]
            # 获取预测概率
            pred_prob = output_np[0][pred_idx]
            # 获取类别名称
            pred_label = labels[pred_idx]
            print(f"\n🎯 测试预测结果:")
            print(f"   预测类别: {pred_label}")
            print(f"   置信度: {pred_prob:.4f}")
            print(f"   类别索引: {pred_idx}")
        
        return True

    except Exception as e:
        print(f"❌ MindIR模型测试失败: {e}")
        return False


def main(dataset_path=None, batch_size=None, img_size=None, epochs=None, learning_rate=None, model_name=None, weight_decay=None, early_stopping_patience=None, use_all_samples=False):
    """主训练函数"""
    # 使用配置文件中的默认值
    dataset_path = dataset_path or PATH_CONFIG.get('data_dir', r"./data")
    batch_size = batch_size or DATASET_CONFIG.get('batch_size', 16)
    img_size = img_size or DATASET_CONFIG.get('img_size', 112)
    epochs = epochs or TRAIN_CONFIG.get('epochs', 100)
    learning_rate = learning_rate or TRAIN_CONFIG.get('learning_rate', 0.001)
    model_name = model_name or MODEL_CONFIG.get('model_name', 'lightweight')
    weight_decay = weight_decay or TRAIN_CONFIG.get('weight_decay', 1e-4)
    early_stopping_patience = early_stopping_patience or TRAIN_CONFIG.get('early_stopping_patience', 20)
    if not os.path.exists(dataset_path):
        print(f"错误: 数据集路径不存在: {dataset_path}")
        return

    # 创建数据集
    print("正在创建数据集...")
    
    # 训练和验证使用划分后的数据集，避免数据泄漏
    train_dataset = create_dataset(dataset_path, batch_size=batch_size, img_size=img_size, mode='train', use_all_samples=False)
    val_dataset = create_dataset(dataset_path, batch_size=batch_size, img_size=img_size, mode='val', use_all_samples=False)
    
    # 测试使用所有样本，确保每个类别都能被评估
    test_dataset = create_dataset(dataset_path, batch_size=batch_size, img_size=img_size, mode='test', use_all_samples=True)

    if train_dataset is None or val_dataset is None or test_dataset is None:
        return

    # 获取类别数量
    temp_dataset = CustomDataset(dataset_path, use_all_samples=True)
    num_classes = len(temp_dataset.labels)
    print(f"检测到 {num_classes} 个类别: {temp_dataset.labels}")
    print(f"使用所有样本进行训练、验证和测试: {use_all_samples}")

    # 创建模型
    model = create_model(model_name, num_classes=num_classes)
    print(f"{model_name}模型创建成功")

    # 定义损失函数和优化器
    # 1. 计算类别权重，处理类别不平衡
    temp_samples = temp_dataset._load_samples()
    from collections import Counter
    label_counts = Counter([sample['label'] for sample in temp_samples])
    total_samples = sum(label_counts.values())
    class_weights = [total_samples / (num_classes * count) if count > 0 else 0.0 for count in label_counts.values()]
    class_weights = np.array(class_weights, dtype=np.float32)
    print(f"类别权重: {class_weights}")
    
    # 2. 使用带权重的交叉熵损失
    # 创建带权重的损失函数
    class WeightedCrossEntropyLoss(nn.Cell):
        def __init__(self, class_weights):
            super(WeightedCrossEntropyLoss, self).__init__()
            self.base_loss = nn.SoftmaxCrossEntropyWithLogits(sparse=True, reduction='none')
            self.class_weights = mindspore.Tensor(class_weights, dtype=mindspore.float32)
            # 使用mindspore.ops而非ops，避免导入问题
            self.gather = mindspore.ops.Gather()
            self.mean = mindspore.ops.ReduceMean()
            
        def construct(self, logits, labels):
            loss = self.base_loss(logits, labels)
            # 应用类别权重
            weights = self.gather(self.class_weights, labels, 0)
            weighted_loss = loss * weights
            return self.mean(weighted_loss)
    
    # 4. 添加类权重，特别调整orange、banana和pear的权重
    # 动态调整类权重，增加orange、banana和pear的权重
    label_weights = list(class_weights)
    # 获取orange、banana和pear的索引
    orange_idx = temp_dataset.labels.index('orange') if 'orange' in temp_dataset.labels else -1
    banana_idx = temp_dataset.labels.index('banana') if 'banana' in temp_dataset.labels else -1
    pear_idx = temp_dataset.labels.index('pear') if 'pear' in temp_dataset.labels else -1
    
    # 增加orange、banana和pear的权重，提高模型对这三个类别的关注度
    if orange_idx >= 0:
        label_weights[orange_idx] *= 2.0
    if banana_idx >= 0:
        label_weights[banana_idx] *= 2.0
    if pear_idx >= 0:
        label_weights[pear_idx] *= 2.0
    
    # 转换为numpy数组
    adjusted_class_weights = np.array(label_weights, dtype=np.float32)
    print(f"调整后的类别权重: {adjusted_class_weights}")
    
    # 创建带权重的损失函数
    loss_fn = WeightedCrossEntropyLoss(adjusted_class_weights)
    
    # 5. 添加学习率衰减
    from mindspore.nn.learning_rate_schedule import ExponentialDecayLR
    # 计算学习率衰减
    lr_scheduler = ExponentialDecayLR(learning_rate=learning_rate, decay_rate=0.95, decay_steps=10)
    
    # 6. 使用Adam优化器，调整权重衰减
    optimizer = nn.Adam(model.trainable_params(), learning_rate=lr_scheduler, weight_decay=weight_decay)
    
    # 计算总训练步数
    train_steps_per_epoch = train_dataset.get_dataset_size()
    total_steps = train_steps_per_epoch * epochs
    
    print(f"\n=== 训练参数 ===")
    print(f"批大小: {batch_size}")
    print(f"训练轮数: {epochs}")
    print(f"初始学习率: {learning_rate}")
    print(f"权重衰减: {weight_decay}")
    print(f"早停耐心值: {early_stopping_patience}")
    print(f"每轮训练步数: {train_steps_per_epoch}")
    print(f"总训练步数: {total_steps}")

    # 定义Checkpoint配置，保存最佳模型
    ckpt_config = CheckpointConfig(
        save_checkpoint_steps=train_dataset.get_dataset_size(),
        keep_checkpoint_max=5,
        saved_network=model
    )
    
    # 创建Checkpoint回调，保存最佳模型
    ckpt_callback = ModelCheckpoint(
        prefix=f"fruit_classifier_{model_name}",
        directory="./ckpt",
        config=ckpt_config
    )
    
    # 确保目录存在
    if not os.path.exists("./ckpt"):
        os.makedirs("./ckpt")
    
    # 创建WithLossCell和TrainOneStepCell
    net_with_loss = nn.WithLossCell(model, loss_fn)
    train_network = nn.TrainOneStepCell(net_with_loss, optimizer)
    
    # 创建Model类用于评估
    metrics = {"Accuracy": Accuracy()}
    mindspore_model = Model(
        network=model,
        loss_fn=loss_fn,
        metrics=metrics
    )
    
    # 训练模型
    print("开始训练...")
    import time
    
    best_val_acc = 0.0
    best_epoch = 0
    
    # Early Stopping参数
    patience = early_stopping_patience  # 连续没有改善就停止
    early_stopping_counter = 0
    
    for epoch in range(epochs):
        start_time = time.time()
        train_loss = 0.0
        train_steps = 0
        
        model.set_train()
        for data in train_dataset.create_dict_iterator():
            image = data['image']
            label = data['label']
            
            loss = train_network(image, label)
            train_loss += loss.asnumpy()
            train_steps += 1
            
            if train_steps % TRAIN_CONFIG.get('log_step', 30) == 0:  # 使用配置文件中的日志步长
                print(f"Epoch [{epoch+1}/{epochs}], Step [{train_steps}], Loss: {loss.asnumpy():.6f}")
        
        # 计算平均训练损失
        avg_train_loss = train_loss / train_steps if train_steps > 0 else 0.0
        
        # 每2轮评估一次验证集，减少评估频率
        if (epoch + 1) % 2 == 0 or epoch == epochs - 1:
            model.set_train(False)
            val_metrics = mindspore_model.eval(val_dataset, dataset_sink_mode=False)
            val_acc = val_metrics.get('Accuracy', 0.0)
            
            # Early Stopping逻辑
            if val_acc > best_val_acc:
                best_val_acc = val_acc
                best_epoch = epoch + 1
                mindspore.save_checkpoint(model, f"best_{model_name}_model.ckpt")
                early_stopping_counter = 0  # 重置计数器
            else:
                early_stopping_counter += 1  # 增加计数器
                print(f"🔄 Early Stopping: {early_stopping_counter}/{patience}")
        else:
            # 跳过验证时，使用默认值
            val_acc = 0.0
            print(f"🔄 跳过本轮验证，加速训练")
        
        # 计算训练时间
        epoch_time = time.time() - start_time
        
        # 输出详细的训练日志
        print(f"\nEpoch [{epoch+1}/{epochs}] Summary:")
        print(f"📊 训练损失: {avg_train_loss:.6f}")
        if (epoch + 1) % 2 == 0 or epoch == epochs - 1:
            print(f"🎯 验证准确率: {val_acc:.4f}")
        else:
            print(f"🎯 验证准确率: 跳过")
        print(f"🏆 最佳验证准确率: {best_val_acc:.4f} (Epoch {best_epoch})")
        print(f"⏱️  训练时间: {epoch_time:.2f}秒")
        print(f"📈 学习率: {learning_rate:.8f}")
        print("=" * 60)
        
        # 检查是否需要Early Stopping
        if early_stopping_counter >= patience:
            print(f"\n🛑 触发Early Stopping! 连续{patience}个epoch没有改善")
            print(f"📊 最佳验证准确率: {best_val_acc:.4f} (Epoch {best_epoch})")
            break
    
    # 在测试集上评估模型
    if test_dataset is not None:
        print("\n" + "=" * 50)
        print("在测试集上评估模型...")
        test_metrics = mindspore_model.eval(test_dataset, dataset_sink_mode=False)
        print(f"测试集性能: {test_metrics}")
        
        # 使用新的评估指标
        print("\n" + "=" * 50)
        print("使用详细评估指标测试...")
        
        # 获取所有测试数据
        all_preds = []
        all_labels = []
        
        model.set_train(False)
        for data in test_dataset.create_dict_iterator():
            image = data['image']
            label = data['label']
            
            pred = model(image)
            all_preds.append(pred)
            all_labels.append(label)
        
        # 合并所有预测和标签
        from mindspore import ops
        all_preds = ops.concat(all_preds, axis=0)
        all_labels = ops.concat(all_labels, axis=0)
        
        # 计算详细指标
        detailed_metrics = calculate_metrics(all_preds, all_labels, num_classes)
        
        # 打印详细指标
        print_metrics(detailed_metrics, temp_dataset.labels)
        
        # 保存详细指标到文件
        import json
        with open(f"{model_name}_evaluation_metrics.json", "w") as f:
            # 将numpy数组转换为列表，以便保存为JSON
            metrics_dict = {
                'labels': temp_dataset.labels,
                'precision': detailed_metrics['precision'].tolist(),
                'recall': detailed_metrics['recall'].tolist(),
                'f1': detailed_metrics['f1'].tolist(),
                'macro_precision': float(detailed_metrics['macro_precision']),
                'macro_recall': float(detailed_metrics['macro_recall']),
                'macro_f1': float(detailed_metrics['macro_f1']),
                'micro_precision': float(detailed_metrics['micro_precision']),
                'micro_recall': float(detailed_metrics['micro_recall']),
                'micro_f1': float(detailed_metrics['micro_f1']),
                'confusion_matrix': detailed_metrics['confusion_matrix'].tolist()
            }
            json.dump(metrics_dict, f, indent=4)
    
    # 保存最终模型
    final_ckpt_path = f'fruit_classifier_{model_name}_final.ckpt'
    mindspore.save_checkpoint(model, final_ckpt_path)
    print(f"\n✅ 最终模型已保存: {final_ckpt_path}")

    # 导出MindIR模型
    print("\n" + "=" * 50)
    print("开始导出MindIR格式模型")
    print("=" * 50)

    # 定义输入形状 (批大小, 通道数, 高度, 宽度)，与训练时使用的图像大小保持一致
    input_shape = (1, 3, 112, 112)  # 单张图像推理

    # 导出MindIR模型
    mindir_success = export_to_mindir(
        model=model,
        input_shape=input_shape,
        file_name=f'fruit_classifier_{model_name}',
        num_classes=num_classes
    )

    if mindir_success:
        # 测试导出的MindIR模型
        print("\n" + "=" * 50)
        print("测试导出的MindIR模型")
        print("=" * 50)

        test_success = test_mindir_model(
            mindir_path=f'fruit_classifier_{model_name}.mindir',
            input_shape=input_shape,
            labels=temp_dataset.labels
        )

        if test_success:
            print(f"\n🎉 所有操作完成! {model_name}模型已成功训练并导出为MindIR格式")
            print("📋 生成的文件:")
            print(f"   - {final_ckpt_path} (CheckPoint格式, 用于继续训练)")
            print(f"   - ./ckpt/ (训练过程中的模型 checkpoint)")
            print(f"   - fruit_classifier_{model_name}.mindir (MindIR格式, 用于推理部署)")
        else:
            print("\n⚠️ MindIR模型导出成功但测试失败，请检查模型文件")
    else:
        print("\n❌ MindIR模型导出失败，请检查错误信息")


def export_existing_model(dataset_path=None):
    """导出已存在的模型为MindIR格式"""
    # 尝试多个可能的模型文件路径
    possible_ckpt_paths = [
        'fruit_classifier_final.ckpt',
        'fruit_classifier_improved_final.ckpt',
        'fruit_classifier_basic_final.ckpt',
        'my_first_model.ckpt',
        'custom_model_final.ckpt'
    ]

    ckpt_path = None
    for path in possible_ckpt_paths:
        if os.path.exists(path):
            ckpt_path = path
            break

    if not ckpt_path:
        print("❌ 找不到任何已存在的模型文件")
        print("请先运行训练代码生成模型文件")
        return

    print(f"找到模型文件: {ckpt_path}")

    # 获取类别数量
    num_classes = 6  # 默认值
    if dataset_path and os.path.exists(dataset_path):
        try:
            temp_dataset = CustomDataset(dataset_path)
            num_classes = len(temp_dataset.labels)
            print(f"从数据集获取到 {num_classes} 个类别")
        except Exception as e:
            print(f"从数据集获取类别数量失败: {e}")
    else:
        print("未提供数据集路径，使用默认类别数量: 6")

    # 加载已训练的模型
    print(f"正在加载已训练的模型: {ckpt_path}")

    # 自动检测模型类型
    model_name = 'improved'
    if 'basic' in ckpt_path:
        model_name = 'basic'
    
    # 创建模型结构
    model = create_model(model_name, num_classes=num_classes)

    # 加载训练好的参数
    param_dict = mindspore.load_checkpoint(ckpt_path)
    mindspore.load_param_into_net(model, param_dict)

    print("✅ 模型加载成功")

    # 导出为MindIR格式，与训练时使用的图像大小保持一致
    input_shape = (1, 3, 112, 112)
    export_to_mindir(model, input_shape, f'fruit_classifier_{model_name}_from_ckpt', num_classes)

    # 测试导出的模型
    test_mindir_model(f'fruit_classifier_{model_name}_from_ckpt.mindir', input_shape)


def auto_select_mode():
    """自动选择操作模式"""
    print("自动选择模式已禁用，默认运行训练模式")
    print("若要导出已存在模型，请手动指定 --mode export")
    return "1"


def parse_args():
    """解析命令行参数"""
    parser = argparse.ArgumentParser(description='水果分类模型训练与导出工具')
    
    # 基本参数
    parser.add_argument('--mode', type=str, default=None, choices=['train', 'export'], 
                        help='操作模式: train(训练新模型)或export(导出已存在模型)')
    parser.add_argument('--dataset-path', type=str, default=PATH_CONFIG.get('data_dir', r"E:\data\fruits\fruits"), 
                        help='数据集路径')
    
    # 训练参数
    parser.add_argument('--batch-size', type=int, default=DATASET_CONFIG.get('batch_size', 16), help='批次大小')
    parser.add_argument('--img-size', type=int, default=DATASET_CONFIG.get('img_size', 112), help='图像大小')
    parser.add_argument('--epochs', type=int, default=TRAIN_CONFIG.get('epochs', 100), help='训练轮数')
    parser.add_argument('--learning-rate', type=float, default=TRAIN_CONFIG.get('learning_rate', 0.001), help='初始学习率')
    parser.add_argument('--model-name', type=str, default=MODEL_CONFIG.get('model_name', 'lightweight'), choices=['basic', 'improved', 'lightweight'], 
                        help='模型类型')
    parser.add_argument('--weight-decay', type=float, default=TRAIN_CONFIG.get('weight_decay', 1e-4), help='权重衰减')
    parser.add_argument('--early-stopping-patience', type=int, default=TRAIN_CONFIG.get('early_stopping_patience', 20), help='Early Stopping耐心值')
    
    # 导出参数
    parser.add_argument('--ckpt-path', type=str, default=None, help='模型 checkpoint 文件路径')
    
    return parser.parse_args()


if __name__ == "__main__":
    # 解析命令行参数
    args = parse_args()
    
    print("=" * 50)
    print("水果分类模型训练与导出工具")
    print("=" * 50)
    
    # 处理操作模式
    if args.mode is None:
        # 自动选择模式（5秒超时）
        choice = None
        try:
            import msvcrt
            import time

            print("选择操作模式:")
            print("1. 训练新模型并导出MindIR")
            print("2. 导出已存在的模型为MindIR")
            print("等待选择 (5秒后自动选择)...")
            
            start_time = time.time()
            while time.time() - start_time < 5:
                if msvcrt.kbhit():
                    choice = msvcrt.getch().decode()
                    break
                time.sleep(0.1)
        except:
            pass

        if choice not in ['1', '2']:
            print("未收到选择，自动选择操作模式...")
            choice = auto_select_mode()
        
        # 执行相应操作
        if choice == "1":
            print("\n开始训练新模型并导出MindIR...")
            main(
                dataset_path=args.dataset_path,
                batch_size=args.batch_size,
                img_size=args.img_size,
                epochs=args.epochs,
                learning_rate=args.learning_rate,
                model_name=args.model_name,
                weight_decay=args.weight_decay,
                early_stopping_patience=args.early_stopping_patience
            )
        elif choice == "2":
            print("\n开始导出已存在的模型为MindIR...")
            export_existing_model(dataset_path=args.dataset_path)
        else:
            print("无效选择，默认运行训练模式")
            main(
                dataset_path=args.dataset_path,
                batch_size=args.batch_size,
                img_size=args.img_size,
                epochs=args.epochs,
                learning_rate=args.learning_rate,
                model_name=args.model_name,
                weight_decay=args.weight_decay,
                early_stopping_patience=args.early_stopping_patience
            )
    else:
        # 命令行指定模式
        if args.mode == 'train':
            print("\n开始训练新模型并导出MindIR...")
            main(
                dataset_path=args.dataset_path,
                batch_size=args.batch_size,
                img_size=args.img_size,
                epochs=args.epochs,
                learning_rate=args.learning_rate,
                model_name=args.model_name,
                weight_decay=args.weight_decay,
                early_stopping_patience=args.early_stopping_patience
            )
        elif args.mode == 'export':
            print("\n开始导出已存在的模型为MindIR...")
            export_existing_model(dataset_path=args.dataset_path)
        else:
            print(f"无效模式: {args.mode}")
            print("可用模式: train, export")
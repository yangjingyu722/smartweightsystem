# 模型工具函数 - int4量化版本 (全量训练专用)
import mindspore
from mindspore import nn, Tensor
import numpy as np
from models import LightweightInt4Net

def create_model(model_name, num_classes, quant_mode=False):
    """创建不同类型的模型，支持int4量化
    
    Args:
        model_name: 模型名称
        num_classes: 类别数量
        quant_mode: 是否使用int4量化模式（兼容参数）
        
    Returns:
        创建的模型
    """
    if model_name == 'lightweight' or model_name == 'int4':
        # 兼容低版本MindSpore，不使用量化模式
        return LightweightInt4Net(num_classes)
    else:
        print(f"警告: 未知模型名称 '{model_name}'，使用默认int4轻量级模型")
        return LightweightInt4Net(num_classes)

def print_model_summary(model):
    """打印模型摘要
    
    Args:
        model: 模型实例
    """
    print(f"\n=== 模型摘要 ===")
    print(f"模型名称: {type(model).__name__}")
    
    # 打印各层信息和是否可训练
    print("\n各层信息:")
    print(f"{'层名称':<25} {'形状':<20} {'可训练':<10}")
    print("-" * 55)
    
    for name, param in model.parameters_and_names():
        shape = str(list(param.shape))
        trainable = "True" if param.requires_grad else "False"
        print(f"{name:<25} {shape:<20} {trainable:<10}")
    
    # 统计可训练参数数量
    trainable_params = sum(p.numel() for p in model.get_parameters() if p.requires_grad)
    total_params = sum(p.numel() for p in model.get_parameters())
    
    print(f"\n总参数数量: {total_params}")
    print(f"可训练参数数量: {trainable_params}")
    print(f"不可训练参数数量: {total_params - trainable_params}")
    print(f"可训练参数比例: {trainable_params/total_params:.2%}")

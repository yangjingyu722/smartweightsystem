# 配置文件

# 数据集配置
DATASET_CONFIG = {
    'train_ratio': 0.7,
    'val_ratio': 0.2,
    'test_ratio': 0.1,
    'img_size': 112,
    'batch_size': 16,
    'use_all_samples': False
}

# 训练配置
TRAIN_CONFIG = {
    'epochs': 100,
    'learning_rate': 0.001,
    'weight_decay': 1e-4,
    'early_stopping_patience': 20,
    'freeze_backbone': True,
    'mix_ratio': 1.0,
    'log_step': 30  # 日志输出步长
}

# 模型配置
MODEL_CONFIG = {
    'model_name': 'lightweight',  # 'basic', 'improved' or 'lightweight'
    'pretrained_ckpt': None,  # 预训练模型路径
    'num_classes': 5
}

# 设备配置
DEVICE_CONFIG = {
    'device': 'CPU',
    'mode': 'GRAPH_MODE'  # 'PYNATIVE_MODE' or 'GRAPH_MODE'
}

# 路径配置
PATH_CONFIG = {
    'data_dir': './data/fruits',  # 请修改为你的数据集路径
    'old_data_dir': None,
    'ckpt_dir': './ckpt',
    'output_dir': './output'
}

# 评估配置
EVAL_CONFIG = {
    'confidence_threshold': 0.3,
    'save_metrics': True,
    'metrics_file': 'evaluation_metrics.json'
}

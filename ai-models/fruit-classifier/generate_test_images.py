# 生成测试图像的脚本
import os
import numpy as np
from PIL import Image

# 类别列表
categories = ['apple', 'banana', 'orange', 'pear', 'purple', 'strawberry']

# 每个类别生成的图像数量
images_per_category = 20

# 图像大小
img_size = 112

# 为每个类别生成图像
def generate_test_images():
    for category in categories:
        category_dir = os.path.join('data', category)
        os.makedirs(category_dir, exist_ok=True)
        
        print(f"生成 {category} 类别的测试图像...")
        
        for i in range(images_per_category):
            # 生成不同颜色的图像，每个类别有不同的主色调
            if category == 'apple':
                # 红色调
                img = np.zeros((img_size, img_size, 3), dtype=np.uint8)
                img[:, :, 0] = 255  # R
                img[:, :, 1] = np.random.randint(0, 100, size=(img_size, img_size))  # G
                img[:, :, 2] = np.random.randint(0, 100, size=(img_size, img_size))  # B
            elif category == 'banana':
                # 黄色调
                img = np.zeros((img_size, img_size, 3), dtype=np.uint8)
                img[:, :, 0] = 255  # R
                img[:, :, 1] = 255  # G
                img[:, :, 2] = np.random.randint(0, 150, size=(img_size, img_size))  # B
            elif category == 'orange':
                # 橙色调
                img = np.zeros((img_size, img_size, 3), dtype=np.uint8)
                img[:, :, 0] = 255  # R
                img[:, :, 1] = 165  # G
                img[:, :, 2] = np.random.randint(0, 100, size=(img_size, img_size))  # B
            elif category == 'pear':
                # 绿色调
                img = np.zeros((img_size, img_size, 3), dtype=np.uint8)
                img[:, :, 0] = np.random.randint(0, 150, size=(img_size, img_size))  # R
                img[:, :, 1] = 255  # G
                img[:, :, 2] = np.random.randint(0, 100, size=(img_size, img_size))  # B
            elif category == 'purple':
                # 紫色调
                img = np.zeros((img_size, img_size, 3), dtype=np.uint8)
                img[:, :, 0] = 128  # R
                img[:, :, 1] = np.random.randint(0, 100, size=(img_size, img_size))  # G
                img[:, :, 2] = 128  # B
            elif category == 'strawberry':
                # 深红色调
                img = np.zeros((img_size, img_size, 3), dtype=np.uint8)
                img[:, :, 0] = 255  # R
                img[:, :, 1] = np.random.randint(0, 50, size=(img_size, img_size))  # G
                img[:, :, 2] = np.random.randint(0, 50, size=(img_size, img_size))  # B
            
            # 添加一些随机噪点，增加图像多样性
            noise = np.random.randint(0, 30, size=(img_size, img_size, 3), dtype=np.uint8)
            img = (img + noise) % 256
            
            # 确保图像数组是uint8类型
            img = img.astype(np.uint8)
            
            # 创建图像对象
            image = Image.fromarray(img)
            
            # 保存图像
            img_path = os.path.join(category_dir, f"{category}_{i+1}.jpg")
            image.save(img_path)
        
        print(f"已生成 {images_per_category} 张 {category} 测试图像")

if __name__ == "__main__":
    generate_test_images()
    print("\n所有测试图像生成完成！")

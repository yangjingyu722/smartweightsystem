-- ============================================================
-- SmartRetail-AI 智能称重收银系统 数据库初始化脚本
-- 数据库: MySQL 5.7+ / 8.0+
-- 字符集: utf8mb4
-- 适配: 进迭时空 K1 Muse Pi Pro (嵌入式Linux)
-- ============================================================

-- 创建数据库（如不存在）
CREATE DATABASE IF NOT EXISTS intelligent_weight_db
    DEFAULT CHARACTER SET utf8mb4
    DEFAULT COLLATE utf8mb4_unicode_ci;

USE intelligent_weight_db;

-- ============================================================
-- 1. 商品信息表 goods
-- ============================================================
CREATE TABLE IF NOT EXISTS goods (
    id          INT AUTO_INCREMENT PRIMARY KEY COMMENT '商品ID',
    name        VARCHAR(100)    NOT NULL COMMENT '商品名称',
    price       DECIMAL(10,2)   NOT NULL COMMENT '单价(元/kg)',
    category    VARCHAR(50)     DEFAULT '' COMMENT '分类',
    unit        VARCHAR(20)     DEFAULT 'kg' COMMENT '计量单位',
    image_path  VARCHAR(255)    DEFAULT '' COMMENT '商品图片路径',
    barcode     VARCHAR(50)     DEFAULT '' COMMENT '条形码',
    status      TINYINT         DEFAULT 1 COMMENT '状态 1-上架 0-下架',
    created_at  DATETIME        DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
    updated_at  DATETIME        DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '更新时间',
    INDEX idx_name (name),
    INDEX idx_category (category),
    INDEX idx_barcode (barcode)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='商品信息表';

-- ============================================================
-- 2. 交易订单表 orders
-- ============================================================
CREATE TABLE IF NOT EXISTS orders (
    id              INT AUTO_INCREMENT PRIMARY KEY COMMENT '订单ID',
    order_no        VARCHAR(32)     NOT NULL COMMENT '订单编号',
    goods_id        INT             NOT NULL COMMENT '商品ID',
    goods_name      VARCHAR(100)    DEFAULT '' COMMENT '商品名称(冗余)',
    weight          DECIMAL(10,3)   NOT NULL COMMENT '重量(kg)',
    unit_price      DECIMAL(10,2)   NOT NULL COMMENT '单价(元/kg)',
    total_amount    DECIMAL(10,2)   NOT NULL COMMENT '总价(元)',
    checkout_status TINYINT         DEFAULT 0 COMMENT '结算状态 0-未结算 1-已结算 2-已退款',
    payment_method  VARCHAR(20)     DEFAULT 'cash' COMMENT '支付方式',
    operator_id     INT             DEFAULT 0 COMMENT '操作员ID',
    remark          VARCHAR(255)    DEFAULT '' COMMENT '备注',
    created_at      DATETIME        DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
    updated_at      DATETIME        DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '更新时间',
    FOREIGN KEY (goods_id) REFERENCES goods(id),
    INDEX idx_order_no (order_no),
    INDEX idx_goods_id (goods_id),
    INDEX idx_checkout_status (checkout_status),
    INDEX idx_created_at (created_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='交易订单表';

-- ============================================================
-- 3. 异常告警表 alarms
-- ============================================================
CREATE TABLE IF NOT EXISTS alarms (
    id              INT AUTO_INCREMENT PRIMARY KEY COMMENT '告警ID',
    alarm_type      VARCHAR(50)     NOT NULL COMMENT '异常类型: overweight/underweight/hand_cover/foreign_object/rfid_mismatch/multi_modal',
    risk_score      DECIMAL(5,2)    DEFAULT 0.00 COMMENT '风险分数(0~100)',
    weight_data     DECIMAL(10,3)   DEFAULT NULL COMMENT '异常重量值',
    capture_img     VARCHAR(255)    DEFAULT '' COMMENT '抓拍图片路径',
    sensor_data     TEXT            DEFAULT NULL COMMENT '传感器原始数据(JSON)',
    description     VARCHAR(500)    DEFAULT '' COMMENT '异常描述',
    status          TINYINT         DEFAULT 0 COMMENT '处理状态 0-未处理 1-已处理 2-已忽略',
    operator_id     INT             DEFAULT 0 COMMENT '处理操作员ID',
    created_at      DATETIME        DEFAULT CURRENT_TIMESTAMP COMMENT '告警时间',
    updated_at      DATETIME        DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '更新时间',
    INDEX idx_alarm_type (alarm_type),
    INDEX idx_risk_score (risk_score),
    INDEX idx_status (status),
    INDEX idx_created_at (created_at)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='异常告警表';

-- ============================================================
-- 4. 环境监测表 environment
-- ============================================================
CREATE TABLE IF NOT EXISTS environment (
    id          INT AUTO_INCREMENT PRIMARY KEY COMMENT '记录ID',
    temperature DECIMAL(5,2)    DEFAULT NULL COMMENT '温度(℃)',
    humidity    DECIMAL(5,2)    DEFAULT NULL COMMENT '湿度(%RH)',
    device_id   VARCHAR(50)     DEFAULT 'K1_MAIN' COMMENT '设备编号',
    created_at  DATETIME        DEFAULT CURRENT_TIMESTAMP COMMENT '采集时间',
    INDEX idx_created_at (created_at),
    INDEX idx_device_id (device_id)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='环境监测表';

-- ============================================================
-- 5. 操作员表 users
-- ============================================================
CREATE TABLE IF NOT EXISTS users (
    id          INT AUTO_INCREMENT PRIMARY KEY COMMENT '操作员ID',
    username    VARCHAR(50)     NOT NULL COMMENT '用户名',
    password    VARCHAR(128)    NOT NULL COMMENT '密码(SHA256)',
    real_name   VARCHAR(50)     DEFAULT '' COMMENT '真实姓名',
    role        VARCHAR(20)     DEFAULT 'operator' COMMENT '角色: admin/operator',
    phone       VARCHAR(20)     DEFAULT '' COMMENT '手机号',
    status      TINYINT         DEFAULT 1 COMMENT '状态 1-启用 0-禁用',
    last_login  DATETIME        DEFAULT NULL COMMENT '最后登录时间',
    created_at  DATETIME        DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
    updated_at  DATETIME        DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP COMMENT '更新时间',
    UNIQUE INDEX idx_username (username)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='操作员表';

-- ============================================================
-- 初始化测试数据
-- ============================================================

-- 商品测试数据（5条，与 AI 模型 class_id → goods_id 映射一致）
-- 模型识别: 0=apple(苹果) 1=banana(香蕉) 2=orange(橙子) 3=pear(梨) 4=purple(葡萄)
INSERT IGNORE INTO goods (id, name, price, category, unit, image_path, barcode) VALUES
(1, '苹果', 8.50, '水果', 'kg', '/res/images/apple.png', '6901234567001'),
(2, '香蕉', 5.80, '水果', 'kg', '/res/images/banana.png', '6901234567002'),
(3, '橙子', 7.80, '水果', 'kg', '/res/images/orange.png', '6901234567003'),
(4, '梨', 6.50, '水果', 'kg', '/res/images/pear.png', '6901234567004'),
(5, '葡萄', 12.80, '水果', 'kg', '/res/images/grape.png', '6901234567005');

-- 操作员测试数据（1条，默认管理员）
INSERT IGNORE INTO users (id, username, password, real_name, role, phone) VALUES
(1, 'admin', SHA2('admin123', 256), '系统管理员', 'admin', '13800000000');

-- ============================================================
-- 初始化完成
-- ============================================================
SELECT 'SmartRetail-AI 数据库初始化完成' AS status;

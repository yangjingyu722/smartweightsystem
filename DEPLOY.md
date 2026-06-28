# SmartRetail-AI 部署指南

## 1. 编译构建

### 本地开发编译 (Windows/Linux x86_64)
```bash
cd IntelligentWeighingSystem
qmake IntelligentWeighingSystem.pro
make -j$(nproc)
```

### 交叉编译 (进迭时空 K1 Muse Pi Pro RISC-V)
```bash
# 设置交叉编译工具链
export CROSS_COMPILE=riscv64-unknown-linux-gnu-
export QT_HOST_PATH=/opt/qt-host
export QT_SYSROOT=/opt/qt-k1-sysroot

# 使用交叉编译 Kit 的 qmake
${QT_HOST_PATH}/bin/qmake IntelligentWeighingSystem.pro \
    -spec linux-g++ \
    QMAKE_CC=${CROSS_COMPILE}gcc \
    QMAKE_CXX=${CROSS_COMPILE}g++ \
    QMAKE_LINK=${CROSS_COMPILE}g++

make -j$(nproc)
```

## 2. 部署到开发板

### 目录结构
```
/opt/SmartRetail/
├── bin/
│   └── IntelligentWeighingSystem    # 可执行文件
├── logs/
│   └── app.log                      # 运行日志
├── res/
│   ├── images/                      # 商品图片
│   └── icons/                       # 图标资源
└── config/
    └── settings.conf                # 配置文件(可选)
```

### 部署命令
```bash
# 复制到开发板
scp -r IntelligentWeighingSystem root@<K1_IP>:/opt/SmartRetail/bin/

# 或通过 ADB
adb push IntelligentWeighingSystem /opt/SmartRetail/bin/
adb shell chmod +x /opt/SmartRetail/bin/IntelligentWeighingSystem
```

## 3. MySQL 数据库配置

```bash
# 在开发板或服务器上执行
mysql -u root -p < sql/init_db.sql
```

### 环境变量配置
```bash
export SR_DB_HOST="127.0.0.1"
export SR_DB_PORT="3306"
export SR_DB_NAME="intelligent_weight_db"
export SR_DB_USER="root"
export SR_DB_PASS="smartretail123"
export SR_SENSOR_PORT="/dev/ttyUSB0"
export SR_MQTT_HOST="broker-cn.emqx.io"
export SR_MQTT_PORT="1883"
```

## 4. 运行

```bash
export QT_QPA_PLATFORM=linuxfb
export QT_IM_MODULE=qtvirtualkeyboard
/opt/SmartRetail/bin/IntelligentWeighingSystem
```

## 5. Systemd 开机自启

创建服务文件 `/etc/systemd/system/smartretail.service`:
```ini
[Unit]
Description=SmartRetail-AI Intelligent Weighing System
After=network.target mysql.service

[Service]
Type=simple
User=root
Environment=QT_QPA_PLATFORM=linuxfb
Environment=QT_IM_MODULE=qtvirtualkeyboard
Environment=SR_DB_HOST=127.0.0.1
Environment=SR_DB_PORT=3307
Environment=SR_DB_NAME=intelligent_weight_db
Environment=SR_DB_USER=root
Environment=SR_DB_PASS=123456
Environment=SR_SENSOR_PORT=/dev/ttyUSB0
Environment=SR_MQTT_HOST=broker-cn.emqx.io
ExecStart=/opt/SmartRetail/bin/IntelligentWeighingSystem
Restart=always
RestartSec=5

[Install]
WantedBy=multi-user.target
```

启用服务:
```bash
sudo systemctl daemon-reload
sudo systemctl enable smartretail.service
sudo systemctl start smartretail.service

# 查看状态
sudo systemctl status smartretail.service
journalctl -u smartretail -f
```

## 6. 故障排查

| 问题 | 排查命令 |
|------|----------|
| 数据库连接失败 | `mysql -u root -p -h 127.0.0.1 intelligent_weight_db` |
| 串口无法打开 | `ls -la /dev/ttyUSB*`，检查权限 `chmod 666 /dev/ttyUSB0` |
| MQTT连接失败 | `mosquitto_sub -h 127.0.0.1 -t "/store/#"` |
| 界面无显示 | 检查 `QT_QPA_PLATFORM` 环境变量 |
| 日志查看 | `tail -f /opt/SmartRetail/logs/app.log` |

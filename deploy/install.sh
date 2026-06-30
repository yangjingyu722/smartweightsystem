#!/bin/bash
# ============================================================
# SmartRetail-AI 安装部署脚本
# 目标平台: 进迭时空 K1 Muse Pi Pro (RISC-V Linux)
# ============================================================

set -e

INSTALL_DIR="/opt/SmartRetail"
BIN_DIR="${INSTALL_DIR}/bin"
LOG_DIR="${INSTALL_DIR}/logs"
SERVICE_FILE="smartretail.service"
SYSTEMD_DIR="/etc/systemd/system"

echo "========================================"
echo "  SmartRetail-AI 智能收银终端 安装脚本"
echo "========================================"

# 检查是否 root
if [ "$(id -u)" -ne 0 ]; then
    echo "[ERROR] 请使用 root 权限运行: sudo bash install.sh"
    exit 1
fi

# 1. 创建目录
echo "[1/5] 创建安装目录..."
mkdir -p "${BIN_DIR}"
mkdir -p "${LOG_DIR}"
mkdir -p "${INSTALL_DIR}/res"
mkdir -p "${INSTALL_DIR}/sql"
mkdir -p "${INSTALL_DIR}/ai_models"
mkdir -p "${INSTALL_DIR}/ai-models/fruit-classifier"
mkdir -p "${INSTALL_DIR}/hand_model/outputs/hand_full_v1/weights"

# 2. 复制文件
echo "[2/5] 复制程序文件..."
SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
PROJECT_DIR="${SCRIPT_DIR}/.."

if [ -f "${PROJECT_DIR}/release/IntelligentWeighingSystem" ]; then
    cp "${PROJECT_DIR}/release/IntelligentWeighingSystem" "${BIN_DIR}/"
elif [ -f "${PROJECT_DIR}/IntelligentWeighingSystem" ]; then
    cp "${PROJECT_DIR}/IntelligentWeighingSystem" "${BIN_DIR}/"
else
    echo "[WARN] 未找到编译产物，请手动复制可执行文件到 ${BIN_DIR}/"
fi

# 复制 sensor_daemon (串口→TCP 桥接)
if [ -f "${PROJECT_DIR}/Controller/build/sensor_daemon" ]; then
    cp "${PROJECT_DIR}/Controller/build/sensor_daemon" "${BIN_DIR}/"
    chmod +x "${BIN_DIR}/sensor_daemon"
    echo "  已复制 sensor_daemon"
elif [ -f "${PROJECT_DIR}/Controller/sensor_daemon" ]; then
    cp "${PROJECT_DIR}/Controller/sensor_daemon" "${BIN_DIR}/"
    chmod +x "${BIN_DIR}/sensor_daemon"
    echo "  已复制 sensor_daemon"
else
    echo "[WARN] 未找到 sensor_daemon，请先编译: cd Controller && bash build_sensor_daemon.sh"
fi

# 复制资源文件
cp -r "${PROJECT_DIR}/res/"* "${INSTALL_DIR}/res/" 2>/dev/null || true
cp "${PROJECT_DIR}/sql/init_db.sql" "${INSTALL_DIR}/sql/" 2>/dev/null || true

# 复制视觉服务与模型
if [ -f "${PROJECT_DIR}/vision_daemon.py" ]; then
    cp "${PROJECT_DIR}/vision_daemon.py" "${INSTALL_DIR}/"
    echo "  已复制 vision_daemon.py"
else
    echo "[WARN] 未找到 vision_daemon.py"
fi

if [ -d "${PROJECT_DIR}/ai_models" ]; then
    cp -r "${PROJECT_DIR}/ai_models/"* "${INSTALL_DIR}/ai_models/"
    echo "  已复制 ai_models/"
else
    echo "[WARN] 未找到 ai_models/"
fi

if [ -f "${PROJECT_DIR}/ai-models/fruit-classifier/new_by.onnx" ]; then
    cp "${PROJECT_DIR}/ai-models/fruit-classifier/new_by.onnx" \
       "${INSTALL_DIR}/ai-models/fruit-classifier/"
    echo "  已复制水果模型 new_by.onnx"
else
    echo "[WARN] 未找到水果模型 new_by.onnx"
fi

if [ -f "${PROJECT_DIR}/hand_model/outputs/hand_full_v1/weights/best.onnx" ]; then
    cp "${PROJECT_DIR}/hand_model/outputs/hand_full_v1/weights/best.onnx" \
       "${INSTALL_DIR}/hand_model/outputs/hand_full_v1/weights/"
    echo "  已复制手部模型 best.onnx"
else
    echo "[WARN] 未找到手部模型 best.onnx"
fi

# 3. 设置权限
echo "[3/5] 设置文件权限..."
chmod +x "${BIN_DIR}/IntelligentWeighingSystem" 2>/dev/null || true
chmod -R 755 "${INSTALL_DIR}"

# 4. 安装 systemd 服务
echo "[4/5] 安装系统服务..."
cp "${SCRIPT_DIR}/${SERVICE_FILE}" "${SYSTEMD_DIR}/"

# 安装 sensor_daemon 服务
if [ -f "${PROJECT_DIR}/Controller/sensor_daemon.service" ]; then
    cp "${PROJECT_DIR}/Controller/sensor_daemon.service" "${SYSTEMD_DIR}/"
    echo "  已安装 sensor_daemon.service"
fi

systemctl daemon-reload
systemctl enable smartretail.service
systemctl enable sensor_daemon 2>/dev/null || true

# 5. 初始化数据库（可选）
echo "[5/5] 数据库初始化提示..."
echo ""
echo "请确保 MySQL 服务已启动，并执行以下命令初始化数据库:"
echo "  mysql -u root -p < ${INSTALL_DIR}/sql/init_db.sql"
echo ""

echo "========================================"
echo "  安装完成！"
echo "========================================"
echo ""
echo "启动服务:  systemctl start smartretail"
echo "查看日志:  journalctl -u smartretail -f"
echo "停止服务:  systemctl stop smartretail"
echo ""
echo "配置文件:  ${SYSTEMD_DIR}/${SERVICE_FILE}"
echo "安装目录:  ${INSTALL_DIR}"
echo ""

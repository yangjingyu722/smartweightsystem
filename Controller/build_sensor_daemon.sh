#!/bin/bash
# ============================================================
# sensor_daemon 交叉编译与部署脚本
# 目标平台: 进迭时空 K1 Muse Pi Pro (RISC-V Linux)
#
# 使用方法:
#   方式1 (本地编译): 直接在 K1 上运行: bash build_sensor_daemon.sh
#   方式2 (交叉编译): 修改 CROSS_COMPILE 后在 PC 上运行
# ============================================================

set -e

# ========== 配置 ==========
CROSS_COMPILE=""                                    # 交叉编译前缀 (留空=本地编译)
# CROSS_COMPILE="aarch64-linux-gnu-"               # ARM64 交叉编译
# CROSS_COMPILE="riscv64-linux-gnu-"               # RISC-V 交叉编译 (如果使用)

CC="${CROSS_COMPILE}gcc"
SRC_DIR="$(cd "$(dirname "$0")" && pwd)"
SRC_FILE="${SRC_DIR}/sensor_daemon.c"
BUILD_DIR="${SRC_DIR}/build"
BINARY="${BUILD_DIR}/sensor_daemon"

# K1 部署路径
K1_DEPLOY_DIR="/opt/SmartRetail/bin"
K1_SERVICE_DIR="/etc/systemd/system"

# ========== 编译 ==========
echo "========================================"
echo "  sensor_daemon 编译脚本"
echo "========================================"

echo "[1/3] 编译 sensor_daemon..."
mkdir -p "${BUILD_DIR}"

${CC} -O2 -Wall -o "${BINARY}" "${SRC_FILE}" -lpthread

if [ $? -eq 0 ]; then
    echo "  编译成功: ${BINARY}"
    ls -la "${BINARY}"
else
    echo "  编译失败!"
    exit 1
fi

# ========== 部署 ==========
echo ""
echo "[2/3] 部署到 K1..."

# 检测是否在 K1 上运行
if [ -f /proc/cpuinfo ] && grep -q "riscv" /proc/cpuinfo 2>/dev/null; then
    echo "  检测到 K1 本机环境，直接部署"
    sudo mkdir -p "${K1_DEPLOY_DIR}"
    sudo cp "${BINARY}" "${K1_DEPLOY_DIR}/"
    sudo chmod +x "${K1_DEPLOY_DIR}/sensor_daemon"

    echo "[3/3] 安装 systemd 服务..."
    sudo cp "${SRC_DIR}/sensor_daemon.service" "${K1_SERVICE_DIR}/" 2>/dev/null || true
    sudo systemctl daemon-reload 2>/dev/null || true
    sudo systemctl enable sensor_daemon 2>/dev/null || true

    echo ""
    echo "========================================"
    echo "  部署完成!"
    echo "========================================"
    echo ""
    echo "启动服务:  sudo systemctl start sensor_daemon"
    echo "查看日志:  journalctl -u sensor_daemon -f"
    echo "手动运行:  ${K1_DEPLOY_DIR}/sensor_daemon /dev/ttyS4 12345"
    echo ""
    echo "串口设备:  /dev/ttyS4 (UART5，默认，可通过参数修改)"
    echo "TCP 端口:  12345 (SensorComm 默认连接端口)"
    echo ""
else
    echo "  非 K1 环境，请手动复制以下文件到 K1:"
    echo "    ${BINARY} -> K1:/opt/SmartRetail/bin/sensor_daemon"
    echo ""
    echo "  在 K1 上运行:"
    echo "    sudo /opt/SmartRetail/bin/sensor_daemon /dev/ttyS1 12345"
    echo ""
    echo "  或安装为系统服务:"
    echo "    sudo cp ${SRC_DIR}/sensor_daemon.service /etc/systemd/system/"
    echo "    sudo systemctl daemon-reload"
    echo "    sudo systemctl enable --now sensor_daemon"
fi

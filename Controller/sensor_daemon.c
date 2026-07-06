/*
 * sensor_daemon.c - K1 Muse Pi Pro 串口→TCP 桥接守护进程
 *
 * 功能：
 *   1. 从 UART 读取 WS63 发送的 ASCII 称重数据 ("R:xxx W:xx.xxg\r\n")
 *   2. 解析重量值，维护当前状态
 *   3. 通过 TCP 12345 端口提供二进制协议给 SensorComm (Qt 应用)
 *
 * 编译 (K1 交叉编译):
 *   aarch64-linux-gnu-gcc -O2 -o sensor_daemon sensor_daemon.c -lpthread
 *
 * 运行:
 *   ./sensor_daemon /dev/ttyS10 12345
 *
 * 协议 (与 SensorComm.cpp 一致):
 *   帧格式: AA 55 + TYPE(1) + LEN(1) + DATA(N) + CRC16(2)
 *   TYPE=0x01: 重量数据 (4字节 float, 小端)
 *   TYPE=0x02: 环境数据 (温度4字节 + 湿度4字节, float小端)
 *   TYPE=0x10: 去皮命令 (WS63→K1方向)
 *   TYPE=0x11: 校准命令 (WS63→K1方向)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <pthread.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <termios.h>
#include <time.h>
#include <stdatomic.h>

// ======================== 配置 ========================

#define DEFAULT_UART_DEV    "/dev/ttyS10"   // K1 UART 设备 (WS63 连接的串口)
#define DEFAULT_TCP_PORT    12345           // SensorComm 连接端口
#define UART_BAUD_RATE      B115200         // 与 WS63 一致
#define RX_BUF_SIZE         256
#define TX_BUF_SIZE         64
#define MAX_CLIENTS         4               // 最大同时连接数
#define HEARTBEAT_INTERVAL  1               // 环境数据上报间隔(秒)

// 帧协议常量 (与 SensorComm.h 一致)
#define FRAME_HEADER_1      0xAA
#define FRAME_HEADER_2      0x55
#define CMD_WEIGHT_DATA     0x01
#define CMD_ENV_DATA        0x02
#define CMD_TARE            0x10
#define CMD_CALIBRATE       0x11

// ======================== 全局状态 ========================

static atomic_int g_running = 1;
static int g_uart_fd = -1;
static int g_tcp_fd = -1;
static int g_client_fds[MAX_CLIENTS];
static int g_client_count = 0;

// 当前传感器数据
static float g_current_weight = 0.0f;
static float g_current_temp = 25.0f;
static float g_current_humidity = 60.0f;
static pthread_mutex_t g_data_mutex = PTHREAD_MUTEX_INITIALIZER;

// ======================== CRC16 (与 SensorComm 一致) ========================

static uint16_t calculate_crc(const uint8_t *data, int len) {
    uint16_t crc = 0xFFFF;
    for (int i = 0; i < len; i++) {
        crc ^= data[i];
        for (int j = 0; j < 8; j++) {
            if (crc & 0x0001)
                crc = (crc >> 1) ^ 0xA001;
            else
                crc >>= 1;
        }
    }
    return crc;
}

// ======================== 帧构建 ========================

static int build_frame(uint8_t *buf, uint8_t type, const uint8_t *data, uint8_t len) {
    int pos = 0;
    buf[pos++] = FRAME_HEADER_1;
    buf[pos++] = FRAME_HEADER_2;
    buf[pos++] = type;
    buf[pos++] = len;
    if (data && len > 0) {
        memcpy(buf + pos, data, len);
        pos += len;
    }
    // CRC 覆盖 TYPE + LEN + DATA
    uint16_t crc = calculate_crc(buf + 2, 2 + len);
    buf[pos++] = (crc >> 8) & 0xFF;
    buf[pos++] = crc & 0xFF;
    return pos;
}

// ======================== 广播给所有 TCP 客户端 ========================

static void broadcast(const uint8_t *frame, int len) {
    pthread_mutex_lock(&g_data_mutex);
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (g_client_fds[i] > 0) {
            ssize_t sent = write(g_client_fds[i], frame, len);
            if (sent < 0) {
                close(g_client_fds[i]);
                g_client_fds[i] = -1;
                g_client_count--;
            }
        }
    }
    pthread_mutex_unlock(&g_data_mutex);
}

// ======================== 发送重量数据 ========================

static void send_weight_frame(float weight) {
    uint8_t data[4];
    memcpy(data, &weight, 4);  // float 小端

    uint8_t frame[16];
    int len = build_frame(frame, CMD_WEIGHT_DATA, data, 4);
    broadcast(frame, len);
}

// ======================== 发送环境数据 ========================

static void send_env_frame(float temp, float humidity) {
    uint8_t data[8];
    memcpy(data, &temp, 4);
    memcpy(data + 4, &humidity, 4);

    uint8_t frame[20];
    int len = build_frame(frame, CMD_ENV_DATA, data, 8);
    broadcast(frame, len);
}

// ======================== UART 读取线程 ========================

static void *uart_reader_thread(void *arg) {
    (void)arg;
    char rx_buf[RX_BUF_SIZE];
    int rx_pos = 0;

    printf("[sensor_daemon] UART 读取线程启动\n");

    while (g_running) {
        // select 等待串口数据，超时1秒
        fd_set rfds;
        struct timeval tv;
        FD_ZERO(&rfds);
        FD_SET(g_uart_fd, &rfds);
        tv.tv_sec = 1;
        tv.tv_usec = 0;

        int ret = select(g_uart_fd + 1, &rfds, NULL, NULL, &tv);
        if (ret < 0) {
            if (errno == EINTR) continue;
            perror("[sensor_daemon] select error");
            break;
        }
        if (ret == 0) continue; // 超时

        // 读取串口数据
        char tmp[64];
        int n = read(g_uart_fd, tmp, sizeof(tmp));
        if (n <= 0) continue;

        // 拼接到接收缓冲区
        for (int i = 0; i < n; i++) {
            if (rx_pos >= RX_BUF_SIZE - 1) {
                rx_pos = 0; // 缓冲区溢出，重置
            }
            rx_buf[rx_pos++] = tmp[i];

            // 检查是否收到完整行 (以 \n 结尾)
            if (tmp[i] == '\n') {
                rx_buf[rx_pos] = '\0';

                // 去除 \r\n
                while (rx_pos > 0 && (rx_buf[rx_pos-1] == '\r' || rx_buf[rx_pos-1] == '\n')) {
                    rx_buf[--rx_pos] = '\0';
                }

                // 解析 WS63 数据格式: "R:raw W:weight g"
                // 例如: "R:123456 W:5.23g"
                float weight = 0.0f;
                uint32_t raw = 0;

                if (sscanf(rx_buf, "R:%u W:%f", &raw, &weight) == 2) {
                    // 成功解析
                    float weight_kg = weight / 1000.0f; // g -> kg

                    pthread_mutex_lock(&g_data_mutex);
                    g_current_weight = weight_kg;
                    pthread_mutex_unlock(&g_data_mutex);

                    printf("[sensor_daemon] 称重: raw=%u weight=%.2fg (%.3fkg)\n",
                           raw, weight, weight_kg);

                    // 发送重量帧给所有 TCP 客户端
                    send_weight_frame(weight_kg);

                } else if (strstr(rx_buf, "Error")) {
                    printf("[sensor_daemon] WS63 报错: %s\n", rx_buf);
                } else {
                    printf("[sensor_daemon] 未识别数据: %s\n", rx_buf);
                }

                rx_pos = 0; // 重置缓冲区，等待下一行
            }
        }
    }

    printf("[sensor_daemon] UART 读取线程退出\n");
    return NULL;
}

// ======================== UART 写入命令 ========================

static void send_uart_command(uint8_t cmd_type) {
    if (g_uart_fd < 0) return;

    // 构建命令帧: AA 55 + TYPE + LEN(0) + CRC(2)
    uint8_t frame[6];
    int len = build_frame(frame, cmd_type, NULL, 0);
    write(g_uart_fd, frame, len);

    printf("[sensor_daemon] 发送命令到 WS63: type=0x%02X\n", cmd_type);
}

// ======================== TCP 服务线程 ========================

static void *tcp_server_thread(void *arg) {
    int port = *(int *)arg;
    printf("[sensor_daemon] TCP 服务启动, 端口: %d\n", port);

    // 创建 socket
    g_tcp_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (g_tcp_fd < 0) {
        perror("[sensor_daemon] socket");
        return NULL;
    }

    int opt = 1;
    setsockopt(g_tcp_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    if (bind(g_tcp_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("[sensor_daemon] bind");
        close(g_tcp_fd);
        return NULL;
    }

    if (listen(g_tcp_fd, 5) < 0) {
        perror("[sensor_daemon] listen");
        close(g_tcp_fd);
        return NULL;
    }

    printf("[sensor_daemon] TCP 服务就绪，等待 SensorComm 连接...\n");

    while (g_running) {
        fd_set rfds;
        struct timeval tv;
        FD_ZERO(&rfds);
        FD_SET(g_tcp_fd, &rfds);
        tv.tv_sec = 1;
        tv.tv_usec = 0;

        int ret = select(g_tcp_fd + 1, &rfds, NULL, NULL, &tv);
        if (ret <= 0) continue;

        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_fd = accept(g_tcp_fd, (struct sockaddr *)&client_addr, &client_len);

        if (client_fd < 0) {
            perror("[sensor_daemon] accept");
            continue;
        }

        // 检查是否达到最大连接数
        pthread_mutex_lock(&g_data_mutex);
        if (g_client_count >= MAX_CLIENTS) {
            printf("[sensor_daemon] 连接已满，拒绝 %s:%d\n",
                   inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
            close(client_fd);
            pthread_mutex_unlock(&g_data_mutex);
            continue;
        }

        // 添加到客户端列表
        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (g_client_fds[i] <= 0) {
                g_client_fds[i] = client_fd;
                g_client_count++;
                break;
            }
        }
        pthread_mutex_unlock(&g_data_mutex);

        printf("[sensor_daemon] 新连接: %s:%d (当前 %d 个客户端)\n",
               inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port),
               g_client_count);

        // 立即发送当前重量数据
        pthread_mutex_lock(&g_data_mutex);
        float w = g_current_weight;
        pthread_mutex_unlock(&g_data_mutex);
        send_weight_frame(w);
    }

    return NULL;
}

// ======================== 环境数据上报线程 ========================

static void *env_report_thread(void *arg) {
    (void)arg;
    printf("[sensor_daemon] 环境数据上报线程启动\n");

    while (g_running) {
        sleep(HEARTBEAT_INTERVAL);

        // 模拟环境数据 (实际应从传感器读取)
        // K1 板载温度传感器或外部 DHT11/22
        pthread_mutex_lock(&g_data_mutex);
        float temp = g_current_temp;
        float hum = g_current_humidity;
        pthread_mutex_unlock(&g_data_mutex);

        send_env_frame(temp, hum);
    }

    return NULL;
}

// ======================== 信号处理 ========================

static void signal_handler(int sig) {
    (void)sig;
    printf("\n[sensor_daemon] 收到信号 %d，正在退出...\n", sig);
    g_running = 0;
}

// ======================== UART 配置 ========================

static int setup_uart(const char *dev_path) {
    int fd = open(dev_path, O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0) {
        fprintf(stderr, "[sensor_daemon] 无法打开串口 %s: %s\n", dev_path, strerror(errno));
        return -1;
    }

    struct termios tty;
    memset(&tty, 0, sizeof(tty));

    if (tcgetattr(fd, &tty) != 0) {
        perror("[sensor_daemon] tcgetattr");
        close(fd);
        return -1;
    }

    // 设置波特率 115200 (与 WS63 一致)
    cfsetispeed(&tty, UART_BAUD_RATE);
    cfsetospeed(&tty, UART_BAUD_RATE);

    // 8N1: 8数据位, 无校验, 1停止位
    tty.c_cflag &= ~PARENB;
    tty.c_cflag &= ~CSTOPB;
    tty.c_cflag &= ~CSIZE;
    tty.c_cflag |= CS8;

    // 无硬件流控
    tty.c_cflag &= ~CRTSCTS;
    // 启用接收
    tty.c_cflag |= CREAD | CLOCAL;

    // 原始模式
    tty.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);
    tty.c_oflag &= ~OPOST;

    // 读取设置
    tty.c_cc[VMIN] = 0;    // 非阻塞
    tty.c_cc[VTIME] = 1;   // 100ms 超时

    if (tcsetattr(fd, TCSANOW, &tty) != 0) {
        perror("[sensor_daemon] tcsetattr");
        close(fd);
        return -1;
    }

    // 刷新缓冲区
    tcflush(fd, TCIOFLUSH);

    printf("[sensor_daemon] 串口已打开: %s (115200 8N1)\n", dev_path);
    return fd;
}

// ======================== 主函数 ========================

int main(int argc, char *argv[]) {
    const char *uart_dev = (argc > 1) ? argv[1] : DEFAULT_UART_DEV;
    int tcp_port = (argc > 2) ? atoi(argv[2]) : DEFAULT_TCP_PORT;

    printf("============================================\n");
    printf("  SmartRetail-AI sensor_daemon v1.0\n");
    printf("  串口: %s | TCP端口: %d\n", uart_dev, tcp_port);
    printf("============================================\n");

    // 信号处理
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    // 初始化客户端列表
    memset(g_client_fds, -1, sizeof(g_client_fds));

    // 打开串口
    g_uart_fd = setup_uart(uart_dev);
    if (g_uart_fd < 0) {
        fprintf(stderr, "[sensor_daemon] 串口打开失败，尝试继续运行...\n");
        // 不退出，允许无传感器模式
    }

    // 启动 TCP 服务线程
    pthread_t tcp_thread;
    if (pthread_create(&tcp_thread, NULL, tcp_server_thread, &tcp_port) != 0) {
        perror("[sensor_daemon] 创建 TCP 线程失败");
        return 1;
    }

    // 启动环境数据上报线程
    pthread_t env_thread;
    if (pthread_create(&env_thread, NULL, env_report_thread, NULL) != 0) {
        perror("[sensor_daemon] 创建环境线程失败");
    }

    // 主线程：UART 读取
    if (g_uart_fd >= 0) {
        uart_reader_thread(NULL);
    } else {
        // 无串口时，主线程等待退出
        while (g_running) sleep(1);
    }

    // 清理
    printf("[sensor_daemon] 正在清理...\n");
    g_running = 0;

    if (g_uart_fd >= 0) close(g_uart_fd);

    pthread_mutex_lock(&g_data_mutex);
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (g_client_fds[i] > 0) close(g_client_fds[i]);
    }
    pthread_mutex_unlock(&g_data_mutex);

    if (g_tcp_fd >= 0) close(g_tcp_fd);

    pthread_join(tcp_thread, NULL);
    pthread_join(env_thread, NULL);

    printf("[sensor_daemon] 已退出\n");
    return 0;
}

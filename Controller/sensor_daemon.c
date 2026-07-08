/*
 * sensor_daemon.c - K1 Muse Pi Pro 串口→TCP 桥接守护进程
 *
 * 功能：
 *   1. 从 UART (/dev/ttyS10) 读取 WS63 发送的 ASCII 传感器数据
 *      格式: "R:<raw> W:<weight>g D:<distance>mm\r\n"
 *   2. 解析重量值和测距值，维护当前状态
 *   3. 通过 TCP 12345 端口提供二进制协议给 SensorComm (Qt 应用)
 *   4. 转发去皮/校准命令到 WS63
 *   5. 提供详细后端日志（带时间戳）
 *   6. ttyS10 串口连接状态监控 (每5秒打印状态)
 *   7. 串口自动重连 (断开后每3秒重试，支持热插拔)
 *   8. 每帧打印重量和距离数据
 *   9. 详细的 permission denied 错误诊断与解决提示
 *
 * 编译 (K1 本机编译):
 *   gcc -O2 -o sensor_daemon sensor_daemon.c -lpthread
 *
 * 运行:
 *   ./sensor_daemon /dev/ttyS10 12345
 *
 * 串口权限问题 (Permission Denied) 解决:
 *   sudo chmod 666 /dev/ttyS10                    # 临时修复
 *   sudo usermod -aG dialout $USER                # 永久修复 (需重新登录)
 *   echo 'KERNEL=="ttyS10", MODE="0666"' | sudo tee /etc/udev/rules.d/99-ttyS10.rules  # udev 规则
 *
 * 协议 (与 SensorComm.cpp 一致):
 *   帧格式: AA 55 + TYPE(1) + LEN(1) + DATA(N) + CRC16(2)
 *   TYPE=0x01: 重量数据 (4字节 float, 小端, 单位 kg)
 *   TYPE=0x02: 环境数据 (温度4字节 + 湿度4字节, float小端)
 *   TYPE=0x03: 距离数据 (4字节 float, 小端, 单位 mm)
 *   TYPE=0x10: 去皮命令 (K1→WS63方向)
 *   TYPE=0x11: 校准命令 (K1→WS63方向)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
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
#include <sys/stat.h>

// ======================== 配置 ========================

#define DEFAULT_UART_DEV    "/dev/ttyS10"   // K1 UART 设备 (WS63 连接的串口)
#define DEFAULT_TCP_PORT    12345           // SensorComm 连接端口
#define UART_BAUD_RATE      B115200         // 与 WS63 一致
#define RX_BUF_SIZE         256
#define TX_BUF_SIZE         64
#define MAX_CLIENTS         4               // 最大同时连接数
#define HEARTBEAT_INTERVAL  10                // 环境数据上报间隔(秒)，10秒足以满足监控需求

// 帧协议常量 (与 SensorComm.h 一致)
#define FRAME_HEADER_1      0xAA
#define FRAME_HEADER_2      0x55
#define CMD_WEIGHT_DATA     0x01
#define CMD_ENV_DATA        0x02
#define CMD_DISTANCE_DATA   0x03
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
static float g_current_distance = 0.0f;   // 距离 (mm), 0 = 无效
static bool g_distance_valid = false;     // 距离是否有效
static pthread_mutex_t g_data_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_uart_mutex = PTHREAD_MUTEX_INITIALIZER;  // 串口读写互斥

// 统计
static uint32_t g_total_frames = 0;       // 总解析帧数
static uint32_t g_weight_frames = 0;      // 重量帧数
static uint32_t g_distance_frames = 0;    // 距离帧数
static uint32_t g_error_frames = 0;       // 错误帧数

// 串口连接状态
static atomic_bool g_uart_connected = false;  // ttyS10 是否正常连接
static const char *g_uart_dev_path = NULL;    // 串口设备路径(用于自动重连)

// 前向声明
static int setup_uart(const char *dev_path);
static void log_timestamp(void);
static void handle_uart_response_frame(const uint8_t *frame, int len);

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

static void handle_uart_response_frame(const uint8_t *frame, int len) {
    if (len < 6 || frame[0] != FRAME_HEADER_1 || frame[1] != FRAME_HEADER_2) {
        log_timestamp();
        printf("[sensor_daemon] 收到无效 UART 二进制帧，已丢弃\n");
        return;
    }

    uint8_t type = frame[2];
    uint8_t data_len = frame[3];
    int expected_len = 4 + data_len + 2;
    if (expected_len != len) {
        log_timestamp();
        printf("[sensor_daemon] UART 应答帧长度异常: len=%d expected=%d\n", len, expected_len);
        return;
    }

    uint16_t received_crc = ((uint16_t)frame[len - 2] << 8) | frame[len - 1];
    uint16_t calc_crc = calculate_crc(frame + 2, 2 + data_len);
    if (received_crc != calc_crc) {
        log_timestamp();
        printf("[sensor_daemon] UART 应答帧 CRC 错误: recv=0x%04X calc=0x%04X\n",
               received_crc, calc_crc);
        return;
    }

    if (type == CMD_TARE || type == CMD_CALIBRATE) {
        uint8_t status = (data_len >= 1) ? frame[4] : 0xFF;
        log_timestamp();
        printf("[sensor_daemon] 收到 WS63 命令应答: type=0x%02X status=0x%02X (%s)\n",
               type, status, status == 0x00 ? "成功" : "失败");
    } else {
        log_timestamp();
        printf("[sensor_daemon] 收到 WS63 二进制帧: type=0x%02X len=%u\n", type, data_len);
    }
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

// ======================== 日志辅助 ========================

static void log_timestamp(void) {
    time_t now = time(NULL);
    struct tm *tm = localtime(&now);
    printf("[%04d-%02d-%02d %02d:%02d:%02d] ",
           tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday,
           tm->tm_hour, tm->tm_min, tm->tm_sec);
}

// ======================== 广播给所有 TCP 客户端 ========================

// 非阻塞写入，带超时检测（防止慢客户端导致死锁）
// 返回实际写入字节数，-1 表示错误
static int write_all_nonblock(int fd, const uint8_t *data, int len) {
    int total = 0;
    int retries = 0;
    while (total < len) {
        // 使用 select 检查可写性，超时 500ms
        fd_set wfds;
        struct timeval tv;
        FD_ZERO(&wfds);
        FD_SET(fd, &wfds);
        tv.tv_sec = 0;
        tv.tv_usec = 500000;  // 500ms 超时

        int ret = select(fd + 1, NULL, &wfds, NULL, &tv);
        if (ret <= 0) {
            // 超时或错误，放弃写入
            if (ret == 0) return -2;  // 超时标记
            return -1;
        }

        ssize_t n = write(fd, data + total, len - total);
        if (n < 0) {
            if (errno == EINTR) continue;
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                if (++retries > 10) return total;  // 重试次数过多
                continue;
            }
            return -1;
        }
        if (n == 0) return total;
        total += n;
        retries = 0;
    }
    return total;
}

static void broadcast(const uint8_t *frame, int len) {
    // 先复制 fd 列表，在锁外执行写入（防止慢客户端阻塞其他线程）
    int local_fds[MAX_CLIENTS];
    pthread_mutex_lock(&g_data_mutex);
    for (int i = 0; i < MAX_CLIENTS; i++) {
        local_fds[i] = g_client_fds[i];
    }
    pthread_mutex_unlock(&g_data_mutex);

    // 在锁外写入每个客户端
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (local_fds[i] > 0) {
            ssize_t sent = write_all_nonblock(local_fds[i], frame, len);
            if (sent < 0 || sent != len) {
                log_timestamp();
                printf("[sensor_daemon] 客户端写入失败 (fd=%d sent=%d/%d), 断开\n",
                       local_fds[i], (int)sent, len);
                // 重新加锁标记断开
                pthread_mutex_lock(&g_data_mutex);
                // 检查 fd 是否仍然匹配（防止竞态：其他线程可能已修改）
                if (g_client_fds[i] == local_fds[i]) {
                    close(g_client_fds[i]);
                    g_client_fds[i] = -1;
                    if (g_client_count > 0) g_client_count--;
                }
                pthread_mutex_unlock(&g_data_mutex);
            }
        }
    }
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

// ======================== 发送距离数据 ========================

static void send_distance_frame(float distance_mm) {
    uint8_t data[4];
    memcpy(data, &distance_mm, 4);  // float 小端

    uint8_t frame[16];
    int len = build_frame(frame, CMD_DISTANCE_DATA, data, 4);
    broadcast(frame, len);
}

// ======================== 串口设备检查 ========================

// 检查串口设备文件状态，帮助诊断连接问题
static void check_uart_device(const char *dev_path) {
    struct stat st;
    if (stat(dev_path, &st) != 0) {
        log_timestamp();
        printf("[sensor_daemon] 设备检查: %s 不存在 (%s)\n", dev_path, strerror(errno));
        return;
    }

    if (!S_ISCHR(st.st_mode)) {
        log_timestamp();
        printf("[sensor_daemon] 设备检查: %s 不是字符设备\n", dev_path);
        return;
    }

    // 检查读写权限
    if (access(dev_path, R_OK | W_OK) != 0) {
        log_timestamp();
        printf("[sensor_daemon] 设备检查: %s 存在但无读写权限 (权限: %o)\n",
               dev_path, st.st_mode & 0777);
        if (errno == EACCES) {
            printf("[sensor_daemon]   -> 解决方法: sudo usermod -aG dialout $USER (重新登录生效)\n");
            printf("[sensor_daemon]   -> 或临时修复: sudo chmod 666 %s\n", dev_path);
        }
    } else {
        log_timestamp();
        printf("[sensor_daemon] 设备检查: %s 存在且有读写权限 (权限: %o)\n",
               dev_path, st.st_mode & 0777);
    }
}

// ======================== UART 读取线程 ========================

static void *uart_reader_thread(void *arg) {
    (void)arg;
    char rx_buf[RX_BUF_SIZE];
    int rx_pos = 0;
    uint8_t rsp_buf[32];
    int rsp_pos = 0;
    int rsp_expected = 0;
    time_t last_status_print = 0;
    time_t last_reconnect = 0;

    log_timestamp();
    printf("[sensor_daemon] UART 读取线程启动 (含自动重连)\n");

    while (g_running) {
        // ===== 串口未连接时，尝试重连 (每3秒) =====
        if (g_uart_fd < 0) {
            time_t now = time(NULL);
            if (now - last_reconnect >= 3) {
                last_reconnect = now;
                log_timestamp();
                printf("[sensor_daemon] 尝试重新打开串口 %s ...\n", g_uart_dev_path);
                check_uart_device(g_uart_dev_path);
                pthread_mutex_lock(&g_uart_mutex);
                g_uart_fd = setup_uart(g_uart_dev_path);
                pthread_mutex_unlock(&g_uart_mutex);
                if (g_uart_fd >= 0) {
                    atomic_store(&g_uart_connected, true);
                    rx_pos = 0;
                    log_timestamp();
                    printf("[sensor_daemon] 串口重连成功: %s\n", g_uart_dev_path);
                } else {
                    atomic_store(&g_uart_connected, false);
                }
            }
            sleep(1);
            continue;
        }

        // ===== 周期性打印串口连接状态 (每5秒) =====
        {
            time_t now = time(NULL);
            if (now - last_status_print >= 5) {
                last_status_print = now;
                pthread_mutex_lock(&g_data_mutex);
                float w = g_current_weight;
                float d = g_current_distance;
                bool dv = g_distance_valid;
                pthread_mutex_unlock(&g_data_mutex);
                log_timestamp();
                printf("[sensor_daemon] === 串口状态 === %s [%s] | 重量=%.3fkg 距离=%.0fmm(%s) | 统计: 帧=%u 重量=%u 距离=%u 错误=%u 客户端=%d\n",
                       g_uart_dev_path,
                       atomic_load(&g_uart_connected) ? "已连接" : "未连接",
                       w, d, dv ? "有效" : "无效",
                       g_total_frames, g_weight_frames, g_distance_frames,
                       g_error_frames, g_client_count);
            }
        }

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
            log_timestamp();
            perror("[sensor_daemon] select error");
            break;
        }
        if (ret == 0) continue; // 超时

        // 读取串口数据 (加锁防止与 send_uart_command 竞态)
        char tmp[64];
        pthread_mutex_lock(&g_uart_mutex);
        if (g_uart_fd < 0) {
            pthread_mutex_unlock(&g_uart_mutex);
            continue;
        }
        int n = read(g_uart_fd, tmp, sizeof(tmp));
        int read_errno = errno;
        pthread_mutex_unlock(&g_uart_mutex);

        // 串口断开检测
        if (n == 0) {
            log_timestamp();
            printf("[sensor_daemon] 串口读取返回0，设备可能已断开，将尝试重连\n");
            pthread_mutex_lock(&g_uart_mutex);
            if (g_uart_fd >= 0) {
                close(g_uart_fd);
                g_uart_fd = -1;
            }
            pthread_mutex_unlock(&g_uart_mutex);
            atomic_store(&g_uart_connected, false);
            rx_pos = 0;
            continue;
        }
        if (n < 0) {
            if (read_errno == EAGAIN || read_errno == EWOULDBLOCK || read_errno == EINTR)
                continue;
            log_timestamp();
            printf("[sensor_daemon] 串口读取错误: %s，将尝试重连\n", strerror(read_errno));
            pthread_mutex_lock(&g_uart_mutex);
            if (g_uart_fd >= 0) {
                close(g_uart_fd);
                g_uart_fd = -1;
            }
            pthread_mutex_unlock(&g_uart_mutex);
            atomic_store(&g_uart_connected, false);
            rx_pos = 0;
            continue;
        }

        // 拼接到接收缓冲区
        for (int i = 0; i < n; i++) {
            uint8_t byte = (uint8_t)tmp[i];

            // WS63 数据流以 ASCII 文本行为主，但命令应答是 AA 55 开头的二进制帧。
            // 若不在这里过滤，二进制应答会混入文本行，导致后续 R:/W:/D: 解析错位。
            if (rsp_pos > 0 || (rx_pos == 0 && byte == FRAME_HEADER_1)) {
                if (rsp_pos >= (int)sizeof(rsp_buf)) {
                    rsp_pos = 0;
                    rsp_expected = 0;
                }

                rsp_buf[rsp_pos++] = byte;

                if (rsp_pos == 2 && rsp_buf[1] != FRAME_HEADER_2) {
                    log_timestamp();
                    printf("[sensor_daemon] 检测到异常二进制帧头，已丢弃\n");
                    rsp_pos = 0;
                    rsp_expected = 0;
                    continue;
                }

                if (rsp_pos >= 4 && rsp_expected == 0) {
                    rsp_expected = 4 + rsp_buf[3] + 2;
                    if (rsp_expected < 6 || rsp_expected > (int)sizeof(rsp_buf)) {
                        log_timestamp();
                        printf("[sensor_daemon] UART 二进制帧长度非法: %d\n", rsp_expected);
                        rsp_pos = 0;
                        rsp_expected = 0;
                    }
                }

                if (rsp_expected > 0 && rsp_pos >= rsp_expected) {
                    handle_uart_response_frame(rsp_buf, rsp_expected);
                    rsp_pos = 0;
                    rsp_expected = 0;
                }
                continue;
            }

            if (rx_pos >= RX_BUF_SIZE - 1) {
                log_timestamp();
                printf("[sensor_daemon] 警告: 接收缓冲区溢出，重置 (数据可能丢失)\n");
                rx_pos = 0;
            }
            rx_buf[rx_pos++] = (char)byte;

            // 检查是否收到完整行 (以 \n 结尾)
            if (tmp[i] == '\n') {
                rx_buf[rx_pos] = '\0';

                // 去除 \r\n
                while (rx_pos > 0 && (rx_buf[rx_pos-1] == '\r' || rx_buf[rx_pos-1] == '\n')) {
                    rx_buf[--rx_pos] = '\0';
                }

                // 跳过空行 (WS63 可能发送额外的 \r\n)
                if (rx_pos == 0) {
                    continue;
                }

                g_total_frames++;

                // 解析 WS63 数据格式 (两种版本):
                //   新版: "R:<raw> W:<weight>kg D:<dist>mm"   (重量单位 kg)
                //   旧版: "R:<raw> W:<weight>g D:<dist>mm"    (重量单位 g)
                // 或:   "R:<raw> W:<weight>kg D:ERR"
                // 或:   "R:ERR W:ERR D:<dist>mm" (HX711 故障但有距离)
                float weight_val = 0.0f;
                float weight_kg = 0.0f;
                uint32_t raw = 0;
                uint32_t distance_mm = 0;
                char d_str[16] = {0};

                // 先检查 HX711 故障格式 "R:ERR W:ERR D:xxx"
                if (strncmp(rx_buf, "R:ERR", 5) == 0) {
                    g_error_frames++;
                    if (g_total_frames % 10 == 1) {
                        log_timestamp();
                        printf("[sensor_daemon] HX711 故障: %s\n", rx_buf);
                    }
                    // 尝试从 "R:ERR W:ERR D:350mm" 中提取距离
                    char *d_pos = strstr(rx_buf, "D:");
                    if (d_pos) {
                        char *endptr;
                        unsigned long d_val = strtoul(d_pos + 2, &endptr, 10);
                        if (endptr != d_pos + 2 && (strncmp(endptr, "mm", 2) == 0 || *endptr == '\0')) {
                            distance_mm = (uint32_t)d_val;
                            g_distance_frames++;
                            pthread_mutex_lock(&g_data_mutex);
                            g_current_distance = (float)distance_mm;
                            g_distance_valid = true;
                            pthread_mutex_unlock(&g_data_mutex);
                            send_distance_frame((float)distance_mm);

                            if (g_total_frames % 10 == 1) {
                                log_timestamp();
                                printf("[sensor_daemon] HX711 故障但距离有效: D=%umm\n", distance_mm);
                            }
                        }
                    }
                } else {
                    // 尝试解析正常格式
                    // 先尝试新版 kg 格式: "R:<raw> W:<weight>kg D:<dist>"
                    int parsed = sscanf(rx_buf, "R:%u W:%fkg D:%15s", &raw, &weight_val, d_str);
                    bool weight_is_kg = true;

                    if (parsed < 2) {
                        // 再尝试旧版 g 格式: "R:<raw> W:<weight>g D:<dist>"
                        parsed = sscanf(rx_buf, "R:%u W:%fg D:%15s", &raw, &weight_val, d_str);
                        weight_is_kg = false;
                    }

                if (parsed >= 2) {
                    // 成功解析重量
                    if (raw == 0 || strstr(rx_buf, "R:ERR") || strstr(rx_buf, "W:ERR")) {
                        // HX711 传感器故障，不发送重量帧
                        g_error_frames++;
                        if (g_total_frames % 10 == 1) {
                            log_timestamp();
                            printf("[sensor_daemon] HX711 故障: %s\n", rx_buf);
                        }
                    } else {
                        // 统一转换为 kg
                        if (weight_is_kg) {
                            weight_kg = weight_val;
                        } else {
                            weight_kg = weight_val / 1000.0f; // g -> kg
                        }
                        g_weight_frames++;

                    pthread_mutex_lock(&g_data_mutex);
                    g_current_weight = weight_kg;
                    pthread_mutex_unlock(&g_data_mutex);

                    // 解析距离
                    bool dist_ok = false;
                    if (parsed == 3 && strncmp(d_str, "ERR", 3) != 0) {
                        // 尝试从 D: 字段解析数字 (去掉末尾的 'mm')
                        char *endptr;
                        unsigned long d_val = strtoul(d_str, &endptr, 10);
                        if (endptr != d_str && (strncmp(endptr, "mm", 2) == 0 || *endptr == '\0')) {
                            distance_mm = (uint32_t)d_val;
                            dist_ok = true;
                            g_distance_frames++;

                            pthread_mutex_lock(&g_data_mutex);
                            g_current_distance = (float)distance_mm;
                            g_distance_valid = true;
                            pthread_mutex_unlock(&g_data_mutex);
                        }
                    } else if (parsed == 3 && strncmp(d_str, "ERR", 3) == 0) {
                        // 距离读取错误
                        pthread_mutex_lock(&g_data_mutex);
                        g_distance_valid = false;
                        pthread_mutex_unlock(&g_data_mutex);
                    }

                    // 打印每帧重量和距离数据
                    {
                        log_timestamp();
                        if (dist_ok) {
                            printf("[sensor_daemon] 数据: raw=%u weight=%.3fkg distance=%umm\n",
                                   raw, weight_kg, distance_mm);
                        } else {
                            printf("[sensor_daemon] 数据: raw=%u weight=%.3fkg distance=N/A\n",
                                   raw, weight_kg);
                        }
                    }

                    // 发送重量帧给所有 TCP 客户端
                    send_weight_frame(weight_kg);

                    // 如果距离有效，发送距离帧
                    if (dist_ok) {
                        send_distance_frame((float)distance_mm);
                    }
                    } // end else (HX711 正常)

                } else if (strstr(rx_buf, "Error")) {
                    g_error_frames++;
                    log_timestamp();
                    printf("[sensor_daemon] WS63 报错: %s\n", rx_buf);
                } else if (strstr(rx_buf, "[SYS]") || strstr(rx_buf, "[STATS]") || strstr(rx_buf, "[CMD]")) {
                    // 系统状态消息，打印日志但不转发
                    log_timestamp();
                    printf("[sensor_daemon] WS63 状态: %s\n", rx_buf);
                } else {
                    log_timestamp();
                    printf("[sensor_daemon] 未识别数据: %s\n", rx_buf);
                }
                } // end else (非 R:ERR 格式)

                // 每 100 帧输出统计
                if (g_total_frames % 100 == 0) {
                    log_timestamp();
                    printf("[sensor_daemon] 统计: 总帧=%u 重量=%u 距离=%u 错误=%u 客户端=%d\n",
                           g_total_frames, g_weight_frames, g_distance_frames,
                           g_error_frames, g_client_count);
                }

                rx_pos = 0; // 重置缓冲区，等待下一行
            }
        }
    }

    log_timestamp();
    printf("[sensor_daemon] UART 读取线程退出\n");
    return NULL;
}

// ======================== UART 写入命令 ========================

static void send_uart_command(uint8_t cmd_type) {
    // 加锁防止与 uart_reader_thread 的 read 竞态
    pthread_mutex_lock(&g_uart_mutex);
    if (g_uart_fd < 0) {
        pthread_mutex_unlock(&g_uart_mutex);
        log_timestamp();
        printf("[sensor_daemon] 串口未连接，无法发送命令: type=0x%02X\n", cmd_type);
        return;
    }

    // 构建命令帧: AA 55 + TYPE + LEN(0) + CRC(2)
    uint8_t frame[6];
    int len = build_frame(frame, cmd_type, NULL, 0);

    int total = 0;
    while (total < len) {
        ssize_t n = write(g_uart_fd, frame + total, len - total);
        if (n < 0) {
            if (errno == EINTR) continue;
            break;
        }
        total += n;
    }

    log_timestamp();
    printf("[sensor_daemon] 发送命令到 WS63: type=0x%02X\n", cmd_type);

    pthread_mutex_unlock(&g_uart_mutex);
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

        // 设置客户端 socket 为非阻塞模式
        int flags = fcntl(client_fd, F_GETFL, 0);
        fcntl(client_fd, F_SETFL, flags | O_NONBLOCK);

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

        // 立即发送当前数据（重量 + 距离）
        pthread_mutex_lock(&g_data_mutex);
        float w = g_current_weight;
        float d = g_current_distance;
        bool d_valid = g_distance_valid;
        pthread_mutex_unlock(&g_data_mutex);
        send_weight_frame(w);
        if (d_valid) {
            send_distance_frame(d);
        }
    }

    return NULL;
}

// ======================== 客户端命令处理线程 ========================

static void *client_cmd_thread(void *arg) {
    (void)arg;
    log_timestamp();
    printf("[sensor_daemon] 客户端命令处理线程启动\n");

    while (g_running) {
        // 轮询所有客户端是否有数据可读
        fd_set rfds;
        struct timeval tv;
        FD_ZERO(&rfds);
        int max_fd = -1;

        pthread_mutex_lock(&g_data_mutex);
        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (g_client_fds[i] > 0) {
                FD_SET(g_client_fds[i], &rfds);
                if (g_client_fds[i] > max_fd) max_fd = g_client_fds[i];
            }
        }
        pthread_mutex_unlock(&g_data_mutex);

        if (max_fd < 0) {
            sleep(1);
            continue;
        }

        tv.tv_sec = 1;
        tv.tv_usec = 0;
        int ret = select(max_fd + 1, &rfds, NULL, NULL, &tv);
        if (ret <= 0) continue;

        // 检查每个客户端 — 先复制 fd 列表，释放锁后再 read
        int local_fds[MAX_CLIENTS];
        pthread_mutex_lock(&g_data_mutex);
        for (int i = 0; i < MAX_CLIENTS; i++) {
            local_fds[i] = g_client_fds[i];
        }
        pthread_mutex_unlock(&g_data_mutex);

        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (local_fds[i] > 0 && FD_ISSET(local_fds[i], &rfds)) {
                uint8_t buf[32];
                // read 在锁外执行，避免阻塞其他线程
                ssize_t n = read(local_fds[i], buf, sizeof(buf));
                if (n <= 0) {
                    // 客户端断开
                    log_timestamp();
                    printf("[sensor_daemon] 客户端断开 (fd=%d)\n", local_fds[i]);
                    pthread_mutex_lock(&g_data_mutex);
                    // 检查 fd 是否仍匹配（防止竞态：其他线程可能已修改该槽位）
                    if (g_client_fds[i] == local_fds[i]) {
                        close(g_client_fds[i]);
                        g_client_fds[i] = -1;
                        if (g_client_count > 0) g_client_count--;
                    } else {
                        // fd 已被其他线程替换，关闭 local fd 防止泄漏
                        close(local_fds[i]);
                    }
                    pthread_mutex_unlock(&g_data_mutex);
                    continue;
                }

                // 解析命令帧: AA 55 + TYPE + LEN + DATA + CRC
                if (n >= 6 && buf[0] == 0xAA && buf[1] == 0x55) {
                    uint8_t cmd_type = buf[2];
                    uint8_t cmd_len = buf[3];

                    log_timestamp();
                    printf("[sensor_daemon] 收到客户端命令: type=0x%02X len=%u\n", cmd_type, cmd_len);

                    // 转发命令到 WS63 (UART)
                    if (cmd_type == CMD_TARE || cmd_type == CMD_CALIBRATE) {
                        send_uart_command(cmd_type);
                        log_timestamp();
                        printf("[sensor_daemon] 已转发命令到 WS63: type=0x%02X\n", cmd_type);
                    } else {
                        log_timestamp();
                        printf("[sensor_daemon] 未知命令类型: 0x%02X\n", cmd_type);
                    }
                }
            }
        }
    }

    log_timestamp();
    printf("[sensor_daemon] 客户端命令处理线程退出\n");
    return NULL;
}

// ======================== 环境数据上报线程 ========================

// 简单线性同余伪随机数生成器 (嵌入式环境无需 stdlib rand)
static uint32_t env_rand_state = 12345;
static float env_randf(void) {
    env_rand_state = env_rand_state * 1103515245u + 12345u;
    return (float)((env_rand_state >> 8) & 0xFFFF) / 65535.0f;  // 0.0 ~ 1.0
}

static void *env_report_thread(void *arg) {
    (void)arg;
    printf("[sensor_daemon] 环境数据上报线程启动 (模拟温湿度: 平缓随机变化)\n");

    // 温湿度初始值和范围
    float sim_temp = 24.0f;       // 初始温度 24°C
    float sim_humidity = 55.0f;   // 初始湿度 55%

    const float TEMP_MIN = 20.0f;     // 温度下限
    const float TEMP_MAX = 28.0f;     // 温度上限
    const float TEMP_DELTA = 0.3f;    // 每次最大变化量 ±0.3°C (平缓)

    const float HUM_MIN = 40.0f;      // 湿度下限
    const float HUM_MAX = 70.0f;      // 湿度上限
    const float HUM_DELTA = 2.0f;     // 每次最大变化量 ±2% (平缓)

    while (g_running) {
        sleep(HEARTBEAT_INTERVAL);

        // 温度平缓随机变化: 在当前值基础上加减一个小随机量
        sim_temp += (env_randf() - 0.5f) * 2.0f * TEMP_DELTA;
        if (sim_temp < TEMP_MIN) sim_temp = TEMP_MIN;
        if (sim_temp > TEMP_MAX) sim_temp = TEMP_MAX;

        // 湿度平缓随机变化
        sim_humidity += (env_randf() - 0.5f) * 2.0f * HUM_DELTA;
        if (sim_humidity < HUM_MIN) sim_humidity = HUM_MIN;
        if (sim_humidity > HUM_MAX) sim_humidity = HUM_MAX;

        // 更新全局状态并广播
        pthread_mutex_lock(&g_data_mutex);
        g_current_temp = sim_temp;
        g_current_humidity = sim_humidity;
        pthread_mutex_unlock(&g_data_mutex);

        send_env_frame(sim_temp, sim_humidity);

        // 每10次打印一次日志
        static int env_log_counter = 0;
        if (++env_log_counter % 10 == 1) {
            log_timestamp();
            printf("[sensor_daemon] 环境: T=%.1f°C H=%.1f%%\n", sim_temp, sim_humidity);
        }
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
        log_timestamp();
        fprintf(stderr, "[sensor_daemon] 无法打开串口 %s: %s\n", dev_path, strerror(errno));
        if (errno == EACCES) {
            fprintf(stderr, "[sensor_daemon] *** 权限不足 (Permission Denied) ***\n");
            fprintf(stderr, "[sensor_daemon] 解决方法:\n");
            fprintf(stderr, "[sensor_daemon]   1. 将用户加入 dialout 组: sudo usermod -aG dialout $USER (需重新登录生效)\n");
            fprintf(stderr, "[sensor_daemon]   2. 或临时修改权限: sudo chmod 666 %s\n", dev_path);
            fprintf(stderr, "[sensor_daemon]   3. 或以 root 运行: sudo ./sensor_daemon %s %d\n", dev_path, DEFAULT_TCP_PORT);
        } else if (errno == ENOENT) {
            fprintf(stderr, "[sensor_daemon] *** 设备文件不存在 ***\n");
            fprintf(stderr, "[sensor_daemon] 请检查设备路径是否正确，或设备是否已连接\n");
            fprintf(stderr, "[sensor_daemon] 可用串口列表: ls -l /dev/ttyS*\n");
        } else if (errno == EBUSY) {
            fprintf(stderr, "[sensor_daemon] *** 设备被占用 ***\n");
            fprintf(stderr, "[sensor_daemon] 请检查是否有其他程序正在使用该串口\n");
            fprintf(stderr, "[sensor_daemon] 查找占用进程: fuser %s 或 lsof %s\n", dev_path, dev_path);
        }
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

    // 原始模式: 禁止 CR/LF 转换与特殊字符处理，确保 WS63 的 "\r\n" 不会被改写成 "\n\n"
    tty.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);
    tty.c_iflag &= ~(IXON | IXOFF | IXANY | ICRNL | INLCR | IGNCR | ISTRIP | BRKINT | PARMRK);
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
    // ===== 关键：禁用 stdout 缓冲 =====
    // 当 sensor_daemon 被 QProcess 启动时，stdout 连接到管道，
    // C stdio 默认使用全缓冲(4KB)，导致 printf 输出卡在缓冲区，
    // QProcess 的 readyReadStandardOutput 永远收不到数据。
    // 设置行缓冲模式，每次 \n 后自动 flush。
    setvbuf(stdout, NULL, _IOLBF, 0);
    setvbuf(stderr, NULL, _IONBF, 0);  // stderr 完全不缓冲

    const char *uart_dev = (argc > 1) ? argv[1] : DEFAULT_UART_DEV;
    int tcp_port = (argc > 2) ? atoi(argv[2]) : DEFAULT_TCP_PORT;
    g_uart_dev_path = uart_dev;

    printf("============================================\n");
    printf("  SmartRetail-AI sensor_daemon v1.2\n");
    printf("  串口: %s | TCP端口: %d\n", uart_dev, tcp_port);
    printf("============================================\n");
    fflush(stdout);

    // 信号处理
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    // 初始化客户端列表
    memset(g_client_fds, -1, sizeof(g_client_fds));

    // 检查设备文件状态
    check_uart_device(uart_dev);

    // 打开串口
    g_uart_fd = setup_uart(uart_dev);
    if (g_uart_fd < 0) {
        fprintf(stderr, "[sensor_daemon] 串口初始打开失败，将在后台持续重试 (每3秒)...\n");
        atomic_store(&g_uart_connected, false);
        // 不退出，允许无传感器模式，uart_reader_thread 会自动重连
    } else {
        atomic_store(&g_uart_connected, true);
        printf("[sensor_daemon] 串口已连接: %s\n", uart_dev);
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

    // 启动客户端命令处理线程
    pthread_t cmd_thread;
    if (pthread_create(&cmd_thread, NULL, client_cmd_thread, NULL) != 0) {
        perror("[sensor_daemon] 创建命令处理线程失败");
    }

    // 主线程：UART 读取 (内部含自动重连逻辑，串口断开后会自动重试)
    uart_reader_thread(NULL);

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
    pthread_join(cmd_thread, NULL);

    printf("[sensor_daemon] 已退出\n");
    return 0;
}

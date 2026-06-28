/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: Final Production Code - Boot Hang Fixed
 */

#include <stdio.h>
#include <string.h>
#include "pinctrl.h"
#include "uart.h"
#include "watchdog.h"
#include "osal_debug.h"
#include "soc_osal.h"
#include "app_init.h"
#include "gpio.h"

// ================== 系统参数配置 ==================
#define UART_TASK_STACK_SIZE  0x2000
#define UART_TASK_PRIO        24
#define UART_TRANSFER_SIZE    64
#define CONFIG_UART5_BUS_ID   5       // 使用 UART5

// UART5 引脚 (需根据实际硬件连线修改，参考 k1-x_pinctrl.dtsi)
#define CONFIG_UART5_TXD_PIN  45      // GPIO_45 → UART5_TXD (MUX_MODE1)
#define CONFIG_UART5_RXD_PIN  46      // GPIO_46 → UART5_RXD (MUX_MODE1)
#define HX711_SCK_PIN         1
#define HX711_DT_PIN          2

#define HX711_SCALE           233.8f  
#define HX711_DEADZONE        500     

// ================== 全局变量 ==================
static uint8_t g_tx_buff[UART_TRANSFER_SIZE] = {0}; 
static uint8_t g_rx_buff[UART_TRANSFER_SIZE] = {0}; 
static uint32_t g_tare = 0; 

static uart_buffer_config_t g_uart_cfg = {
    .rx_buffer = g_rx_buff,
    .rx_buffer_size = UART_TRANSFER_SIZE
};

// ================== HX711 驱动层 ==================
static uint32_t hx711_read(void) {
    uint32_t count = 0;
    uint32_t timeout = 20000; 
    
    while (uapi_gpio_get_val(HX711_DT_PIN) != 0) {
        osal_udelay(1);
        timeout--;
        if (timeout == 0) return 0; 
    }
    
    for (int i = 0; i < 24; i++) {
        uapi_gpio_set_val(HX711_SCK_PIN, 1); osal_udelay(1);
        count = count << 1;
        uapi_gpio_set_val(HX711_SCK_PIN, 0); osal_udelay(1);
        if (uapi_gpio_get_val(HX711_DT_PIN)) count++;
    }
    
    uapi_gpio_set_val(HX711_SCK_PIN, 1); osal_udelay(1);
    count = count ^ 0x800000;
    uapi_gpio_set_val(HX711_SCK_PIN, 0); osal_udelay(1);
    
    return count;
}

static uint32_t hx711_avg(uint8_t times) {
    uint64_t sum = 0; uint8_t v = 0;
    for (uint8_t i = 0; i < times; i++) {
        uint32_t val = hx711_read();
        if (val != 0) { sum += val; v++; }
        (void)uapi_watchdog_kick(); 
    }
    return (v == 0) ? 0 : (uint32_t)(sum / v);
}

// ================== 串口初始化 ==================
static void app_uart_init_full(void) {
    uapi_pin_set_mode(CONFIG_UART5_TXD_PIN, 1);
    uapi_pin_set_mode(CONFIG_UART5_RXD_PIN, 1);

    uart_attr_t attr = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_BIT_8,
        .stop_bits = UART_STOP_BIT_1,
        .parity    = UART_PARITY_NONE
    };

    uart_pin_config_t pin_config = {
        .tx_pin  = S_MGPIO0,   // UART5 TX (根据 pinctrl 配置)
        .rx_pin  = S_MGPIO1,   // UART5 RX (根据 pinctrl 配置)
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };

    uapi_uart_deinit(CONFIG_UART5_BUS_ID);
    uapi_uart_init(CONFIG_UART5_BUS_ID, &pin_config, &attr, NULL, &g_uart_cfg);
}

// ================== 主任务逻辑 ==================
void *weight_task(const char *arg) {
    unused(arg);
    
    // 
    osal_mdelay(3000); 
    osal_printk("\r\n>>>> [SYS] POWER ON - System Ready! <<<<\r\n");

    // 系统就绪后，再初始化硬件
    app_uart_init_full();

    uapi_pin_set_mode(HX711_SCK_PIN, 0); 
    uapi_pin_set_mode(HX711_DT_PIN, 0);
    uapi_gpio_set_dir(HX711_SCK_PIN, GPIO_DIRECTION_OUTPUT); 
    uapi_gpio_set_dir(HX711_DT_PIN, GPIO_DIRECTION_INPUT);

    // 自动去皮
    g_tare = hx711_avg(10);
    osal_printk(">>>> [SYS] TARE DONE: %u <<<<\r\n", g_tare);

    // 命令接收缓冲区
    uint8_t cmd_buf[8] = {0};
    uint32_t cmd_pos = 0;

    while (1) {
        // --- 检查串口是否有来自 K1 的命令 ---
        uint8_t ch;
        uint32_t rx_len = 0;
        uapi_uart_read(CONFIG_UART5_BUS_ID, &ch, 1, &rx_len, 0);
        if (rx_len > 0) {
            if (cmd_pos >= sizeof(cmd_buf)) cmd_pos = 0;
            cmd_buf[cmd_pos++] = ch;
            if (cmd_pos >= 6 && cmd_buf[0] == 0xAA && cmd_buf[1] == 0x55) {
                uint8_t cmd_type = cmd_buf[2];
                if (cmd_type == 0x10) {
                    g_tare = hx711_avg(10);
                    osal_printk(">>>> [CMD] REMOTE TARE: %u <<<<\r\n", g_tare);
                } else if (cmd_type == 0x11) {
                    g_tare = hx711_avg(20);
                    osal_printk(">>>> [CMD] REMOTE CALIB: %u <<<<\r\n", g_tare);
                }
                cmd_pos = 0;
            }
        }

        // --- 读取并发送称重数据 ---
        uint32_t raw = hx711_avg(5);

        if (raw == 0) {
            snprintf((char *)g_tx_buff, sizeof(g_tx_buff), "Error: No Sensor\r\n");
        } else {
            int32_t delta = (int32_t)raw - (int32_t)g_tare;
            float weight = 0.0f;

            if (delta >= HX711_DEADZONE) {
                weight = (float)delta / HX711_SCALE;
            }
            snprintf((char *)g_tx_buff, sizeof(g_tx_buff), "R:%u W:%.2fg\r\n", raw, weight);
        }

        // 发给 Muse 1
        uapi_uart_write(CONFIG_UART5_BUS_ID, g_tx_buff, strlen((char *)g_tx_buff), 0);

        // 镜像打印到屏幕
        osal_printk("DEBUG: %s", (char *)g_tx_buff);

        (void)uapi_watchdog_kick();
        osal_mdelay(500);
    }
    return NULL;
}

static void weight_entry(void) {
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)weight_task, 0, "WeightTask", UART_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, UART_TASK_PRIO);
    }
    osal_kthread_unlock();
}

app_run(weight_entry);
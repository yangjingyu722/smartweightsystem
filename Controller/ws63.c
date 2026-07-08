/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: UART demo with HX711 weight and TOF400C(VL53L1X) distance upload.
 *
 * 数据格式 (UART2 → K1 /dev/ttyS10, 115200 8N1):
 *   正常:  "R:<raw> W:<weight>g D:<distance_mm>mm\r\n"
 *   无距离: "R:<raw> W:<weight>g D:ERR\r\n"
 *   无传感器: "Error: No Sensor\r\n"
 *   系统:  ">>>> [SYS] <message> <<<<\r\n"
 *
 * 命令格式 (K1 → WS63, 二进制帧):
 *   AA 55 + TYPE(1) + LEN(1) + DATA(N) + CRC16(2)
 *   TYPE=0x10: 去皮 (TARE)
 *   TYPE=0x11: 校准 (CALIBRATE)
 */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "app_init.h"
#include "errcode.h"
#include "gpio.h"
#include "i2c.h"
#include "osal_debug.h"
#include "pinctrl.h"
#include "soc_osal.h"
#include "uart.h"
#include "watchdog.h"

#define UART_TASK_STACK_SIZE    0x3000
#define UART_TASK_PRIO          24
#define UART_TRANSFER_SIZE      96

#define HOST_UART_BUS_ID        UART_BUS_2
#define HOST_UART_TXD_PIN       8
#define HOST_UART_RXD_PIN       7
#define HOST_UART_PIN_MODE      2

#define HX711_SCK_PIN           1
#define HX711_DT_PIN            2

#define HX711_SCALE             233.8f
#define HX711_DEADZONE          500

#define CONFIG_TOF_I2C_BUS_ID   I2C_BUS_1
#define CONFIG_TOF_I2C_SDA_PIN  15
#define CONFIG_TOF_I2C_SCL_PIN  16
#define CONFIG_TOF_I2C_PIN_MODE 2
#define TOF400C_I2C_ADDR        0x29
#define TOF400C_I2C_BAUDRATE    400000
#define TOF400C_TIMEOUT_MS      500
#define TOF400C_MIN_VALID_MM    20
#define TOF400C_MAX_VALID_MM    4000
#define TOF400C_JUMP_LIMIT_MM   250
#define TOF400C_JUMP_ACCEPT_CNT 2

#define VL53L1X_SOFT_RESET                                      0x0000
#define VL53L1X_OSC_MEASURED_FAST_OSC_FREQUENCY                 0x0006
#define VL53L1X_VHV_CONFIG_TIMEOUT_MACROP_LOOP_BOUND            0x0008
#define VL53L1X_VHV_CONFIG_INIT                                 0x000B
#define VL53L1X_ALGO_PART_TO_PART_RANGE_OFFSET_MM               0x001E
#define VL53L1X_MM_CONFIG_OUTER_OFFSET_MM                       0x0022
#define VL53L1X_DSS_CONFIG_TARGET_TOTAL_RATE_MCPS               0x0024
#define VL53L1X_PAD_I2C_HV_EXTSUP_CONFIG                        0x002E
#define VL53L1X_GPIO_TIO_HV_STATUS                              0x0031
#define VL53L1X_SIGMA_ESTIMATOR_EFFECTIVE_PULSE_WIDTH_NS        0x0036
#define VL53L1X_SIGMA_ESTIMATOR_EFFECTIVE_AMBIENT_WIDTH_NS      0x0037
#define VL53L1X_ALGO_CROSSTALK_COMPENSATION_VALID_HEIGHT_MM     0x0039
#define VL53L1X_ALGO_RANGE_IGNORE_VALID_HEIGHT_MM               0x003E
#define VL53L1X_ALGO_RANGE_MIN_CLIP                             0x003F
#define VL53L1X_ALGO_CONSISTENCY_CHECK_TOLERANCE                0x0040
#define VL53L1X_CAL_CONFIG_VCSEL_START                          0x0047
#define VL53L1X_PHASECAL_CONFIG_TIMEOUT_MACROP                  0x004B
#define VL53L1X_PHASECAL_CONFIG_OVERRIDE                        0x004D
#define VL53L1X_DSS_CONFIG_ROI_MODE_CONTROL                     0x004F
#define VL53L1X_SYSTEM_THRESH_RATE_HIGH                         0x0050
#define VL53L1X_SYSTEM_THRESH_RATE_LOW                          0x0052
#define VL53L1X_DSS_CONFIG_MANUAL_EFFECTIVE_SPADS_SELECT        0x0054
#define VL53L1X_DSS_CONFIG_APERTURE_ATTENUATION                 0x0057
#define VL53L1X_MM_CONFIG_TIMEOUT_MACROP_A                      0x005A
#define VL53L1X_MM_CONFIG_TIMEOUT_MACROP_B                      0x005C
#define VL53L1X_RANGE_CONFIG_TIMEOUT_MACROP_A                   0x005E
#define VL53L1X_RANGE_CONFIG_VCSEL_PERIOD_A                     0x0060
#define VL53L1X_RANGE_CONFIG_TIMEOUT_MACROP_B                   0x0061
#define VL53L1X_RANGE_CONFIG_VCSEL_PERIOD_B                     0x0063
#define VL53L1X_RANGE_CONFIG_SIGMA_THRESH                       0x0064
#define VL53L1X_RANGE_CONFIG_MIN_COUNT_RATE_RTN_LIMIT_MCPS      0x0066
#define VL53L1X_RANGE_CONFIG_VALID_PHASE_HIGH                   0x0069
#define VL53L1X_SYSTEM_INTERMEASUREMENT_PERIOD                  0x006C
#define VL53L1X_SYSTEM_GROUPED_PARAMETER_HOLD_0                 0x0071
#define VL53L1X_SYSTEM_SEED_CONFIG                              0x0077
#define VL53L1X_SD_CONFIG_WOI_SD0                               0x0078
#define VL53L1X_SD_CONFIG_WOI_SD1                               0x0079
#define VL53L1X_SD_CONFIG_INITIAL_PHASE_SD0                     0x007A
#define VL53L1X_SD_CONFIG_INITIAL_PHASE_SD1                     0x007B
#define VL53L1X_SYSTEM_GROUPED_PARAMETER_HOLD_1                 0x007C
#define VL53L1X_SD_CONFIG_QUANTIFIER                            0x007E
#define VL53L1X_SYSTEM_SEQUENCE_CONFIG                          0x0081
#define VL53L1X_SYSTEM_GROUPED_PARAMETER_HOLD                   0x0082
#define VL53L1X_SYSTEM_INTERRUPT_CLEAR                          0x0086
#define VL53L1X_SYSTEM_MODE_START                               0x0087
#define VL53L1X_RESULT_INTERRUPT_STATUS                         0x0088
#define VL53L1X_RESULT_RANGE_STATUS                             0x0089
#define VL53L1X_RESULT_OSC_CALIBRATE_VAL                        0x00DE
#define VL53L1X_FIRMWARE_SYSTEM_STATUS                          0x00E5
#define VL53L1X_IDENTIFICATION_MODEL_ID                         0x010F
#define VL53L1X_PHASECAL_RESULT_VCSEL_START                     0x00D8
#define VL53L1X_TIMING_GUARD_US                                 4528
#define VL53L1X_TARGET_RATE                                     0x0A00

typedef struct {
    uint8_t range_status;
    uint8_t stream_count;
    uint16_t dss_actual_effective_spads_sd0;
    uint16_t ambient_count_rate_mcps_sd0;
    uint16_t final_crosstalk_corrected_range_mm_sd0;
    uint16_t peak_signal_count_rate_crosstalk_corrected_mcps_sd0;
} tof400c_result_t;

static uint8_t g_tx_buff[UART_TRANSFER_SIZE] = {0};
static uint8_t g_host_uart_rx_buff[UART_TRANSFER_SIZE] = {0};
static uint32_t g_tare = 0;
static uint16_t g_tof_fast_osc_frequency = 0;
static uint16_t g_tof_osc_calibrate_val = 0;
static bool g_tof_calibrated = false;
static bool g_tof_filter_ready = false;
static uint8_t g_tof_saved_vhv_init = 0;
static uint8_t g_tof_saved_vhv_timeout = 0;
static uint8_t g_tof_jump_count = 0;
static uint16_t g_tof_filtered_mm = 0;

// ===== 日志与统计 =====
static uint32_t g_frame_count = 0;      // 已发送数据帧计数
static uint32_t g_hx711_err_count = 0;  // HX711 读取失败计数
static uint32_t g_tof_err_count = 0;    // TOF 读取失败计数
static uint32_t g_tare_cmd_count = 0;   // 收到去皮命令计数
static uint32_t g_calib_cmd_count = 0;  // 收到校准命令计数

// ===== UART 命令接收缓冲 =====
#define CMD_BUF_SIZE  256
static uint8_t g_cmd_buf[CMD_BUF_SIZE];
static uint16_t g_cmd_pos = 0;

// ===== 命令帧协议常量 (与 sensor_daemon / SensorComm 一致) =====
#define CMD_FRAME_HEADER_1  0xAA
#define CMD_FRAME_HEADER_2  0x55
#define CMD_TYPE_TARE       0x10
#define CMD_TYPE_CALIBRATE  0x11

static uart_buffer_config_t g_host_uart_cfg = {
    .rx_buffer = g_host_uart_rx_buff,
    .rx_buffer_size = UART_TRANSFER_SIZE
};

static errcode_t tof400c_write_buf(const uint8_t *buf, uint32_t len)
{
    i2c_data_t data = {
        .send_buf = (uint8_t *)buf,
        .send_len = len,
        .receive_buf = NULL,
        .receive_len = 0
    };
    return uapi_i2c_master_write(CONFIG_TOF_I2C_BUS_ID, TOF400C_I2C_ADDR, &data);
}

static errcode_t tof400c_write_reg8(uint16_t reg, uint8_t value)
{
    uint8_t buf[3] = { (uint8_t)(reg >> 8), (uint8_t)reg, value };
    return tof400c_write_buf(buf, sizeof(buf));
}

static errcode_t tof400c_write_reg16(uint16_t reg, uint16_t value)
{
    uint8_t buf[4] = { (uint8_t)(reg >> 8), (uint8_t)reg, (uint8_t)(value >> 8), (uint8_t)value };
    return tof400c_write_buf(buf, sizeof(buf));
}

static errcode_t tof400c_write_reg32(uint16_t reg, uint32_t value)
{
    uint8_t buf[6] = {
        (uint8_t)(reg >> 8), (uint8_t)reg, (uint8_t)(value >> 24),
        (uint8_t)(value >> 16), (uint8_t)(value >> 8), (uint8_t)value
    };
    return tof400c_write_buf(buf, sizeof(buf));
}

static errcode_t tof400c_read_buf(uint16_t reg, uint8_t *buf, uint32_t len)
{
    uint8_t reg_buf[2] = { (uint8_t)(reg >> 8), (uint8_t)reg };
    i2c_data_t data = {
        .send_buf = reg_buf,
        .send_len = sizeof(reg_buf),
        .receive_buf = buf,
        .receive_len = len
    };
    return uapi_i2c_master_writeread(CONFIG_TOF_I2C_BUS_ID, TOF400C_I2C_ADDR, &data);
}

static errcode_t tof400c_read_reg8(uint16_t reg, uint8_t *value)
{
    return tof400c_read_buf(reg, value, sizeof(*value));
}

static errcode_t tof400c_read_reg16(uint16_t reg, uint16_t *value)
{
    uint8_t buf[2] = {0};
    errcode_t ret = tof400c_read_buf(reg, buf, sizeof(buf));
    if (ret == ERRCODE_SUCC) {
        *value = ((uint16_t)buf[0] << 8) | buf[1];
    }
    return ret;
}

static uint16_t tof400c_encode_timeout(uint32_t timeout_mclks)
{
    uint32_t ls_byte = 0;
    uint16_t ms_byte = 0;

    if (timeout_mclks == 0) {
        return 0;
    }

    ls_byte = timeout_mclks - 1;
    while ((ls_byte & 0xFFFFFF00) != 0) {
        ls_byte >>= 1;
        ms_byte++;
    }
    return (ms_byte << 8) | (ls_byte & 0xFF);
}

static uint32_t tof400c_timeout_us_to_mclks(uint32_t timeout_us, uint32_t macro_period_us)
{
    return (((uint32_t)timeout_us << 12) + (macro_period_us >> 1)) / macro_period_us;
}

static uint32_t tof400c_calc_macro_period(uint8_t vcsel_period)
{
    uint32_t pll_period_us;
    uint8_t vcsel_period_pclks;
    uint32_t macro_period_us;

    if (g_tof_fast_osc_frequency == 0) {
        return 1;
    }

    pll_period_us = ((uint32_t)0x01 << 30) / g_tof_fast_osc_frequency;
    vcsel_period_pclks = (uint8_t)((vcsel_period + 1) << 1);
    macro_period_us = (uint32_t)2304 * pll_period_us;
    macro_period_us >>= 6;
    macro_period_us *= vcsel_period_pclks;
    macro_period_us >>= 6;
    return macro_period_us;
}

static errcode_t tof400c_set_measurement_timing_budget(uint32_t budget_us)
{
    uint32_t range_config_timeout_us;
    uint32_t macro_period_us;
    uint8_t vcsel_period = 0;
    uint32_t phasecal_timeout_mclks;
    errcode_t ret;

    if (budget_us <= VL53L1X_TIMING_GUARD_US) {
        return ERRCODE_FAIL;
    }

    range_config_timeout_us = (budget_us - VL53L1X_TIMING_GUARD_US) / 2;
    if (range_config_timeout_us > 1100000) {
        return ERRCODE_FAIL;
    }

    ret = tof400c_read_reg8(VL53L1X_RANGE_CONFIG_VCSEL_PERIOD_A, &vcsel_period);
    if (ret != ERRCODE_SUCC) {
        return ret;
    }
    macro_period_us = tof400c_calc_macro_period(vcsel_period);
    phasecal_timeout_mclks = tof400c_timeout_us_to_mclks(1000, macro_period_us);
    if (phasecal_timeout_mclks > 0xFF) {
        phasecal_timeout_mclks = 0xFF;
    }
    (void)tof400c_write_reg8(VL53L1X_PHASECAL_CONFIG_TIMEOUT_MACROP, (uint8_t)phasecal_timeout_mclks);
    (void)tof400c_write_reg16(VL53L1X_MM_CONFIG_TIMEOUT_MACROP_A,
        tof400c_encode_timeout(tof400c_timeout_us_to_mclks(1, macro_period_us)));
    (void)tof400c_write_reg16(VL53L1X_RANGE_CONFIG_TIMEOUT_MACROP_A,
        tof400c_encode_timeout(tof400c_timeout_us_to_mclks(range_config_timeout_us, macro_period_us)));

    ret = tof400c_read_reg8(VL53L1X_RANGE_CONFIG_VCSEL_PERIOD_B, &vcsel_period);
    if (ret != ERRCODE_SUCC) {
        return ret;
    }
    macro_period_us = tof400c_calc_macro_period(vcsel_period);
    (void)tof400c_write_reg16(VL53L1X_MM_CONFIG_TIMEOUT_MACROP_B,
        tof400c_encode_timeout(tof400c_timeout_us_to_mclks(1, macro_period_us)));
    return tof400c_write_reg16(VL53L1X_RANGE_CONFIG_TIMEOUT_MACROP_B,
        tof400c_encode_timeout(tof400c_timeout_us_to_mclks(range_config_timeout_us, macro_period_us)));
}

static errcode_t tof400c_set_long_distance_mode(void)
{
    (void)tof400c_write_reg8(VL53L1X_RANGE_CONFIG_VCSEL_PERIOD_A, 0x0F);
    (void)tof400c_write_reg8(VL53L1X_RANGE_CONFIG_VCSEL_PERIOD_B, 0x0D);
    (void)tof400c_write_reg8(VL53L1X_RANGE_CONFIG_VALID_PHASE_HIGH, 0xB8);
    (void)tof400c_write_reg8(VL53L1X_SD_CONFIG_WOI_SD0, 0x0F);
    (void)tof400c_write_reg8(VL53L1X_SD_CONFIG_WOI_SD1, 0x0D);
    (void)tof400c_write_reg8(VL53L1X_SD_CONFIG_INITIAL_PHASE_SD0, 14);
    return tof400c_write_reg8(VL53L1X_SD_CONFIG_INITIAL_PHASE_SD1, 14);
}

static errcode_t tof400c_wait_boot(void)
{
    uint8_t status = 0;

    for (uint32_t i = 0; i < TOF400C_TIMEOUT_MS; i++) {
        if (tof400c_read_reg8(VL53L1X_FIRMWARE_SYSTEM_STATUS, &status) == ERRCODE_SUCC && (status & 0x01) != 0) {
            return ERRCODE_SUCC;
        }
        osal_msleep(1);
        (void)uapi_watchdog_kick();
    }
    return ERRCODE_FAIL;
}

static void app_tof400c_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_TOF_I2C_SCL_PIN, CONFIG_TOF_I2C_PIN_MODE);
    uapi_pin_set_mode(CONFIG_TOF_I2C_SDA_PIN, CONFIG_TOF_I2C_PIN_MODE);
}

static errcode_t tof400c_init(void)
{
    uint16_t model_id = 0;
    uint16_t outer_offset = 0;
    uint8_t ext_supply = 0;
    errcode_t ret;

    app_tof400c_init_pin();
    uapi_i2c_deinit(CONFIG_TOF_I2C_BUS_ID);
    ret = uapi_i2c_master_init(CONFIG_TOF_I2C_BUS_ID, TOF400C_I2C_BAUDRATE, 0);
    if (ret != ERRCODE_SUCC) {
        return ret;
    }

    ret = tof400c_read_reg16(VL53L1X_IDENTIFICATION_MODEL_ID, &model_id);
    if (ret != ERRCODE_SUCC || model_id != 0xEACC) {
        return ERRCODE_FAIL;
    }

    (void)tof400c_write_reg8(VL53L1X_SOFT_RESET, 0x00);
    osal_udelay(100);
    (void)tof400c_write_reg8(VL53L1X_SOFT_RESET, 0x01);
    osal_msleep(1);
    ret = tof400c_wait_boot();
    if (ret != ERRCODE_SUCC) {
        return ret;
    }

    if (tof400c_read_reg8(VL53L1X_PAD_I2C_HV_EXTSUP_CONFIG, &ext_supply) == ERRCODE_SUCC) {
        (void)tof400c_write_reg8(VL53L1X_PAD_I2C_HV_EXTSUP_CONFIG, ext_supply | 0x01);
    }
    (void)tof400c_read_reg16(VL53L1X_OSC_MEASURED_FAST_OSC_FREQUENCY, &g_tof_fast_osc_frequency);
    (void)tof400c_read_reg16(VL53L1X_RESULT_OSC_CALIBRATE_VAL, &g_tof_osc_calibrate_val);

    (void)tof400c_write_reg16(VL53L1X_DSS_CONFIG_TARGET_TOTAL_RATE_MCPS, VL53L1X_TARGET_RATE);
    (void)tof400c_write_reg8(VL53L1X_GPIO_TIO_HV_STATUS, 0x02);
    (void)tof400c_write_reg8(VL53L1X_SIGMA_ESTIMATOR_EFFECTIVE_PULSE_WIDTH_NS, 8);
    (void)tof400c_write_reg8(VL53L1X_SIGMA_ESTIMATOR_EFFECTIVE_AMBIENT_WIDTH_NS, 16);
    (void)tof400c_write_reg8(VL53L1X_ALGO_CROSSTALK_COMPENSATION_VALID_HEIGHT_MM, 0x01);
    (void)tof400c_write_reg8(VL53L1X_ALGO_RANGE_IGNORE_VALID_HEIGHT_MM, 0xFF);
    (void)tof400c_write_reg8(VL53L1X_ALGO_RANGE_MIN_CLIP, 0);
    (void)tof400c_write_reg8(VL53L1X_ALGO_CONSISTENCY_CHECK_TOLERANCE, 2);
    (void)tof400c_write_reg16(VL53L1X_SYSTEM_THRESH_RATE_HIGH, 0);
    (void)tof400c_write_reg16(VL53L1X_SYSTEM_THRESH_RATE_LOW, 0);
    (void)tof400c_write_reg8(VL53L1X_DSS_CONFIG_APERTURE_ATTENUATION, 0x38);
    (void)tof400c_write_reg16(VL53L1X_RANGE_CONFIG_SIGMA_THRESH, 360);
    (void)tof400c_write_reg16(VL53L1X_RANGE_CONFIG_MIN_COUNT_RATE_RTN_LIMIT_MCPS, 192);
    (void)tof400c_write_reg8(VL53L1X_SYSTEM_GROUPED_PARAMETER_HOLD_0, 0x01);
    (void)tof400c_write_reg8(VL53L1X_SYSTEM_GROUPED_PARAMETER_HOLD_1, 0x01);
    (void)tof400c_write_reg8(VL53L1X_SD_CONFIG_QUANTIFIER, 2);
    (void)tof400c_write_reg8(VL53L1X_SYSTEM_GROUPED_PARAMETER_HOLD, 0x00);
    (void)tof400c_write_reg8(VL53L1X_SYSTEM_SEED_CONFIG, 1);
    (void)tof400c_write_reg8(VL53L1X_SYSTEM_SEQUENCE_CONFIG, 0x8B);
    (void)tof400c_write_reg16(VL53L1X_DSS_CONFIG_MANUAL_EFFECTIVE_SPADS_SELECT, 200 << 8);
    (void)tof400c_write_reg8(VL53L1X_DSS_CONFIG_ROI_MODE_CONTROL, 2);

    (void)tof400c_set_long_distance_mode();
    ret = tof400c_set_measurement_timing_budget(50000);
    if (ret != ERRCODE_SUCC) {
        return ret;
    }

    if (tof400c_read_reg16(VL53L1X_MM_CONFIG_OUTER_OFFSET_MM, &outer_offset) == ERRCODE_SUCC) {
        (void)tof400c_write_reg16(VL53L1X_ALGO_PART_TO_PART_RANGE_OFFSET_MM, outer_offset * 4);
    }
    (void)tof400c_write_reg32(VL53L1X_SYSTEM_INTERMEASUREMENT_PERIOD, (uint32_t)50 * g_tof_osc_calibrate_val);
    (void)tof400c_write_reg8(VL53L1X_SYSTEM_INTERRUPT_CLEAR, 0x01);
    ret = tof400c_write_reg8(VL53L1X_SYSTEM_MODE_START, 0x40);
    g_tof_calibrated = false;
    return ret;
}

static bool tof400c_data_ready(void)
{
    uint8_t status = 0;

    if (tof400c_read_reg8(VL53L1X_GPIO_TIO_HV_STATUS, &status) != ERRCODE_SUCC) {
        return false;
    }
    return ((status & 0x01) == 0);
}

static errcode_t tof400c_read_results(tof400c_result_t *result)
{
    uint8_t buf[17] = {0};
    errcode_t ret = tof400c_read_buf(VL53L1X_RESULT_RANGE_STATUS, buf, sizeof(buf));
    if (ret != ERRCODE_SUCC) {
        return ret;
    }

    result->range_status = buf[0];
    result->stream_count = buf[2];
    result->dss_actual_effective_spads_sd0 = ((uint16_t)buf[3] << 8) | buf[4];
    result->ambient_count_rate_mcps_sd0 = ((uint16_t)buf[7] << 8) | buf[8];
    result->final_crosstalk_corrected_range_mm_sd0 = ((uint16_t)buf[13] << 8) | buf[14];
    result->peak_signal_count_rate_crosstalk_corrected_mcps_sd0 = ((uint16_t)buf[15] << 8) | buf[16];
    return ERRCODE_SUCC;
}

static void tof400c_setup_manual_calibration(void)
{
    uint8_t phasecal_start = 0;

    (void)tof400c_read_reg8(VL53L1X_VHV_CONFIG_INIT, &g_tof_saved_vhv_init);
    (void)tof400c_read_reg8(VL53L1X_VHV_CONFIG_TIMEOUT_MACROP_LOOP_BOUND, &g_tof_saved_vhv_timeout);
    (void)tof400c_write_reg8(VL53L1X_VHV_CONFIG_INIT, g_tof_saved_vhv_init & 0x7F);
    (void)tof400c_write_reg8(VL53L1X_VHV_CONFIG_TIMEOUT_MACROP_LOOP_BOUND,
        (g_tof_saved_vhv_timeout & 0x03) + (3 << 2));
    (void)tof400c_write_reg8(VL53L1X_PHASECAL_CONFIG_OVERRIDE, 0x01);
    if (tof400c_read_reg8(VL53L1X_PHASECAL_RESULT_VCSEL_START, &phasecal_start) == ERRCODE_SUCC) {
        (void)tof400c_write_reg8(VL53L1X_CAL_CONFIG_VCSEL_START, phasecal_start);
    }
}

static void tof400c_update_dss(const tof400c_result_t *result)
{
    uint16_t spad_count = result->dss_actual_effective_spads_sd0;
    uint32_t total_rate_per_spad;
    uint32_t required_spads;

    if (spad_count != 0) {
        total_rate_per_spad = (uint32_t)result->peak_signal_count_rate_crosstalk_corrected_mcps_sd0 +
            result->ambient_count_rate_mcps_sd0;
        if (total_rate_per_spad > 0xFFFF) {
            total_rate_per_spad = 0xFFFF;
        }
        total_rate_per_spad <<= 16;
        total_rate_per_spad /= spad_count;
        if (total_rate_per_spad != 0) {
            required_spads = ((uint32_t)VL53L1X_TARGET_RATE << 16) / total_rate_per_spad;
            if (required_spads > 0xFFFF) {
                required_spads = 0xFFFF;
            }
            (void)tof400c_write_reg16(VL53L1X_DSS_CONFIG_MANUAL_EFFECTIVE_SPADS_SELECT, (uint16_t)required_spads);
            return;
        }
    }
    (void)tof400c_write_reg16(VL53L1X_DSS_CONFIG_MANUAL_EFFECTIVE_SPADS_SELECT, 0x8000);
}

static errcode_t tof400c_read_distance_mm(uint16_t *distance_mm)
{
    tof400c_result_t result = {0};
    uint16_t current_mm;

    for (uint32_t i = 0; i < TOF400C_TIMEOUT_MS; i++) {
        if (tof400c_data_ready()) {
            if (tof400c_read_results(&result) != ERRCODE_SUCC) {
                return ERRCODE_FAIL;
            }
            if (!g_tof_calibrated) {
                tof400c_setup_manual_calibration();
                g_tof_calibrated = true;
            }
            tof400c_update_dss(&result);
            current_mm = (uint16_t)(((uint32_t)result.final_crosstalk_corrected_range_mm_sd0 * 2011 + 0x0400) /
                0x0800);
            (void)tof400c_write_reg8(VL53L1X_SYSTEM_INTERRUPT_CLEAR, 0x01);
            *distance_mm = current_mm;
            return ERRCODE_SUCC;
        }
        osal_msleep(1);
        (void)uapi_watchdog_kick();
    }
    return ERRCODE_FAIL;
}

static bool tof400c_filter_distance(uint16_t raw_mm, uint16_t *filtered_mm)
{
    uint16_t diff;

    if (raw_mm < TOF400C_MIN_VALID_MM || raw_mm > TOF400C_MAX_VALID_MM) {
        return false;
    }

    if (!g_tof_filter_ready) {
        g_tof_filtered_mm = raw_mm;
        g_tof_filter_ready = true;
        g_tof_jump_count = 0;
        *filtered_mm = g_tof_filtered_mm;
        return true;
    }

    diff = (raw_mm > g_tof_filtered_mm) ? (raw_mm - g_tof_filtered_mm) : (g_tof_filtered_mm - raw_mm);
    if (diff > TOF400C_JUMP_LIMIT_MM) {
        g_tof_jump_count++;
        if (g_tof_jump_count < TOF400C_JUMP_ACCEPT_CNT) {
            *filtered_mm = g_tof_filtered_mm;
            return true;
        }
        g_tof_filtered_mm = raw_mm;
        g_tof_jump_count = 0;
        *filtered_mm = g_tof_filtered_mm;
        return true;
    }

    g_tof_jump_count = 0;
    g_tof_filtered_mm = (uint16_t)(((uint32_t)g_tof_filtered_mm * 3 + raw_mm + 2) / 4);
    *filtered_mm = g_tof_filtered_mm;
    return true;
}

static uint32_t hx711_read(void)
{
    uint32_t count = 0;
    uint32_t timeout = 20000;

    while (uapi_gpio_get_val(HX711_DT_PIN) != 0) {
        osal_udelay(1);
        timeout--;
        if (timeout == 0) {
            return 0;
        }
    }

    for (int i = 0; i < 24; i++) {
        uapi_gpio_set_val(HX711_SCK_PIN, 1);
        osal_udelay(1);
        count = count << 1;
        uapi_gpio_set_val(HX711_SCK_PIN, 0);
        osal_udelay(1);
        if (uapi_gpio_get_val(HX711_DT_PIN)) {
            count++;
        }
    }

    uapi_gpio_set_val(HX711_SCK_PIN, 1);
    osal_udelay(1);
    count = count ^ 0x800000;
    uapi_gpio_set_val(HX711_SCK_PIN, 0);
    osal_udelay(1);
    return count;
}

static uint32_t hx711_avg(uint8_t times)
{
    uint64_t sum = 0;
    uint8_t valid_count = 0;

    for (uint8_t i = 0; i < times; i++) {
        uint32_t val = hx711_read();
        if (val != 0) {
            sum += val;
            valid_count++;
        }
        (void)uapi_watchdog_kick();
    }
    return (valid_count == 0) ? 0 : (uint32_t)(sum / valid_count);
}

static void app_host_uart2_init(void)
{
    uart_attr_t attr = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_BIT_8,
        .stop_bits = UART_STOP_BIT_1,
        .parity = UART_PARITY_NONE
    };

    uart_pin_config_t pin_config = {
        .tx_pin = HOST_UART_TXD_PIN,
        .rx_pin = HOST_UART_RXD_PIN,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };

    uapi_pin_set_mode(HOST_UART_TXD_PIN, HOST_UART_PIN_MODE);
    uapi_pin_set_mode(HOST_UART_RXD_PIN, HOST_UART_PIN_MODE);
    uapi_uart_deinit(HOST_UART_BUS_ID);
    (void)uapi_uart_init(HOST_UART_BUS_ID, &pin_config, &attr, NULL, &g_host_uart_cfg);
}

static void app_host_uart2_write(const char *msg)
{
    (void)uapi_uart_write(HOST_UART_BUS_ID, (const uint8_t *)msg, strlen(msg), 0);
}

static void app_host_uart2_write_bytes(const uint8_t *data, uint32_t len)
{
    (void)uapi_uart_write(HOST_UART_BUS_ID, data, len, 0);
}

static void app_report_line(const char *msg)
{
    app_host_uart2_write(msg);
    osal_printk("DEBUG: %s", msg);
}

// ===== CRC16 (与 sensor_daemon / SensorComm 一致, Modbus) =====
static uint16_t calc_crc16(const uint8_t *data, int len)
{
    uint16_t crc = 0xFFFF;
    for (int i = 0; i < len; i++) {
        crc ^= data[i];
        for (int j = 0; j < 8; j++) {
            if (crc & 0x0001) {
                crc = (crc >> 1) ^ 0xA001;
            } else {
                crc >>= 1;
            }
        }
    }
    return crc;
}

// ===== 构建命令应答帧: AA 55 + TYPE + LEN + DATA + CRC16 =====
static void send_cmd_response(uint8_t type, uint8_t status)
{
    uint8_t frame[8];
    int pos = 0;
    frame[pos++] = CMD_FRAME_HEADER_1;
    frame[pos++] = CMD_FRAME_HEADER_2;
    frame[pos++] = type;
    frame[pos++] = 1;  // LEN = 1 (status byte)
    frame[pos++] = status;
    uint16_t crc = calc_crc16(frame + 2, 3);  // CRC over TYPE + LEN + DATA
    frame[pos++] = (uint8_t)(crc >> 8);
    frame[pos++] = (uint8_t)(crc & 0xFF);
    app_host_uart2_write_bytes(frame, pos);
}

// ===== 处理来自 K1 的命令帧 =====
static void process_uart_command(uint8_t *frame, uint16_t len)
{
    if (len < 6) return;  // 最小帧: AA 55 TYPE LEN(0) CRC(2) = 6

    uint8_t type = frame[2];
    uint8_t data_len = frame[3];
    int payload_len = 2 + data_len;  // TYPE + LEN + DATA

    // CRC 边界检查：确保 CRC 字节在帧范围内
    int crc_offset = payload_len;       // frame[payload_len] = CRC_H
    if (crc_offset + 1 >= len) {
        osal_printk("[CMD] Frame too short: len=%u data_len=%u\r\n", len, data_len);
        return;
    }

    // CRC 校验
    uint16_t recv_crc = ((uint16_t)frame[crc_offset] << 8) | frame[crc_offset + 1];
    uint16_t calc_crc = calc_crc16(frame + 2, payload_len);
    if (recv_crc != calc_crc) {
        osal_printk("[CMD] CRC error: recv=0x%04X calc=0x%04X\r\n", recv_crc, calc_crc);
        return;
    }

    switch (type) {
        case CMD_TYPE_TARE:
            // 去皮：重新采样当前值作为零点
            g_tare = hx711_avg(10);
            g_tare_cmd_count++;
            osal_printk("[CMD] TARE executed, new tare=%u\r\n", g_tare);
            snprintf((char *)g_tx_buff, sizeof(g_tx_buff), ">>>> [CMD] TARE OK: %u <<<<\r\n", g_tare);
            app_report_line((char *)g_tx_buff);
            send_cmd_response(CMD_TYPE_TARE, 0x00);  // 0x00 = success
            break;

        case CMD_TYPE_CALIBRATE:
            // 校准：记录当前读数用于后续标定
            g_calib_cmd_count++;
            uint32_t calib_raw = hx711_avg(10);
            osal_printk("[CMD] CALIBRATE executed, raw=%u\r\n", calib_raw);
            snprintf((char *)g_tx_buff, sizeof(g_tx_buff), ">>>> [CMD] CALIBRATE OK: raw=%u <<<<\r\n", calib_raw);
            app_report_line((char *)g_tx_buff);
            send_cmd_response(CMD_TYPE_CALIBRATE, 0x00);  // 0x00 = success
            break;

        default:
            osal_printk("[CMD] Unknown command type: 0x%02X\r\n", type);
            send_cmd_response(type, 0x01);  // 0x01 = unknown
            break;
    }
}

// ===== 轮询读取 UART 接收数据，解析命令帧 =====
static void check_uart_commands(void)
{
    uint8_t tmp[32];
    int n = uapi_uart_read(HOST_UART_BUS_ID, tmp, sizeof(tmp), 0);
    if (n <= 0) return;

    for (int i = 0; i < n; i++) {
        uint8_t byte = tmp[i];

        // 寻找帧头 AA 55
        if (g_cmd_pos == 0) {
            if (byte == CMD_FRAME_HEADER_1) {
                g_cmd_buf[g_cmd_pos++] = byte;
            }
        } else if (g_cmd_pos == 1) {
            if (byte == CMD_FRAME_HEADER_2) {
                g_cmd_buf[g_cmd_pos++] = byte;
            } else {
                g_cmd_pos = 0;  // 帧头不匹配，重置
            }
        } else {
            // 收集帧数据
            if (g_cmd_pos < CMD_BUF_SIZE) {
                g_cmd_buf[g_cmd_pos++] = byte;
            }

            // 检查是否收到完整帧
            if (g_cmd_pos >= 4) {
                uint8_t data_len = g_cmd_buf[3];
                int frame_total = 4 + data_len + 2;  // header(2) + type(1) + len(1) + data + crc(2)
                if (g_cmd_pos >= frame_total) {
                    // 完整帧已收到
                    process_uart_command(g_cmd_buf, (uint16_t)g_cmd_pos);
                    g_cmd_pos = 0;  // 重置，准备接收下一帧
                }
            }

            // 防止缓冲区溢出
            if (g_cmd_pos >= CMD_BUF_SIZE) {
                g_cmd_pos = 0;
            }
        }
    }
}

static void app_hx711_init(void)
{
    uapi_pin_set_mode(HX711_SCK_PIN, 0);
    uapi_pin_set_mode(HX711_DT_PIN, 0);
    uapi_gpio_set_dir(HX711_SCK_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(HX711_DT_PIN, GPIO_DIRECTION_INPUT);
}

static int weight_task(void *arg)
{
    bool tof_ready;
    uint32_t loop_count = 0;
    unused(arg);

    osal_mdelay(3000);
    osal_printk("\r\n>>>> [SYS] POWER ON - System Ready! <<<<\r\n");
    app_report_line(">>>> [SYS] POWER ON - System Ready! <<<<\r\n");

    app_host_uart2_init();
    app_hx711_init();

    // ===== TOF400C 初始化 =====
    tof_ready = (tof400c_init() == ERRCODE_SUCC);
    snprintf((char *)g_tx_buff, sizeof(g_tx_buff), ">>>> [SYS] TOF400C %s <<<<\r\n",
        tof_ready ? "READY" : "INIT FAILED");
    app_report_line((char *)g_tx_buff);

    // ===== HX711 初始去皮 =====
    g_tare = hx711_avg(10);
    if (g_tare == 0) {
        g_hx711_err_count++;
        snprintf((char *)g_tx_buff, sizeof(g_tx_buff), ">>>> [SYS] HX711 INIT WARNING: no data <<<<\r\n");
        app_report_line((char *)g_tx_buff);
    } else {
        snprintf((char *)g_tx_buff, sizeof(g_tx_buff), ">>>> [SYS] TARE DONE: %u <<<<\r\n", g_tare);
        app_report_line((char *)g_tx_buff);
    }

    snprintf((char *)g_tx_buff, sizeof(g_tx_buff),
        ">>>> [SYS] SCALE=%.1f DEADZONE=%u BAUD=115200 <<<<\r\n",
        HX711_SCALE, HX711_DEADZONE);
    app_report_line((char *)g_tx_buff);

    // ===== 主循环 =====
    while (1) {
        uint32_t raw = hx711_avg(5);
        uint16_t raw_distance_mm = 0;
        uint16_t distance_mm = 0;
        bool distance_valid = false;
        float weight = 0.0f;

        // ===== 检查并处理来自 K1 的命令 =====
        check_uart_commands();

        // ===== HX711 错误恢复 =====
        if (raw == 0) {
            g_hx711_err_count++;
            if (g_hx711_err_count % 10 == 0) {
                // 每 10 次失败重新初始化 HX711
                app_hx711_init();
                osal_printk("[HX711] Re-init after %u failures\r\n", g_hx711_err_count);
            }
        }

        // ===== TOF400C 距离读取 =====
        if (tof_ready) {
            errcode_t tof_ret = tof400c_read_distance_mm(&raw_distance_mm);
            if (tof_ret == ERRCODE_SUCC) {
                distance_valid = tof400c_filter_distance(raw_distance_mm, &distance_mm);
            } else {
                g_tof_err_count++;
                if (g_tof_err_count % 20 == 0) {
                    // 连续失败太多，尝试重新初始化
                    osal_printk("[TOF] Re-init after %u failures\r\n", g_tof_err_count);
                    tof_ready = (tof400c_init() == ERRCODE_SUCC);
                    g_tof_filter_ready = false;
                }
            }
        }

        // ===== 重量计算 =====
        if (raw != 0) {
            int32_t delta = (int32_t)raw - (int32_t)g_tare;
            if (delta >= HX711_DEADZONE) {
                weight = (float)delta / HX711_SCALE;
            }
        }

        // ===== 数据上报 =====
        g_frame_count++;
        if (raw == 0 && !distance_valid) {
            snprintf((char *)g_tx_buff, sizeof(g_tx_buff), "Error: No Sensor\r\n");
        } else if (raw == 0 && distance_valid) {
            // HX711 故障但有距离数据，标记重量为错误
            snprintf((char *)g_tx_buff, sizeof(g_tx_buff), "R:ERR W:ERR D:%umm\r\n", distance_mm);
        } else if (distance_valid) {
            snprintf((char *)g_tx_buff, sizeof(g_tx_buff), "R:%u W:%.2fg D:%umm\r\n", raw, weight, distance_mm);
        } else {
            snprintf((char *)g_tx_buff, sizeof(g_tx_buff), "R:%u W:%.2fg D:ERR\r\n", raw, weight);
        }
        app_report_line((char *)g_tx_buff);

        // ===== 每 60 帧 (约 30 秒) 输出一次统计日志 =====
        if (g_frame_count % 60 == 0) {
            snprintf((char *)g_tx_buff, sizeof(g_tx_buff),
                ">>>> [STATS] frames=%u hx711_err=%u tof_err=%u tare=%u calib=%u <<<<\r\n",
                g_frame_count, g_hx711_err_count, g_tof_err_count,
                g_tare_cmd_count, g_calib_cmd_count);
            app_report_line((char *)g_tx_buff);
        }

        (void)uapi_watchdog_kick();
        osal_mdelay(500);
        loop_count++;
    }
    return 0;
}

static void weight_entry(void)
{
    osal_task *task_handle = NULL;

    osal_kthread_lock();
    task_handle = osal_kthread_create(weight_task, NULL, "WeightTask", UART_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, UART_TASK_PRIO);
    }
    osal_kthread_unlock();
}

app_run(weight_entry);

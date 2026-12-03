
#include "dht20.h"
#include "scheduler.h"
#include "main.h"




/*
 * dht20.c - cảm biến nhiệt độ, độ ẩm DHT20 qua I2C1. Địa chỉ 7-bit 0x38 (HAL cần dịch trái 1 bit).
 * Trình tự: gửi {0xAC,0x33,0x00} -> chờ >= 80 ms -> đọc 7 byte [status, H(20b), T(20b), CRC].
 * RH[%] = raw_h / 2^20 * 100 ;  T[C] = raw_t / 2^20 * 200 - 50.
 */



extern I2C_HandleTypeDef hi2c1;

#define DHT20_ADDR        (0x38 << 1) // địa chỉ i2c 0x38, HAL cần dịch trái 1 bit
#define DHT20_WAIT_TICKS  10        //10 tick = 100 ms, đọc cách nhau 100 ms, không đọc liên tục
#define I2C_TIMEOUT_MS    10

static uint8_t valid = 0;          // 1 -> có dữ liệu đo hợp lệ, 0: chưa có hoặc dữ liệu đã mất
static float   last_t = 0, last_h = 0; // nhiệt độ và độ ẩm hợp lệ gần nhất
static uint8_t fail_cnt = 0;       // số lần đọc hoặc đo liên tiếp không thành công
static uint8_t collect_pending = 0; // 1->  đang chờ tác vụ đọc dữ liệu sau khi gửi lệnh đo


uint8_t dht20_init(void)
{
    uint8_t cmd = 0x71, st = 0;
    valid = 0; fail_cnt = 0; collect_pending = 0;
    if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_ADDR, &cmd, 1, I2C_TIMEOUT_MS) != HAL_OK) return 0;
    if (HAL_I2C_Master_Receive(&hi2c1, DHT20_ADDR, &st, 1, I2C_TIMEOUT_MS) != HAL_OK) return 0;
    return ((st & 0x18) == 0x18) ? 1 : 0;             /* bit 3 = đã hiệu chuẩn */
}


// tính toán mã CRC-8 để kiểm tra dữ liệu i2c 
uint8_t dht20_crc8(const uint8_t *data, uint8_t len)
{
    // Khởi tạo 0xFF, mỗi byte cho xor với CRC
    // dịch trái 8 lần, mỗi lần nếu bit là 1 thì cho xor với 0x31
    uint8_t crc = 0xFF;
    for (uint8_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t b = 0; b < 8; b++) {
            uint8_t high_bit_set = (crc & 0x80U) != 0U;
            crc <<= 1;
            if (high_bit_set) {
                crc ^= 0x31U;
            }
        } 
    }
    return crc;
}

uint8_t dht20_parse(const uint8_t raw[7], float *temp_c, float *humi_pct)
{
    uint32_t rh, rt;
    /* Dữ liệu có dạng [status][H20][T20][CRC].
     * - raw[0] bit 7 bằng 1 nghĩa là DHT20 đang bận.
     * - raw[6] là byte CRC-8 cho 6 byte đầu tiên. 
     * - raw[1..5] có 20 bit độ ẩm và 20 bit nhiệt độ.
    */
    if (raw[0] & 0x80) return 0;
    if (dht20_crc8(raw, 6) != raw[6]) return 0;
    /* Ghép 20 bit độ ẩm từ raw[1..3], 20 bit nhiệt độ từ raw[3..5]. */
    rh = ((uint32_t)raw[1] << 12)
       | ((uint32_t)raw[2] << 4)
       | ((uint32_t)raw[3] >> 4);

    rt = ((uint32_t)(raw[3] & 0x0FU) << 16)
       | ((uint32_t)raw[4] << 8)
       | (uint32_t)raw[5];
    /* Công thức DHT20: RH = rh/1048576*100%; T = rt/1048576*200 - 50C. */
    *humi_pct = (float)rh * 100.0f / 1048576.0f;
    *temp_c   = (float)rt * 200.0f / 1048576.0f - 50.0f;
    return 1;
}


/* one-shot: chạy 100 ms sau khi gửi lệnh đo */
static void dht20_collect(void)
{
    uint8_t raw[7]; float t, h;
    collect_pending = 0;
    if (HAL_I2C_Master_Receive(&hi2c1, DHT20_ADDR, raw, 7, I2C_TIMEOUT_MS) == HAL_OK && dht20_parse(raw, &t, &h)) {
        last_t = t; last_h = h; valid = 1; fail_cnt = 0;
    } else if (++fail_cnt >= 3) {
        valid = 0;                                   
    }
}

void dht20_trigger(void)
{
    uint8_t cmd[3] = { 0xAC, 0x33, 0x00 };
    if (collect_pending) return;

    if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_ADDR, cmd, 3, I2C_TIMEOUT_MS) == HAL_OK) {
        if (SCH_Add_Task(dht20_collect, DHT20_WAIT_TICKS, 0) != SCH_NO_TASK_ID) {
            collect_pending = 1;
            return;
        }
    }

    if (++fail_cnt >= 3U) valid = 0;
}

uint8_t dht20_get(float *temp_c, float *humi_pct)
{
    if (!valid) return 0;
    *temp_c = last_t; *humi_pct = last_h;
    return 1;
}

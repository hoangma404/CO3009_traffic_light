#ifndef DHT20_H
#define DHT20_H
#include <stdint.h>

uint8_t dht20_init(void);                      
void    dht20_trigger(void); // task chu kỳ (vd 2 s) -> gửi lệnh đo, hẹn one-shot sau 100 ms để đọc kết quả.
uint8_t dht20_get(float *temp_c, float *humi_pct);  // lấy giá trị đo hợp lệ gần nhất. trả 1 nếu dữ liệu hợp lệ


// tính mã CRC-8 để kiểm tra dữ liệu i2c có sai hoặc nhiễu không.
uint8_t dht20_crc8(const uint8_t *data, uint8_t len);

/* kiểm tra trạng thái busy và CRC-8 của dht20
 * ghép 20 bit độ ẩm và 20 bit nhiệt độ, đổi sang %H và độ C
 * trả 1 nếu dữ liệu hợp lệ, 0 nếu busy hoặc CRC-8 sai
*/
uint8_t dht20_parse(const uint8_t raw[7], float *temp_c, float *humi_pct);
#endif

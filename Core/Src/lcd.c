#include "lcd.h"
#include "main.h"

extern I2C_HandleTypeDef hi2c1;

#define LCD_I2C_ADDR   0x21            
#define LCD_ADDR       (LCD_I2C_ADDR << 1)
#define LCD_RS 0x01
#define LCD_EN 0x04
#define LCD_BL 0x08
#define I2C_TIMEOUT_MS 10

static void lcd_tx(uint8_t *buf, uint16_t n) { 
    HAL_I2C_Master_Transmit(&hi2c1, LCD_ADDR, buf, n, I2C_TIMEOUT_MS); 
}

static void lcd_write_nibble_init(uint8_t nib)       
{
    uint8_t nibble_data = (uint8_t)(nib & 0xF0U);
    // LCD chốt nibble ở cạnh xuống của EN: gửi một lần bật rồi một lần tắt
    uint8_t d[2] = {
        (uint8_t)(nibble_data | LCD_BL | LCD_EN), // EN bật
        (uint8_t)(nibble_data | LCD_BL)           // EN tắt
    };
    lcd_tx(d, 2);
}

static void lcd_cmd(uint8_t c)
{
    uint8_t high_nibble = (uint8_t)(c & 0xF0U);
    uint8_t low_nibble = (uint8_t)((c << 4) & 0xF0U);

    // Gửi nibble cao trước, rồi nibble thấp; mỗi nibble có một xung EN
    uint8_t d[4] = {
        (uint8_t)(high_nibble | LCD_BL | LCD_EN), // Nibble cao, EN bật
        (uint8_t)(high_nibble | LCD_BL),           // Nibble cao, EN tắt
        (uint8_t)(low_nibble | LCD_BL | LCD_EN),   // Nibble thấp, EN bật
        (uint8_t)(low_nibble | LCD_BL)             // Nibble thấp, EN tắt
    };
    lcd_tx(d, 4);
}

void lcd_init(void)
{
    HAL_Delay(50);                       // chờ LCD sẵn sàng sau khi cấp nguồn 
    lcd_write_nibble_init(0x30); HAL_Delay(5);
    lcd_write_nibble_init(0x30); HAL_Delay(1);
    lcd_write_nibble_init(0x30); HAL_Delay(1);
    lcd_write_nibble_init(0x20); HAL_Delay(1);     // chuyển sang chế độ 4-bit
    lcd_cmd(0x28);                        // 4-bit, 2 dòng, font 5x8
    lcd_cmd(0x0C);                        // bật hiển thị, tắt con trỏ
    lcd_cmd(0x06);                        // tự tăng địa chỉ
    lcd_clear();
}

void lcd_clear(void)
{
    lcd_cmd(0x01);
    HAL_Delay(2);                         // lệnh clear cần ~1.5 ms
}

void lcd_set_cursor(uint8_t row, uint8_t col)
{
    lcd_cmd((uint8_t)(0x80 | ((row ? 0x40 : 0x00) + col)));
}

// gom toàn bộ chuỗi vào một lần truyền I2C để giảm thời gian chiếm bus 
static void lcd_data_burst(const char *s, uint8_t n)
{
    uint8_t buf[4 * LCD_COLS * 2]; uint16_t k = 0;
    for (uint8_t i = 0; i < n; i++) {
        uint8_t c = (uint8_t)s[i];
        buf[k++] = (uint8_t)((c & 0xF0) | LCD_BL | LCD_RS | LCD_EN);
        buf[k++] = (uint8_t)((c & 0xF0) | LCD_BL | LCD_RS);
        buf[k++] = (uint8_t)(((c << 4) & 0xF0) | LCD_BL | LCD_RS | LCD_EN);
        buf[k++] = (uint8_t)(((c << 4) & 0xF0) | LCD_BL | LCD_RS);
    }
    if (k) lcd_tx(buf, k);
}

void lcd_print(const char *str)
{
    uint8_t n = 0;
    while (str[n] && n < 2 * LCD_COLS) n++;
    lcd_data_burst(str, n);
}

void lcd_print_line(uint8_t row, const char *str)
{
    char line[LCD_COLS]; uint8_t i = 0;
    while (i < LCD_COLS && str[i]) { line[i] = str[i]; i++; }
    while (i < LCD_COLS) line[i++] = ' ';
    lcd_set_cursor(row, 0);
    lcd_data_burst(line, LCD_COLS);
}

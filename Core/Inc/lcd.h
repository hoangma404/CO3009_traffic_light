#ifndef LCD_H
#define LCD_H
#include <stdint.h>
// Quy ước hiển thị: dòng 0 = chế độ/trạng thái (B), 
// dòng 1 = nhiệt độ, độ ẩm (env_display). */
#define LCD_COLS 16
void lcd_init(void);                                
void lcd_clear(void);                               
void lcd_set_cursor(uint8_t row, uint8_t col);
void lcd_print(const char *str);
void lcd_print_line(uint8_t row, const char *str);    // ghi đè cả dòng, nếu str ngắn hơn LCD_COLS thì điền khoảng trắng
#endif

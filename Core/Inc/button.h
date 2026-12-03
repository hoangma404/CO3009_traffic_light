#ifndef BUTTON_H
#define BUTTON_H
#include <stdint.h>
#define NO_OF_BUTTONS 5     // 0:D7(BTN_1)  1:D8(BTN_2)  2:D9(BTN_3)  3:D10(BTN_4)  4:USER(PC13)
void    button_init(void);
void    button_reading(void);
uint8_t isButtonPressed(uint8_t i);        // 1 đúng một lần cho mỗi lần nhấn (tự xóa cờ) 
uint8_t isButtonLongPressed(uint8_t i);    // 1 khi đang giữ nút đủ lâu (BUTTON_LONG_MS) 
void    button_clear_flags(void);          // xóa mọi cờ chờ xử lý - gọi khi đổi chế độ 
#endif

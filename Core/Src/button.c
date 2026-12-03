#include "button.h"
#include "main.h"


/*
 * button.c : đọc nút mỗi 10 ms, chống dội, phát hiện nhấn và nhấn giữ.
 * Chống dội: mức logic phải ổn định liên tiếp DEBOUNCE_TICKS lần đọc mới được chấp nhận.
 */



#define DEBOUNCE_TICKS   3          // ổn định 30ms
#define BUTTON_LONG_MS   1000
#define LONG_TICKS       (BUTTON_LONG_MS / 10)
#define BTN_EXT_ACTIVE   GPIO_PIN_RESET
#define BTN_USER_ACTIVE  GPIO_PIN_RESET     // nút USER PC13 trên mạch 

typedef struct { 
    GPIO_TypeDef *port; 
    uint16_t pin; 
    GPIO_PinState active; 
} BtnCfg;

static const BtnCfg cfg[NO_OF_BUTTONS] = {
    { BTN_1_GPIO_Port, BTN_1_Pin, BTN_EXT_ACTIVE },
    { BTN_2_GPIO_Port, BTN_2_Pin, BTN_EXT_ACTIVE },
    { BTN_3_GPIO_Port, BTN_3_Pin, BTN_EXT_ACTIVE },
    { BTN_4_GPIO_Port, BTN_4_Pin, BTN_EXT_ACTIVE },
    { B1_GPIO_Port,    B1_Pin,    BTN_USER_ACTIVE },
};

static uint8_t  last_raw[NO_OF_BUTTONS];       // mức logic thô ở lần đọc trước
static uint8_t  same_cnt[NO_OF_BUTTONS];       // số lần đọc liên tiếp giữ cùng mức
static uint8_t  stable[NO_OF_BUTTONS];          // trạng thái đã ổn định (0: thả, 1: nhấn)
static uint8_t  pressed_flag[NO_OF_BUTTONS];    // cờ báo một lần khi có cạnh nhấn
static uint8_t  long_flag[NO_OF_BUTTONS];       // cờ báo nút đang được giữ đủ thời gian
static uint16_t hold_cnt[NO_OF_BUTTONS];        // bộ đếm số tick khi nút ở trạng thái ổn định

// khởi tạo trạng thái nút
void button_init(void)
{
    for (uint8_t i = 0; i < NO_OF_BUTTONS; i++) {
        last_raw[i] = 0; 
        same_cnt[i] = 0; 
        stable[i] = 0;
        pressed_flag[i] = 0; 
        long_flag[i] = 0; 
        hold_cnt[i] = 0;
    }
}

// đọc trạng thái nút
void button_reading(void)
{
    for (uint8_t i = 0; i < NO_OF_BUTTONS; i++) {
        uint8_t raw = (HAL_GPIO_ReadPin(cfg[i].port, cfg[i].pin) == cfg[i].active) ? 1 : 0;

        if (raw == last_raw[i]) {
            if (same_cnt[i] < DEBOUNCE_TICKS) same_cnt[i]++;
            if (same_cnt[i] >= DEBOUNCE_TICKS && stable[i] != raw) {   // mức mới đã ổn định
                stable[i] = raw;
                hold_cnt[i] = 0;
                if (raw) pressed_flag[i] = 1;                          // cạnh nhấn
                else     long_flag[i] = 0;                             // nhả nút
            }
        } else {
            last_raw[i] = raw;
            same_cnt[i] = 1;
        }

        if (stable[i]) {                                               // đang giữ
            if (hold_cnt[i] < LONG_TICKS) hold_cnt[i]++;
            if (hold_cnt[i] >= LONG_TICKS) long_flag[i] = 1;
        }
    }
}

uint8_t isButtonPressed(uint8_t i)
{
    if (i >= NO_OF_BUTTONS || !pressed_flag[i]) return 0;
    pressed_flag[i] = 0;                       // xóa cờ sau khi xử lý -> không nhận nhiều lần
    return 1;
}

uint8_t isButtonLongPressed(uint8_t i)
{
    return (i < NO_OF_BUTTONS) ? long_flag[i] : 0;
}

void button_clear_flags(void)
{
    for (uint8_t i = 0; i < NO_OF_BUTTONS; i++) pressed_flag[i] = 0;
}

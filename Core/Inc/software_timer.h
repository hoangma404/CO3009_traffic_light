#ifndef SOFTWARE_TIMER_H
#define SOFTWARE_TIMER_H
#include <stdint.h>
#define NO_OF_TIMERS 5
extern uint8_t timer_flag[NO_OF_TIMERS];
void setTimer(uint8_t idx, uint32_t duration_ms);
void clearTimer(uint8_t idx);
uint32_t timer_remaining_ms(uint8_t idx);
void timer_run(void);
#endif

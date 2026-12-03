#include "software_timer.h"
#include "global.h"

static uint32_t remaining[NO_OF_TIMERS];
uint8_t timer_flag[NO_OF_TIMERS];

void setTimer(uint8_t idx, uint32_t duration_ms)
{
    if (idx >= NO_OF_TIMERS) return;
    remaining[idx] = duration_ms / TICK_MS + (duration_ms % TICK_MS != 0U);
    timer_flag[idx] = (duration_ms == 0U);
}

void clearTimer(uint8_t idx)
{
    if (idx >= NO_OF_TIMERS) return;
    remaining[idx] = 0U;
    timer_flag[idx] = 0U;
}

uint32_t timer_remaining_ms(uint8_t idx)
{
    if (idx >= NO_OF_TIMERS || timer_flag[idx]) return 0U;
    return remaining[idx] * TICK_MS;
}

void timer_run(void)
{
    for (uint8_t i = 0; i < NO_OF_TIMERS; ++i) {
        if (remaining[i] > 0U && --remaining[i] == 0U) {
            timer_flag[i] = 1U;
        }
    }
}

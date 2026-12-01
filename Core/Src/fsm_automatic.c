#include "fsm_automatic.h"
#include "button.h"
#include "traffic_light.h"
#include "software_timer.h"
#include "lcd.h"
#include <stdio.h>

static FsmStatus displayed_phase = INIT;
static uint32_t displayed_r1_s = UINT32_MAX;
static uint32_t displayed_r2_s = UINT32_MAX;

static uint32_t seconds_ceil(uint32_t ms)
{
    return (ms + 999U) / 1000U;
}

static void update_countdown(void)
{
    uint32_t remaining_ms = timer_remaining_ms(0U);
    uint32_t r1_s, r2_s;
    char line[17];

    switch (status) {
    case AUTO_RED1_GREEN2:
        r1_s = seconds_ceil(remaining_ms + time_yellow);
        r2_s = seconds_ceil(remaining_ms);
        break;
    case AUTO_RED1_YELLOW2:
        r1_s = r2_s = seconds_ceil(remaining_ms);
        break;
    case AUTO_GREEN1_RED2:
        r1_s = seconds_ceil(remaining_ms);
        r2_s = seconds_ceil(remaining_ms + time_yellow);
        break;
    case AUTO_YELLOW1_RED2:
        r1_s = r2_s = seconds_ceil(remaining_ms);
        break;
    default:
        return;
    }

    if (displayed_phase == status && displayed_r1_s == r1_s && displayed_r2_s == r2_s) return;
    displayed_phase = status;
    displayed_r1_s = r1_s;
    displayed_r2_s = r2_s;

    switch (status) {
    case AUTO_RED1_GREEN2:
        snprintf(line, sizeof line, "AUTO R1:%02lu G2:%02lu", (unsigned long)r1_s, (unsigned long)r2_s);
        break;
    case AUTO_RED1_YELLOW2:
        snprintf(line, sizeof line, "AUTO R1:%02lu Y2:%02lu", (unsigned long)r1_s, (unsigned long)r2_s);
        break;
    case AUTO_GREEN1_RED2:
        snprintf(line, sizeof line, "AUTO G1:%02lu R2:%02lu", (unsigned long)r1_s, (unsigned long)r2_s);
        break;
    default:
        snprintf(line, sizeof line, "AUTO Y1:%02lu R2:%02lu", (unsigned long)r1_s, (unsigned long)r2_s);
        break;
    }
    lcd_set_cursor(0U, 0U);
    lcd_print(line);
}

static void enter_phase(FsmStatus phase)
{
    status = phase;
    switch (phase) {
    case AUTO_RED1_GREEN2:
        traffic_set(1, LIGHT_RED);
        traffic_set(2, LIGHT_GREEN);
        setTimer(0, time_green);
        break;
    case AUTO_RED1_YELLOW2:
        traffic_set(1, LIGHT_RED);
        traffic_set(2, LIGHT_YELLOW);
        setTimer(0, time_yellow);
        break;
    case AUTO_GREEN1_RED2:
        traffic_set(2, LIGHT_RED);
        traffic_set(1, LIGHT_GREEN);
        setTimer(0, time_green);
        break;
    case AUTO_YELLOW1_RED2:
        traffic_set(2, LIGHT_RED);
        traffic_set(1, LIGHT_YELLOW);
        setTimer(0, time_yellow);
        break;
    default:
        break;
    }
    displayed_phase = INIT;
    update_countdown();
}

void fsm_automatic_run(void)
{
    if (mode != MODE_AUTOMATIC) return;
    if (status == INIT) {
        clearTimer(0);
        lcd_clear();
        enter_phase(AUTO_RED1_GREEN2);
        return;
    }

    uint8_t change_mode = isButtonPressed(0);
    (void)isButtonPressed(1);
    (void)isButtonPressed(2);
    (void)isButtonPressed(3);
    (void)isButtonPressed(4);
    if (change_mode) {
        clearTimer(0);
        mode = MODE_MANUAL;
        status = MAN_INIT;
        return;
    }
    if (!timer_flag[0]) {
        update_countdown();
        return;
    }
    switch (status) {
    case AUTO_RED1_GREEN2: enter_phase(AUTO_RED1_YELLOW2); break;
    case AUTO_RED1_YELLOW2: enter_phase(AUTO_GREEN1_RED2); break;
    case AUTO_GREEN1_RED2: enter_phase(AUTO_YELLOW1_RED2); break;
    case AUTO_YELLOW1_RED2: enter_phase(AUTO_RED1_GREEN2); break;
    default: enter_phase(AUTO_RED1_GREEN2); break;
    }
}

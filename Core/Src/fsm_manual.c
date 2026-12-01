#include "fsm_manual.h"
#include "button.h"
#include "traffic_light.h"
#include "software_timer.h"
#include "lcd.h"

static void enter_phase(FsmStatus phase)
{
    status = phase;
    lcd_set_cursor(0, 0);
    switch (phase) {
    case MAN_RED1_GREEN2:
        traffic_set(1, LIGHT_RED);
        traffic_set(2, LIGHT_GREEN);
        lcd_print("MAN R1/G2       ");
        break;
    case MAN_RED1_YELLOW2:
        traffic_set(1, LIGHT_RED);
        traffic_set(2, LIGHT_YELLOW);
        lcd_print("MAN R1/Y2       ");
        break;
    case MAN_GREEN1_RED2:
        traffic_set(2, LIGHT_RED);
        traffic_set(1, LIGHT_GREEN);
        lcd_print("MAN G1/R2       ");
        break;
    case MAN_YELLOW1_RED2:
        traffic_set(2, LIGHT_RED);
        traffic_set(1, LIGHT_YELLOW);
        lcd_print("MAN Y1/R2       ");
        break;
    default:
        break;
    }
}

void fsm_manual_run(void)
{
    if (mode != MODE_MANUAL) return;
    if (status == MAN_INIT) {
        clearTimer(0);
        lcd_clear();
        enter_phase(MAN_RED1_GREEN2);
        return;
    }

    uint8_t change_mode = isButtonPressed(0);
    uint8_t advance = isButtonPressed(1);
    (void)isButtonPressed(2);
    (void)isButtonPressed(3);
    (void)isButtonPressed(4);
    if (change_mode) {
        clearTimer(0);
        mode = MODE_TUNING;
        status = INIT;
        return;
    }
    if (!advance) return;
    switch (status) {
    case MAN_RED1_GREEN2: enter_phase(MAN_RED1_YELLOW2); break;
    case MAN_RED1_YELLOW2: enter_phase(MAN_GREEN1_RED2); break;
    case MAN_GREEN1_RED2: enter_phase(MAN_YELLOW1_RED2); break;
    case MAN_YELLOW1_RED2: enter_phase(MAN_RED1_GREEN2); break;
    default: enter_phase(MAN_RED1_GREEN2); break;
    }
}

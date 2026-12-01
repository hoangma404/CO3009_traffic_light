#include "fsm_tuning.h"
#include "traffic_light.h"
#include "software_timer.h"
#include "button.h"
#include "lcd.h"
#include <stdio.h>

enum {
    GREEN_MIN_SECONDS = 2,
    YELLOW_MIN_SECONDS = 1,
    MAX_SECONDS = 99
};
static uint32_t red_s, green_s, yellow_s;

static uint32_t *selected(void)
{
    if (status == TUNE_RED) return &red_s;
    if (status == TUNE_GREEN) return &green_s;
    return &yellow_s;
}

static void show_selected_color(void)
{
    LightColor color = status == TUNE_RED ? LIGHT_RED :
                       status == TUNE_GREEN ? LIGHT_GREEN : LIGHT_YELLOW;
    traffic_set_tuning_color(color);
}

static void adjust_selected(uint8_t increase)
{
    if (status == TUNE_RED) {
        uint32_t min_red = GREEN_MIN_SECONDS + yellow_s;
        if (increase) {
            if (red_s < MAX_SECONDS) ++red_s;
            green_s = red_s - yellow_s;
        } else if (red_s > min_red) {
            --red_s;
            green_s = red_s - yellow_s;
        } else if (yellow_s > YELLOW_MIN_SECONDS) {
            --yellow_s;
            red_s = green_s + yellow_s;
        }
    } else if (status == TUNE_GREEN) {
        uint32_t max_green = MAX_SECONDS - yellow_s;
        if (increase) {
            if (green_s < max_green) ++green_s;
        } else if (green_s > GREEN_MIN_SECONDS) {
            --green_s;
        }
        red_s = green_s + yellow_s;
    } else {
        uint32_t max_yellow = MAX_SECONDS - green_s;
        if (increase) {
            if (yellow_s < max_yellow) ++yellow_s;
        } else if (yellow_s > YELLOW_MIN_SECONDS) {
            --yellow_s;
        }
        red_s = green_s + yellow_s;
    }
}

static void show_value(void)
{
    char line[17];
    const char *name = status == TUNE_RED ? "RED" :
                       status == TUNE_GREEN ? "GREEN" : "YELLOW";
    show_selected_color();
    snprintf(line, sizeof line, "%-5s %2lu s", name, (unsigned long)*selected());
    lcd_set_cursor(0, 0);
    lcd_print("TUNING          ");
    lcd_set_cursor(1, 0);
    lcd_print("                ");
    lcd_set_cursor(1, 0);
    lcd_print(line);
}

static uint8_t save_and_return_to_auto(void)
{
    if (green_s < GREEN_MIN_SECONDS || green_s > MAX_SECONDS ||
        yellow_s < YELLOW_MIN_SECONDS || yellow_s > MAX_SECONDS ||
        red_s > MAX_SECONDS || red_s != green_s + yellow_s) {
        lcd_set_cursor(0, 0);
        lcd_print("ERR: G>=2 R<=99 ");
        return 0U;
    }

    time_red = red_s * 1000U;
    time_green = green_s * 1000U;
    time_yellow = yellow_s * 1000U;
    clearTimer(0U);
    button_clear_flags();
    mode = MODE_AUTOMATIC;
    status = INIT;
    return 1U;
}

void fsm_tuning_run(void)
{
    if (mode != MODE_TUNING) return;
    if (status == INIT) {
        clearTimer(0);
        traffic_set(1, LIGHT_RED);
        traffic_set(2, LIGHT_RED);
        red_s = time_red / 1000U;
        green_s = time_green / 1000U;
        yellow_s = time_yellow / 1000U;
        status = TUNE_RED;
        lcd_clear();
        show_value();
        return;
    }

    uint8_t exit_tuning = isButtonPressed(0);
    uint8_t select = isButtonPressed(1);
    uint8_t increase = isButtonPressed(2);
    uint8_t decrease = isButtonPressed(3);
    uint8_t save = isButtonPressed(4);
    if (exit_tuning || save) {
        (void)save_and_return_to_auto();
    } else if (select) {
        status = status == TUNE_RED ? TUNE_GREEN :
                 status == TUNE_GREEN ? TUNE_YELLOW : TUNE_RED;
        show_value();
    } else if (increase != decrease) {
        adjust_selected(increase);
        show_value();
    }
}

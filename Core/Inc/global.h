#ifndef GLOBAL_H
#define GLOBAL_H
#include <stdint.h>

typedef enum { LIGHT_OFF = 0, LIGHT_RED, LIGHT_GREEN, LIGHT_YELLOW } LightColor;

typedef enum { MODE_AUTOMATIC = 0, MODE_MANUAL, MODE_TUNING } SystemMode;

typedef enum {
    INIT = 0,
    AUTO_RED1_GREEN2, AUTO_RED1_YELLOW2, AUTO_GREEN1_RED2, AUTO_YELLOW1_RED2,
    MAN_INIT, MAN_RED1_GREEN2, MAN_RED1_YELLOW2, MAN_GREEN1_RED2, MAN_YELLOW1_RED2,
    TUNE_RED, TUNE_GREEN, TUNE_YELLOW
} FsmStatus;

extern SystemMode mode;
extern FsmStatus  status;
extern uint32_t   time_red, time_green, time_yellow; 
#define TICK_MS 10          
#endif

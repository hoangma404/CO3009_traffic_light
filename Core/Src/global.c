#include "global.h"

SystemMode mode = MODE_AUTOMATIC;
FsmStatus status = INIT;

uint32_t time_green = 3000U;
uint32_t time_yellow = 2000U;
uint32_t time_red   = 5000U;

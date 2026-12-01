#include "traffic_light.h"
#include "main.h"

#define R1_OFF   0
#define R1_RED   3
#define R1_GREEN 2
#define R1_YELLOW 1
#define R2_OFF   0
#define R2_RED   3
#define R2_GREEN 2
#define R2_YELLOW 1

#define VALID_MAP(o,r,g,a) ((o)>=0 && (o)<4 && (r)>=0 && (r)<4 && (g)>=0 && (g)<4 && (a)>=0 && (a)<4 && (o)!=(r) && (o)!=(g) && (o)!=(a) && (r)!=(g) && (r)!=(a) && (g)!=(a))
#if !VALID_MAP(R1_OFF,R1_RED,R1_GREEN,R1_YELLOW) || !VALID_MAP(R2_OFF,R2_RED,R2_GREEN,R2_YELLOW)
#error "Fill both measured traffic colour maps in traffic_light.c (0 to 3, each once)."
#endif

typedef struct {
    GPIO_TypeDef *port_a;
    uint16_t pin_a;
    GPIO_TypeDef *port_b;
    uint16_t pin_b;
    uint8_t code[4];
} Road;

static const Road roads[2] = {
    { TL1_A_GPIO_Port, TL1_A_Pin, TL1_B_GPIO_Port, TL1_B_Pin,
      { R1_OFF, R1_RED, R1_GREEN, R1_YELLOW } },
    { TL2_A_GPIO_Port, TL2_A_Pin, TL2_B_GPIO_Port, TL2_B_Pin,
      { R2_OFF, R2_RED, R2_GREEN, R2_YELLOW } }
};

static void write_color(const Road *road, LightColor color)
{
    uint8_t old_a = (road->port_a->ODR & road->pin_a) != 0U;
    uint8_t old_b = (road->port_b->ODR & road->pin_b) != 0U;
    uint8_t target = road->code[color];
    uint8_t a = target >> 1;
    uint8_t b = target & 1U;
    GPIO_PinState level_a = a ? GPIO_PIN_SET : GPIO_PIN_RESET;
    GPIO_PinState level_b = b ? GPIO_PIN_SET : GPIO_PIN_RESET;

    if (old_a != a && old_b != b &&
        (2U * a + old_b) == road->code[LIGHT_GREEN]) {
        HAL_GPIO_WritePin(road->port_b, road->pin_b, level_b);
        HAL_GPIO_WritePin(road->port_a, road->pin_a, level_a);
    } else {
        if (old_a != a) HAL_GPIO_WritePin(road->port_a, road->pin_a, level_a);
        if (old_b != b) HAL_GPIO_WritePin(road->port_b, road->pin_b, level_b);
    }
}

void traffic_set(uint8_t road, LightColor color)
{
    if (road < 1U || road > 2U || (unsigned)color > LIGHT_YELLOW) return;
    if (color == LIGHT_GREEN) write_color(&roads[2U - road], LIGHT_RED);
    write_color(&roads[road - 1U], color);
}

void traffic_set_tuning_color(LightColor color)
{
    if ((unsigned)color > LIGHT_YELLOW) return;
    write_color(&roads[0], color);
    write_color(&roads[1], color);
}

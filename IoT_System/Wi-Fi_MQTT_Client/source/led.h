
#ifndef LED_H
#define LED_H

#include "cyhal.h"
#include "cybsp.h"
#include <stdbool.h>

typedef enum
{
    LED_COLOR_OFF,
    LED_COLOR_RED,
    LED_COLOR_GREEN,
    LED_COLOR_BLUE,
    LED_COLOR_WHITE
} led_color_t;

cy_rslt_t led_init(void);
cy_rslt_t led_set_color(led_color_t color);
void led_off(void);

#endif


#include "led.h"

static cyhal_gpio_t led_red_pin = CYBSP_LED_RGB_RED;
static cyhal_gpio_t led_green_pin = CYBSP_LED_RGB_GREEN;
static cyhal_gpio_t led_blue_pin = CYBSP_LED_RGB_BLUE;

cy_rslt_t led_init(void)
{
    cy_rslt_t result;

    result = cyhal_gpio_init(
        led_red_pin,
        CYHAL_GPIO_DIR_OUTPUT,
        CYHAL_GPIO_DRIVE_STRONG,
        CYBSP_LED_STATE_OFF
    );

    if (result != CY_RSLT_SUCCESS)
        return result;

    result = cyhal_gpio_init(
        led_green_pin,
        CYHAL_GPIO_DIR_OUTPUT,
        CYHAL_GPIO_DRIVE_STRONG,
        CYBSP_LED_STATE_OFF
    );

    if (result != CY_RSLT_SUCCESS)
        return result;

    result = cyhal_gpio_init(
        led_blue_pin,
        CYHAL_GPIO_DIR_OUTPUT,
        CYHAL_GPIO_DRIVE_STRONG,
        CYBSP_LED_STATE_OFF
    );

    if (result != CY_RSLT_SUCCESS)
        return result;

    return CY_RSLT_SUCCESS;
}

cy_rslt_t led_set_color(led_color_t color)
{
    bool red = false;
    bool green = false;
    bool blue = false;

    switch (color)
    {
        case LED_COLOR_RED:
            red = true;
            break;

        case LED_COLOR_GREEN:
            green = true;
            break;

        case LED_COLOR_BLUE:
            blue = true;
            break;

        case LED_COLOR_WHITE:
            red = true;
            green = true;
            blue = true;
            break;

        case LED_COLOR_OFF:
        default:
            break;
    }

    cyhal_gpio_write(
        led_red_pin,
        red ? CYBSP_LED_STATE_ON : CYBSP_LED_STATE_OFF
    );

    cyhal_gpio_write(
        led_green_pin,
        green ? CYBSP_LED_STATE_ON : CYBSP_LED_STATE_OFF
    );

    cyhal_gpio_write(
        led_blue_pin,
        blue ? CYBSP_LED_STATE_ON : CYBSP_LED_STATE_OFF
    );

    return CY_RSLT_SUCCESS;
}

void led_off(void)
{
    (void)led_set_color(LED_COLOR_OFF);
}

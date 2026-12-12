
#include "temperature.h"

#include "cyhal.h"
#include "cy8ckit_028_epd_pins.h"
#include "mtb_thermistor_ntc_gpio.h"

static cyhal_adc_t temperature_adc;
static mtb_thermistor_ntc_gpio_t thermistor;

static mtb_thermistor_ntc_gpio_cfg_t thermistor_cfg =
{
    .r_ref = CY8CKIT_028_EPD_THERM_R_REF,
    .b_const = CY8CKIT_028_EPD_THERM_B_CONST,
    .r_infinity = CY8CKIT_028_EPD_THERM_R_INFINITY
};

static bool temperature_initialized = false;

cy_rslt_t temperature_init(void)
{
    cy_rslt_t result;

    result = cyhal_adc_init(
        &temperature_adc,
        CY8CKIT_028_EPD_PIN_THERM_OUT1,
        NULL
    );

    if (result != CY_RSLT_SUCCESS)
    {
        return result;
    }

    result = mtb_thermistor_ntc_gpio_init(
        &thermistor,
        &temperature_adc,
        CY8CKIT_028_EPD_PIN_THERM_GND,
        CY8CKIT_028_EPD_PIN_THERM_VDD,
        CY8CKIT_028_EPD_PIN_THERM_OUT1,
        &thermistor_cfg,
        MTB_THERMISTOR_NTC_WIRING_VIN_R_NTC_GND
    );

    if (result != CY_RSLT_SUCCESS)
    {
        cyhal_adc_free(&temperature_adc);
        return result;
    }

    temperature_initialized = true;

    return CY_RSLT_SUCCESS;
}

float temperature_read(void)
{
    if (!temperature_initialized)
    {
        return -999.0f;
    }

    return mtb_thermistor_ntc_gpio_get_temp(&thermistor);
}

void temperature_deinit(void)
{
    if (temperature_initialized)
    {
        mtb_thermistor_ntc_gpio_free(&thermistor);
        cyhal_adc_free(&temperature_adc);

        temperature_initialized = false;
    }
}

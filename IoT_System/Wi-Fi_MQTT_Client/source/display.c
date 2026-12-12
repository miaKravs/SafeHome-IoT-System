
#include "display.h"

#include "cyhal.h"
#include "cybsp.h"
#include "cy8ckit_028_epd_pins.h"

#include "mtb_e2271cs021.h"
#include "GUI.h"
#include "LCDConf.h"

#include <stdio.h>
#include <string.h>

static cyhal_spi_t display_spi;

static const mtb_e2271cs021_pins_t display_pins =
{
    .spi_mosi  = CY8CKIT_028_EPD_PIN_DISPLAY_SPI_MOSI,
    .spi_miso  = CY8CKIT_028_EPD_PIN_DISPLAY_SPI_MISO,
    .spi_sclk  = CY8CKIT_028_EPD_PIN_DISPLAY_SPI_SCLK,
    .spi_cs    = CY8CKIT_028_EPD_PIN_DISPLAY_CS,
    .reset     = CY8CKIT_028_EPD_PIN_DISPLAY_RST,
    .busy      = CY8CKIT_028_EPD_PIN_DISPLAY_BUSY,
    .discharge = CY8CKIT_028_EPD_PIN_DISPLAY_DISCHARGE,
    .enable    = CY8CKIT_028_EPD_PIN_DISPLAY_EN,
    .border    = CY8CKIT_028_EPD_PIN_DISPLAY_BORDER,
    .io_enable = CY8CKIT_028_EPD_PIN_DISPLAY_IOEN
};

static uint8_t previous_frame[PV_EINK_IMAGE_SIZE] = {0};
static uint8_t *current_frame = NULL;

static bool display_initialized = false;

cy_rslt_t display_init(void)
{
    cy_rslt_t result;

    result = cyhal_spi_init(
        &display_spi,
        display_pins.spi_mosi,
        display_pins.spi_miso,
        display_pins.spi_sclk,
        NC,
        NULL,
        8,
        CYHAL_SPI_MODE_00_MSB,
        false
    );

    if (result != CY_RSLT_SUCCESS)
    {
        return result;
    }

    result = cyhal_spi_set_frequency(
        &display_spi,
        20000000
    );

    if (result != CY_RSLT_SUCCESS)
    {
        return result;
    }

    result = mtb_e2271cs021_init(
        &display_pins,
        &display_spi
    );

    if (result != CY_RSLT_SUCCESS)
    {
        return result;
    }

    current_frame = (uint8_t *)LCD_GetDisplayBuffer();

    if (current_frame == NULL)
    {
        return CY_RSLT_TYPE_ERROR;
    }

    GUI_Init();

    GUI_SetTextMode(GUI_TM_NORMAL);
    GUI_SetBkColor(GUI_WHITE);
    GUI_SetColor(GUI_BLACK);

    display_initialized = true;

    return CY_RSLT_SUCCESS;
}

void display_update(
    float temperature,
    const char *motion,
    const char *light
)
{
    char temperature_text[32];

    if (!display_initialized)
    {
        return;
    }

    snprintf(
        temperature_text,
        sizeof(temperature_text),
        "%.2f C",
        temperature
    );

    GUI_Clear();

    GUI_SetBkColor(GUI_WHITE);
    GUI_SetColor(GUI_BLACK);

    GUI_SetFont(GUI_FONT_32B_1);
    GUI_DispStringAt("SMART ROOM", 10, 8);

    GUI_SetFont(GUI_FONT_16B_1);

    GUI_DispStringAt("TEMPERATURE:", 10, 55);
    GUI_DispStringAt(temperature_text, 10, 78);

    GUI_DispStringAt("MOTION:", 10, 108);
    GUI_DispStringAt((char *)motion, 105, 108);

    GUI_DispStringAt("LIGHT:", 10, 140);
    GUI_DispStringAt((char *)light, 105, 140);

    mtb_e2271cs021_show_frame(
        previous_frame,
        current_frame,
        MTB_E2271CS021_FULL_4STAGE,
        true
    );

    memcpy(
        previous_frame,
        current_frame,
        PV_EINK_IMAGE_SIZE
    );
}

/*******************************************************************************
* File Name:   main.c
*
* Description: This is the source code for MQTT Client Example for ModusToolbox.
*
* Related Document: See README.md
*
*******************************************************************************
* Copyright 2020-2025, Cypress Semiconductor Corporation (an Infineon company) or
* an affiliate of Cypress Semiconductor Corporation.  All rights reserved.
*
* This software, including source code, documentation and related
* materials ("Software") is owned by Cypress Semiconductor Corporation
* or one of its affiliates ("Cypress") and is protected by and subject to
* worldwide patent protection (United States and foreign),
* United States copyright laws and international treaty provisions.
* Therefore, you may use this Software only as provided in the license
* agreement accompanying the software package from which you
* obtained this Software ("EULA").
* If no EULA applies, Cypress hereby grants you a personal, non-exclusive,
* non-transferable license to copy, modify, and compile the Software
* source code solely for use in connection with Cypress's
* integrated circuit products.  Any reproduction, modification, translation,
* compilation, or representation of this Software except as specified
* above is prohibited without the express written permission of Cypress.
*
* Disclaimer: THIS SOFTWARE IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND,
* EXPRESS OR IMPLIED, INCLUDING, BUT NOT LIMITED TO, NONINFRINGEMENT, IMPLIED
* WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE. Cypress
* reserves the right to make changes to the Software without notice. Cypress
* does not assume any liability arising out of the application or use of the
* Software or any product or circuit described in the Software. Cypress does
* not authorize its products for use in any products where a malfunction or
* failure of the Cypress product may reasonably be expected to result in
* significant property damage, injury or death ("High Risk Product"). By
* including Cypress's product in a High Risk Product, the manufacturer
* of such system or application assumes all risk of such use and in doing
* so agrees to indemnify Cypress against all liability.
*******************************************************************************/

/* Header file includes */
#include "cyhal.h"
#include "cybsp.h"
#include "cy_retarget_io.h"

#include "mqtt_task.h"

#include "display.h"
#include "app_state.h"
#include "temperature.h"
#include "motion.h"
#include "led.h"

#include "FreeRTOS.h"
#include "task.h"
#include "cy_log.h"

/* Include serial flash library and QSPI memory configurations only for the
 * kits that require the Wi-Fi firmware to be loaded in external QSPI NOR flash.
 */
#if defined(CY_DEVICE_PSOC6A512K)
#include "cy_serial_flash_qspi.h"
#include "cycfg_qspi_memslot.h"
#endif

#define SENSOR_TASK_STACK_SIZE    (4096)
#define SENSOR_TASK_PRIORITY      (2)

/******************************************************************************
 * Function Name: main
 ******************************************************************************
 * Summary:
 *  System entrance point. This function initializes retarget IO, sets up 
 *  the MQTT client task, and then starts the RTOS scheduler.
 *
 * Parameters:
 *  void
 *
 * Return:
 *  int
 *
 ******************************************************************************/

static void sensor_task(void *arg)
{
    (void)arg;

    cy_rslt_t result;

    float temperature = 0.0f;
    float accel_x;
    float accel_y;
    float accel_z;

    motion_state_t motion = MOTION_IDLE;
    led_color_t current_led = LED_COLOR_OFF;

    bool display_ready = false;
    bool alarm_active = false;
    bool alarm_acknowledged = false;

    bool led_output_on = false;
    bool confirmation_active = false;
    bool confirmation_led_on = false;

    uint8_t confirmation_flashes = 0;

    TickType_t last_sensor_update = 0;
    TickType_t last_display_update = 0;
    TickType_t last_led_toggle = 0;

    const TickType_t sensor_interval = pdMS_TO_TICKS(500);
    const TickType_t led_interval = pdMS_TO_TICKS(250);
    const TickType_t display_interval = pdMS_TO_TICKS(10000);

    app_state_t state;

    printf("SafeHome: Initializing temperature sensor...\r\n");

    result = temperature_init();

    if (result != CY_RSLT_SUCCESS)
    {
        printf("Temperature initialization failed: 0x%08lX\r\n",
               (unsigned long)result);
        vTaskDelete(NULL);
        return;
    }

    printf("Temperature sensor initialized.\r\n");

    printf("Initializing BMI160...\r\n");

    result = motion_init();

    if (result != CY_RSLT_SUCCESS)
    {
        printf("BMI160 initialization failed: 0x%08lX\r\n",
               (unsigned long)result);
        vTaskDelete(NULL);
        return;
    }

    printf("BMI160 initialized.\r\n");

    printf("Initializing RGB LED...\r\n");

    result = led_init();

    if (result != CY_RSLT_SUCCESS)
    {
        printf("RGB LED initialization failed: 0x%08lX\r\n",
               (unsigned long)result);
        vTaskDelete(NULL);
        return;
    }

    led_off();

    printf("RGB LED initialized.\r\n");

    printf("Initializing E-Ink display...\r\n");

    result = display_init();

    if (result == CY_RSLT_SUCCESS)
    {
        display_ready = true;
        printf("E-Ink display initialized.\r\n");
    }
    else
    {
        printf("Display initialization failed: 0x%08lX\r\n",
               (unsigned long)result);
    }

    /* Initial SafeHome temperature threshold */
    app_state_set_temperature_limit(25.0f);

    app_state_update(
        0.0f,
        MOTION_IDLE,
        LED_COLOR_OFF,
        false
    );

    last_sensor_update =
        xTaskGetTickCount() - sensor_interval;

    last_display_update =
        xTaskGetTickCount() - display_interval;

    printf("SafeHome sensor task started.\r\n");
    printf("Temperature limit: 28.0 C\r\n");

    for (;;)
    {
        TickType_t now = xTaskGetTickCount();

        /* Read sensors every 500 ms */
        if ((now - last_sensor_update) >= sensor_interval)
        {
            last_sensor_update = now;

            temperature = temperature_read();

            result = motion_read(
                &accel_x,
                &accel_y,
                &accel_z
            );

            if (result == CY_RSLT_SUCCESS)
            {
                motion = motion_get_state();
            }
            else
            {
                motion = MOTION_IDLE;
                printf("BMI160 read error!\r\n");
            }

            app_state_get(&state);

            /* Automatically clear alarm when temperature returns to limit */
            if (temperature <= state.temperature_limit)
            {
                if (alarm_active)
                {
                    printf("SafeHome: Temperature returned to normal.\r\n");
                }

                alarm_active = false;
                alarm_acknowledged = false;
                confirmation_active = false;

                app_state_set_alarm_active(false);
            }
            /* Activate alarm if threshold is exceeded */
            else if (!alarm_active && !alarm_acknowledged)
            {
                alarm_active = true;

                app_state_set_alarm_active(true);

                printf("SafeHome: TEMPERATURE ALARM! %.2f C\r\n",
                       temperature);
            }

            /* Process confirmation request */
            if (app_state_take_alarm_ack_request())
            {
                if (alarm_active)
                {
                    alarm_active = false;
                    alarm_acknowledged = true;

                    confirmation_active = true;
                    confirmation_led_on = true;
                    confirmation_flashes = 2;

                    led_set_color(LED_COLOR_GREEN);

                    last_led_toggle = now;
                    led_output_on = true;

                    app_state_set_alarm_active(false);

                    printf("SafeHome: Alarm acknowledged.\r\n");
                }
            }

            app_state_get(&state);

            /* Update shared system state */
            app_state_update(
                temperature,
                motion,
                current_led,
                result == CY_RSLT_SUCCESS
            );

            printf(
                "Temperature: %.2f C | Motion: %s | Alarm: %s\r\n",
                temperature,
                motion == MOTION_IDLE ? "IDLE" : "DETECTED",
                alarm_active ? "ACTIVE" : "NORMAL"
            );
        }

        /* Handle green confirmation: exactly two flashes */
        if (confirmation_active &&
            (now - last_led_toggle >= led_interval))
        {
            last_led_toggle = now;

            if (confirmation_led_on)
            {
                led_off();
                confirmation_led_on = false;
                led_output_on = false;
            }
            else
            {
                confirmation_flashes--;

                if (confirmation_flashes > 0)
                {
                    led_set_color(LED_COLOR_GREEN);
                    confirmation_led_on = true;
                    led_output_on = true;
                }
                else
                {
                    confirmation_active = false;
                }
            }
        }

        /* Red blinking has the highest LED priority */
        if (!confirmation_active && alarm_active)
        {
            if ((now - last_led_toggle) >= led_interval)
            {
                last_led_toggle = now;
                led_output_on = !led_output_on;

                if (led_output_on)
                {
                    led_set_color(LED_COLOR_RED);
                }
                else
                {
                    led_off();
                }
            }

            current_led = LED_COLOR_RED;
        }
        /* Blue LED when motion is detected */
        else if (!confirmation_active && !alarm_active)
        {
            if (motion != MOTION_IDLE)
            {
                current_led = LED_COLOR_BLUE;
                led_set_color(LED_COLOR_BLUE);
                led_output_on = true;
            }
            else
            {
                current_led = LED_COLOR_OFF;
                led_off();
                led_output_on = false;
            }
        }

        /* Update shared LED and alarm state */
        app_state_get(&state);

        app_state_update(
            state.temperature,
            motion,
            current_led,
            state.sensor_ready
        );

        app_state_set_alarm_active(alarm_active);

        /* Update E-Ink display every 10 seconds */
        if (display_ready &&
            (now - last_display_update >= display_interval))
        {
            const char *motion_text =
                (motion == MOTION_IDLE) ? "IDLE" : "DETECTED";

            const char *light_text =
                alarm_active ? "RED ALARM" :
                (motion != MOTION_IDLE) ? "BLUE" : "OFF";

            display_update(
                temperature,
                motion_text,
                light_text
            );

            last_display_update = now;

            printf("SafeHome: Display updated.\r\n");
        }

        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

int main()
{
    cy_rslt_t result;

#if defined (CY_DEVICE_SECURE)
    cyhal_wdt_t wdt_obj;

    /* Clear watchdog timer so that it doesn't trigger a reset */
    result = cyhal_wdt_init(&wdt_obj, cyhal_wdt_get_max_timeout_ms());
    CY_ASSERT(CY_RSLT_SUCCESS == result);
    cyhal_wdt_free(&wdt_obj);
#endif /* #if defined (CY_DEVICE_SECURE) */
    /* Initialize the board support package. */
    
    result = cybsp_init();
    CY_ASSERT(CY_RSLT_SUCCESS == result);

    /* To avoid compiler warnings. */
    (void) result;

    /* Enable global interrupts. */
    __enable_irq();

    /* Initialize retarget-io to use the debug UART port. */
    cy_retarget_io_init(CYBSP_DEBUG_UART_TX, CYBSP_DEBUG_UART_RX,
                        CY_RETARGET_IO_BAUDRATE);
result = cy_log_init(CY_LOG_DEBUG, NULL, NULL);

printf("MQTT debug logging initialized: 0x%08lX\r\n",
       (unsigned long)result);
#if defined(CY_DEVICE_PSOC6A512K)
    /* Initialize the QSPI serial NOR flash with clock frequency of 50 MHz. */
    const uint32_t bus_frequency = 50000000lu;
    cy_serial_flash_qspi_init(smifMemConfigs[0], CYBSP_QSPI_D0, CYBSP_QSPI_D1,
                                  CYBSP_QSPI_D2, CYBSP_QSPI_D3, NC, NC, NC, NC,
                                  CYBSP_QSPI_SCK, CYBSP_QSPI_SS, bus_frequency);

    /* Enable the XIP mode to get the Wi-Fi firmware from the external flash. */
    cy_serial_flash_qspi_enable_xip(true);
#endif
    /* \x1b[2J\x1b[;H - ANSI ESC sequence to clear screen. */
    printf("\x1b[2J\x1b[;H");
    printf("===============================================================\n");
#if defined(COMPONENT_CM0P)
    printf("CE229889 - MQTT Client running on CM0+\n");
#endif

#if defined(COMPONENT_CM4)
    printf("CE229889 - MQTT Client running on CM4\n");
#endif

#if defined(COMPONENT_CM7)
    printf("CE229889 - MQTT Client running on CM7\n");
#endif
    printf("===============================================================\n\n");

/* Create the SafeHome sensor and display task. */
BaseType_t sensor_task_result = xTaskCreate(
    sensor_task,
    "Sensor Task",
    SENSOR_TASK_STACK_SIZE,
    NULL,
    SENSOR_TASK_PRIORITY,
    NULL
);

CY_ASSERT(sensor_task_result == pdPASS);
    /* Create the MQTT Client task. */
    xTaskCreate(mqtt_client_task, "MQTT Client task", MQTT_CLIENT_TASK_STACK_SIZE,
                NULL, MQTT_CLIENT_TASK_PRIORITY, NULL);

    /* Start the FreeRTOS scheduler. */
    vTaskStartScheduler();

    /* Should never get here. */
    CY_ASSERT(0);
}

/* [] END OF FILE */

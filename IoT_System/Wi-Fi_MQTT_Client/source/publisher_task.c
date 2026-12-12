/******************************************************************************
* File Name:   publisher_task.c
*
* Description: This file contains the task that sets up the user button GPIO 
*              for the publisher and publishes MQTT messages on the topic
*              'MQTT_PUB_TOPIC' to control a device that is actuated by the
*              subscriber task. The file also contains the ISR that notifies
*              the publisher task about the new device state to be published.
*
* Related Document: See README.md
*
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


#include <stdio.h>
#include <string.h>

#include "FreeRTOS.h"
#include "task.h"

#include "publisher_task.h"
#include "mqtt_task.h"
#include "mqtt_client_config.h"
#include "app_state.h"

/*******************************************************************************
* Configuration
*******************************************************************************/

#define SAFEHOME_TELEMETRY_TOPIC    "safehome/telemetry"
#define PUBLISH_INTERVAL_MS         (2000)

/*******************************************************************************
* Global Variables
*******************************************************************************/

TaskHandle_t publisher_task_handle = NULL;
QueueHandle_t publisher_task_q = NULL;

/*******************************************************************************
* Convert motion state to text
*******************************************************************************/

static const char *motion_to_string(motion_state_t motion)
{
    switch (motion)
    {
        case MOTION_IDLE:
            return "IDLE";

        case MOTION_SMALL:
            return "SMALL";

        case MOTION_LARGE:
            return "LARGE";

        default:
            return "UNKNOWN";
    }
}

/*******************************************************************************
* Convert LED color to text
*******************************************************************************/

static const char *led_to_string(led_color_t led)
{
    switch (led)
    {
        case LED_COLOR_OFF:
            return "OFF";

        case LED_COLOR_RED:
            return "RED";

        case LED_COLOR_GREEN:
            return "GREEN";

        case LED_COLOR_BLUE:
            return "BLUE";

        case LED_COLOR_WHITE:
            return "WHITE";

        default:
            return "UNKNOWN";
    }
}

/*******************************************************************************
* Publisher Task
*******************************************************************************/

void publisher_task(void *pvParameters)
{
    cy_rslt_t result;
    mqtt_task_cmd_t mqtt_task_cmd;

    app_state_t state;

    char payload[256];

    cy_mqtt_publish_info_t publish_info =
    {
        .qos = (cy_mqtt_qos_t)MQTT_MESSAGES_QOS,
        .topic = SAFEHOME_TELEMETRY_TOPIC,
        .topic_len = sizeof(SAFEHOME_TELEMETRY_TOPIC) - 1,
        .retain = false,
        .dup = false
    };

    (void)pvParameters;

    printf("\nSafeHome MQTT Publisher started.\n");

    while (true)
    {
        /* Get the latest SafeHome sensor state. */
        app_state_get(&state);

        
        /* Prepare telemetry JSON message. */
        snprintf(
            payload,
            sizeof(payload),
            "{"
            "\"temperature\":%.2f,"
            "\"temperature_limit\":%.2f,"
            "\"motion\":\"%s\","
            "\"led\":\"%s\","
            "\"sensor_ready\":%s,"
            "\"alarm_active\":%s"
            "}",
            (double)state.temperature,
            (double)state.temperature_limit,
            motion_to_string(state.motion),
            led_to_string(state.led),
            state.sensor_ready ? "true" : "false",
            state.alarm_active ? "true" : "false"
        );

        publish_info.payload = payload;
        publish_info.payload_len = strlen(payload);

        printf(
            "\nSafeHome: Publishing telemetry:\n%s\n",
            payload
        );

        /* Publish telemetry to MQTT broker. */
        result = cy_mqtt_publish(mqtt_connection, &publish_info);

        if (result != CY_RSLT_SUCCESS)
        {
            printf(
                "SafeHome: MQTT publish failed: 0x%08lX\n",
                (unsigned long)result
            );

            mqtt_task_cmd = HANDLE_MQTT_PUBLISH_FAILURE;

            if (mqtt_task_q != NULL)
            {
                xQueueSend(mqtt_task_q, &mqtt_task_cmd, 0);
            }
        }

        /* Wait before publishing the next telemetry message. */
        vTaskDelay(pdMS_TO_TICKS(PUBLISH_INTERVAL_MS));
    }
}

/* [] END OF FILE */

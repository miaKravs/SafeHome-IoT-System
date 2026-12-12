
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "cy_mqtt_api.h"
#include "cy_retarget_io.h"

#include "subscriber_task.h"
#include "mqtt_task.h"
#include "mqtt_client_config.h"

#include "app_state.h"

#define MAX_SUBSCRIBE_RETRIES             (3u)
#define MQTT_SUBSCRIBE_RETRY_INTERVAL_MS  (1000u)
#define SUBSCRIPTION_COUNT                (1u)
#define SUBSCRIBER_TASK_QUEUE_LENGTH      (5u)

TaskHandle_t subscriber_task_handle = NULL;
QueueHandle_t subscriber_task_q = NULL;

static cy_mqtt_subscribe_info_t subscribe_info =
{
    .qos = (cy_mqtt_qos_t)MQTT_MESSAGES_QOS,
    .topic = MQTT_SUB_TOPIC,
    .topic_len = sizeof(MQTT_SUB_TOPIC) - 1
};

static void subscribe_to_topic(void);
static void unsubscribe_from_topic(void);

void subscriber_task(void *pvParameters)
{
    subscriber_data_t subscriber_q_data;

    (void)pvParameters;

    subscriber_task_q = xQueueCreate(
        SUBSCRIBER_TASK_QUEUE_LENGTH,
        sizeof(subscriber_data_t)
    );

    if (subscriber_task_q == NULL)
    {
        printf("SafeHome: Failed to create Subscriber queue!\n");
        vTaskDelete(NULL);
        return;
    }

    printf("\nSafeHome MQTT Subscriber started.\n");

    subscribe_to_topic();

    while (true)
    {
        if (xQueueReceive(
                subscriber_task_q,
                &subscriber_q_data,
                portMAX_DELAY) == pdTRUE)
        {
            switch (subscriber_q_data.cmd)
            {
                case SUBSCRIBE_TO_TOPIC:
                {
                    subscribe_to_topic();
                    break;
                }

                case UNSUBSCRIBE_FROM_TOPIC:
                {
                    unsubscribe_from_topic();
                    break;
                }

                case SET_TEMPERATURE_LIMIT:
                {
                    app_state_set_temperature_limit(
                        subscriber_q_data.temperature_limit
                    );

                    printf(
                        "SafeHome: Temperature limit set to %.1f C\n",
                        subscriber_q_data.temperature_limit
                    );

                    break;
                }

                case ACKNOWLEDGE_ALARM:
                {
                    app_state_request_alarm_ack();

                    printf("SafeHome: Alarm acknowledgement requested.\n");
                    break;
                }

                default:
                {
                    printf("SafeHome: Unknown subscriber command.\n");
                    break;
                }
            }
        }
    }
}

static void subscribe_to_topic(void)
{
    cy_rslt_t result = CY_RSLT_SUCCESS;
    mqtt_task_cmd_t mqtt_task_cmd;

    for (uint32_t retry_count = 0;
         retry_count < MAX_SUBSCRIBE_RETRIES;
         retry_count++)
    {
        result = cy_mqtt_subscribe(
            mqtt_connection,
            &subscribe_info,
            SUBSCRIPTION_COUNT
        );

        if (result == CY_RSLT_SUCCESS)
        {
            printf(
                "\nSafeHome: Subscribed to topic '%.*s'.\n",
                (int)subscribe_info.topic_len,
                subscribe_info.topic
            );

            return;
        }

        printf(
            "SafeHome: Subscribe attempt %lu failed: 0x%08lX\n",
            (unsigned long)(retry_count + 1),
            (unsigned long)result
        );

        vTaskDelay(
            pdMS_TO_TICKS(MQTT_SUBSCRIBE_RETRY_INTERVAL_MS)
        );
    }

    printf("SafeHome: MQTT subscription failed after retries.\n");

    mqtt_task_cmd = HANDLE_MQTT_SUBSCRIBE_FAILURE;

    if (mqtt_task_q != NULL)
    {
        xQueueSend(mqtt_task_q, &mqtt_task_cmd, 0);
    }
}

void mqtt_subscription_callback(
    cy_mqtt_publish_info_t *received_msg_info)
{
    subscriber_data_t subscriber_q_data;
    char message[32];
    char *end;
    float limit;
    uint32_t message_len;

    if (received_msg_info == NULL ||
        received_msg_info->payload == NULL)
    {
        return;
    }

    message_len = received_msg_info->payload_len;

    if (message_len == 0 || message_len >= sizeof(message))
    {
        printf("SafeHome: Invalid MQTT message length.\n");
        return;
    }

    memcpy(message, received_msg_info->payload, message_len);
    message[message_len] = '\0';

    while (message_len > 0 &&
           (message[message_len - 1] == '\r' ||
            message[message_len - 1] == '\n' ||
            message[message_len - 1] == ' '))
    {
        message[--message_len] = '\0';
    }

    printf(
        "\nSafeHome: MQTT message received: %s\n",
        message
    );

    if (strcmp(message, "ACK") == 0)
    {
        subscriber_q_data.cmd = ACKNOWLEDGE_ALARM;
        subscriber_q_data.temperature_limit = 0.0f;
    }
    else if (strncmp(message, "LIMIT=", 6) == 0)
    {
        limit = strtof(message + 6, &end);

        if (end == message + 6 ||
            *end != '\0' ||
            !(limit >= 0.0f && limit <= 100.0f))
        {
            printf("SafeHome: Invalid temperature limit.\n");
            return;
        }

        subscriber_q_data.cmd = SET_TEMPERATURE_LIMIT;
        subscriber_q_data.temperature_limit = limit;
    }
    else
    {
        printf("SafeHome: Unknown MQTT command.\n");
        return;
    }

    if (subscriber_task_q != NULL)
    {
        if (xQueueSend(
                subscriber_task_q,
                &subscriber_q_data,
                0) != pdTRUE)
        {
            printf("SafeHome: Subscriber queue is full.\n");
        }
    }
}

static void unsubscribe_from_topic(void)
{
    cy_rslt_t result = cy_mqtt_unsubscribe(
        mqtt_connection,
        (cy_mqtt_unsubscribe_info_t *)&subscribe_info,
        SUBSCRIPTION_COUNT
    );

    if (result == CY_RSLT_SUCCESS)
    {
        printf("SafeHome: Unsubscribed from MQTT topic.\n");
    }
    else
    {
        printf(
            "SafeHome: MQTT unsubscribe failed: 0x%08lX\n",
            (unsigned long)result
        );
    }
}

/* [] END OF FILE */

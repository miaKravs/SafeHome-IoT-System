
#ifndef SUBSCRIBER_TASK_H_
#define SUBSCRIBER_TASK_H_

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "cy_mqtt_api.h"
#include <stdint.h>

#define SUBSCRIBER_TASK_PRIORITY       (2)
#define SUBSCRIBER_TASK_STACK_SIZE     (1024 * 1)

typedef enum
{
    SUBSCRIBE_TO_TOPIC,
    UNSUBSCRIBE_FROM_TOPIC,
    SET_TEMPERATURE_LIMIT,
    ACKNOWLEDGE_ALARM
} subscriber_cmd_t;

typedef struct
{
    subscriber_cmd_t cmd;
    float temperature_limit;
} subscriber_data_t;

extern TaskHandle_t subscriber_task_handle;
extern QueueHandle_t subscriber_task_q;

void subscriber_task(void *pvParameters);
void mqtt_subscription_callback(cy_mqtt_publish_info_t *received_msg_info);

#endif /* SUBSCRIBER_TASK_H_ */

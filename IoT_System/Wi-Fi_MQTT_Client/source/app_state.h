
#ifndef APP_STATE_H
#define APP_STATE_H

#include <stdbool.h>
#include "motion.h"
#include "led.h"

typedef struct
{
    float temperature;
    float temperature_limit;

    motion_state_t motion;
    led_color_t led;

    bool sensor_ready;
    bool alarm_active;

} app_state_t;

/* Update sensor information */
void app_state_update(float temperature,
                      motion_state_t motion,
                      led_color_t led,
                      bool sensor_ready);

/* Read current system state */
void app_state_get(app_state_t *state);

/* Set temperature threshold */
void app_state_set_temperature_limit(float limit);

/* Update alarm status */
void app_state_set_alarm_active(bool active);

/* Request alarm confirmation */
void app_state_request_alarm_ack(void);

/* Check and consume alarm confirmation request */
bool app_state_take_alarm_ack_request(void);

#endif


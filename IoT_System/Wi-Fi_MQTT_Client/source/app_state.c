
#include "app_state.h"

#include <string.h>
#include "FreeRTOS.h"
#include "task.h"

/* Shared SafeHome state */

static app_state_t current_state =
{
    .temperature = 0.0f,
    .temperature_limit = 28.0f,

    .motion = MOTION_IDLE,
    .led = LED_COLOR_OFF,

    .sensor_ready = false,
    .alarm_active = false
};

/* Internal confirmation request */
static bool alarm_ack_requested = false;


/* Update sensor information */
void app_state_update(float temperature,
                      motion_state_t motion,
                      led_color_t led,
                      bool sensor_ready)
{
    taskENTER_CRITICAL();

    current_state.temperature = temperature;
    current_state.motion = motion;
    current_state.led = led;
    current_state.sensor_ready = sensor_ready;

    taskEXIT_CRITICAL();
}


/* Read current system state */
void app_state_get(app_state_t *state)
{
    if (state == NULL)
    {
        return;
    }

    taskENTER_CRITICAL();

    memcpy(state, &current_state, sizeof(app_state_t));

    taskEXIT_CRITICAL();
}


/* Set temperature threshold */
void app_state_set_temperature_limit(float limit)
{
    taskENTER_CRITICAL();

    current_state.temperature_limit = limit;

    taskEXIT_CRITICAL();
}


/* Update alarm status */
void app_state_set_alarm_active(bool active)
{
    taskENTER_CRITICAL();

    current_state.alarm_active = active;

    taskEXIT_CRITICAL();
}


/* Request alarm confirmation */
void app_state_request_alarm_ack(void)
{
    taskENTER_CRITICAL();

    alarm_ack_requested = true;

    taskEXIT_CRITICAL();
}


/* Check and consume alarm confirmation request */
bool app_state_take_alarm_ack_request(void)
{
    bool requested;

    taskENTER_CRITICAL();

    requested = alarm_ack_requested;
    alarm_ack_requested = false;

    taskEXIT_CRITICAL();

    return requested;
}

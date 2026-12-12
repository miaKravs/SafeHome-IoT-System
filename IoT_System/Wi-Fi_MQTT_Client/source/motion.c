
#include "mtb_bmi160.h"

#include "motion.h"
#include "cy8ckit_028_epd_pins.h"

static cyhal_i2c_t motion_i2c;
static mtb_bmi160_t motion_sensor;

static bool motion_initialized = false;

static int16_t previous_x = 0;
static int16_t previous_y = 0;
static int16_t previous_z = 0;

static bool first_read = true;
static motion_state_t movement = MOTION_IDLE;

#define MOTION_THRESHOLD  3000
#define SMALL_THRESHOLD 250000
#define LARGE_THRESHOLD 16000000

cy_rslt_t motion_init(void)
{
    cy_rslt_t result;

    result = cyhal_i2c_init(
        &motion_i2c,
        CY8CKIT_028_EPD_PIN_IMU_I2C_SDA,
        CY8CKIT_028_EPD_PIN_IMU_I2C_SCL,
        NULL
    );

    if (result != CY_RSLT_SUCCESS)
    {
        return result;
    }

   

    result = mtb_bmi160_init_i2c(
        &motion_sensor,
        &motion_i2c,
        MTB_BMI160_DEFAULT_ADDRESS
    );

    if (result != CY_RSLT_SUCCESS)
    {
        cyhal_i2c_free(&motion_i2c);
        return result;
    }

    motion_initialized = true;

    return CY_RSLT_SUCCESS;
}

cy_rslt_t motion_read(float *x, float *y, float *z)
{
    mtb_bmi160_data_t data;

    if (!motion_initialized)
    {
        return CY_RSLT_TYPE_ERROR;
    }

    if ((x == NULL) || (y == NULL) || (z == NULL))
    {
        return CY_RSLT_TYPE_ERROR;
    }

    cy_rslt_t result = mtb_bmi160_read(
        &motion_sensor,
        &data
    );

    if (result != CY_RSLT_SUCCESS)
    {
        return result;
    }

    *x = (float)data.accel.x;
    *y = (float)data.accel.y;
    *z = (float)data.accel.z;

    if (first_read)
    {
        previous_x = data.accel.x;
        previous_y = data.accel.y;
        previous_z = data.accel.z;

        first_read = false;
        movement = false;

        return CY_RSLT_SUCCESS;
    }

    int32_t dx = (int32_t)data.accel.x - previous_x;
    int32_t dy = (int32_t)data.accel.y - previous_y;
    int32_t dz = (int32_t)data.accel.z - previous_z;

    previous_x = data.accel.x;
    previous_y = data.accel.y;
    previous_z = data.accel.z;

    int32_t change = dx * dx + dy * dy + dz * dz;

    if (change < SMALL_THRESHOLD)
	{
    	movement = MOTION_IDLE;
	}
	else if (change < LARGE_THRESHOLD)
	{
    	movement = MOTION_SMALL;
	}
	else
	{
    	movement = MOTION_LARGE;
	}
	
    return CY_RSLT_SUCCESS;
}

motion_state_t motion_get_state(void)
{
    return movement;
}

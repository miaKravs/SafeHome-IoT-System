
#ifndef MOTION_H
#define MOTION_H

#include <stdbool.h>
#include "cy_result.h"

typedef enum
{
    MOTION_IDLE,
    MOTION_SMALL,
    MOTION_LARGE
} motion_state_t;

cy_rslt_t motion_init(void);
cy_rslt_t motion_read(float *x, float *y, float *z);
motion_state_t motion_get_state(void);

#endif

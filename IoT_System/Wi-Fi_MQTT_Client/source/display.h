
#ifndef DISPLAY_H
#define DISPLAY_H

#include "cy_result.h"

cy_rslt_t display_init(void);

void display_update(
    float temperature,
    const char *motion,
    const char *light
);

#endif


#ifndef TEMPERATURE_H
#define TEMPERATURE_H

#include "cy_result.h"

cy_rslt_t temperature_init(void);
float temperature_read(void);
void temperature_deinit(void);

#endif

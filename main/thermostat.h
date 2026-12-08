/* ============================================================
 * Thermostat core: thermocouple reading + PID/on-off control
 * ============================================================ */

#ifndef THERMOSTAT_H
#define THERMOSTAT_H

#include <stdbool.h>

void thermostat_init(void);
void thermostat_task(void *arg);   /* FreeRTOS task entry */

/* Manual override from web UI */
void thermostat_set_setpoint(float sp);
bool thermostat_get_heater(void);

#endif

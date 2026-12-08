/* ============================================================
 * OLED display driver (SSD1306 128x64 via I2C)
 * ============================================================ */

#ifndef OLED_DISPLAY_H
#define OLED_DISPLAY_H

#include "esp_err.h"

esp_err_t oled_display_init(void);
void oled_display_show(float temp, float setpoint, bool heater_on, bool tc_ok);
void oled_display_task(void *arg);

#endif

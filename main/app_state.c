/* ============================================================
 * Shared application state implementation
 * ============================================================ */

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "app_state.h"

static app_state_t s_state;
static SemaphoreHandle_t s_lock;

void app_state_init(void)
{
    s_lock = xSemaphoreCreateMutex();
    memset(&s_state, 0, sizeof(s_state));
    s_state.setpoint_temp = DEFAULT_SETPOINT_C; /* pulled from config.h via thermostat.c normally */
}

app_state_t *app_state_get(void)
{
    /* NOT safe for long reads — use app_state_copy() instead */
    return &s_state;
}

void app_state_copy(app_state_t *out)
{
    if (!out) return;
    xSemaphoreTake(s_lock, portMAX_DELAY);
    memcpy(out, &s_state, sizeof(s_state));
    xSemaphoreGive(s_lock);
}

void app_state_set_temp(float temp, bool tc_ok)
{
    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_state.current_temp = temp;
    s_state.tc_connected = tc_ok;
    xSemaphoreGive(s_lock);
}

void app_state_set_heater(bool on)
{
    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_state.heater_on = on;
    xSemaphoreGive(s_lock);
}

void app_state_set_setpoint(float sp)
{
    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_state.setpoint_temp = sp;
    xSemaphoreGive(s_lock);
}

float app_state_get_setpoint(void)
{
    xSemaphoreTake(s_lock, portMAX_DELAY);
    float sp = s_state.setpoint_temp;
    xSemaphoreGive(s_lock);
    return sp;
}

void app_state_set_wifi(const char *ssid, int8_t rssi)
{
    xSemaphoreTake(s_lock, portMAX_DELAY);
    if (ssid) {
        strncpy(s_state.wifi_ssid, ssid, sizeof(s_state.wifi_ssid) - 1);
        s_state.wifi_ssid[sizeof(s_state.wifi_ssid) - 1] = '\0';
    }
    s_state.wifi_rssi = rssi;
    xSemaphoreGive(s_lock);
}

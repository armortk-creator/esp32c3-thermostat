/* ============================================================
 * Shared application state (thread-safe accessors)
 * ============================================================ */

#ifndef APP_STATE_H
#define APP_STATE_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    float   current_temp;     /* °C measured by thermocouple       */
    float   setpoint_temp;    /* °C target (user adjustable)       */
    bool    heater_on;        /* relay state                        */
    bool    tc_connected;     /* MAX31855 fault-line OK             */
    uint32_t uptime_s;        /* seconds since boot                 */
    char    wifi_ssid[32];    /* current/last connected SSID        */
    int8_t  wifi_rssi;        /* dBm, 0 if not connected            */
} app_state_t;

/* Accessors — safe from any task */
void app_state_init(void);
app_state_t *app_state_get(void);          /* read-only snapshot pointer (copy it!) */
void app_state_copy(app_state_t *out);     /* copy current state into caller buffer */

void app_state_set_temp(float temp, bool tc_ok);
void app_state_set_heater(bool on);
void app_state_set_setpoint(float sp);
float app_state_get_setpoint(void);
void app_state_set_wifi(const char *ssid, int8_t rssi);

#endif /* APP_STATE_H */

/* ============================================================
 * ESP32-C3 Thermostat — Configuration
 * ============================================================ */

#ifndef CONFIG_H
#define CONFIG_H

/* ---------- WiFi (AP mode fallback) ---------- */
#define WIFI_SSID_PREFIX    "ThermoESP32"
#define WIFI_AP_PASSWORD    "12345678"   /* min 8 chars for WPA2 */
#define WIFI_CONNECT_TIMEOUT_MS  15000

/* ---------- Pins (adjust to your board) ---------- */
/* Thermocouple via MAX31855K SPI */
#define TC_SPI_HOST         SPI2_HOST
#define TC_PIN_SCK          4
#define TC_PIN_MISO         5
#define TC_PIN_CS           7      /* active low */

/* SSD1306 OLED 128x64 via I2C (shared bus) */
#define OLED_I2C_PORT       I2C_NUM_0
#define OLED_PIN_SDA        6
#define OLED_PIN_SCL        8
#define OLED_I2C_ADDR       0x3C   /* 7-bit address */

/* Relay / heater control */
#define RELAY_PIN           10     /* GPIO10 — HIGH = heating ON */
#define RELAY_ACTIVE_HIGH   1      /* set 0 if relay is active-low */

/* ---------- Thermostat defaults ---------- */
#define DEFAULT_SETPOINT_C      35.0f
#define TEMP_HYSTERESIS_C        0.5f   /* dead-band around setpoint */
#define MAX_TEMP_C              120.0f  /* safety cutoff */
#define MIN_VALID_TEMP_C       -50.0f

/* ---------- Timing ---------- */
#define TC_READ_INTERVAL_MS     500     /* thermocouple sample period */
#define DISPLAY_UPDATE_MS      1000
#define HTTP_PERIODIC_MS       2000     /* how often web page can poll /api/temp */

/* ---------- I2C / SPI clock ---------- */
#define TC_SPI_CLOCK_HZ     (4 * 1000 * 1000)   /* 4 MHz, MAX31855 max ~5 MHz */
#define OLED_I2C_FREQ_HZ    400000

#endif /* CONFIG_H */

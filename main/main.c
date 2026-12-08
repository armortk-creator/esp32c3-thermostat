/* ============================================================
 * ESP32-C3 Thermostat — Main entry point
 *  Initializes WiFi, starts HTTP server, spawns control loops
 * ============================================================ */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "wifi_manager.h"
#include "http_server.h"
#include "thermostat.h"
#include "oled_display.h"

static const char *TAG = "MAIN";

void app_main(void)
{
    ESP_LOGI(TAG, "=== ESP32-C3 Thermostat Starting ===");

    /* Initialize NVS (required for WiFi calibration data) */
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    /* Initialize WiFi in STA mode */
    ESP_LOGI(TAG, "Initializing WiFi...");
    esp_err_t wifi_ret = wifi_manager_init();
    if (wifi_ret != ESP_OK) {
        ESP_LOGW(TAG, "WiFi connection failed — continuing without network");
        /* TODO: fallback to AP mode here */
    }

    /* Start HTTP server for web dashboard + API */
    ESP_LOGI(TAG, "Starting HTTP server...");
    esp_err_t http_ret = http_server_start();
    if (http_ret != ESP_OK) {
        ESP_LOGE(TAG, "HTTP server failed to start!");
    }

    /* Create thermostat control task */
    xTaskCreate(thermostat_task, "thermostat", 4096, NULL, 5, NULL);

    /* Create OLED display update task */
    xTaskCreate(oled_display_task, "oled", 4096, NULL, 3, NULL);

    ESP_LOGI(TAG, "=== All subsystems initialized ===");
}

/* ============================================================
 * Thermostat core
 *  - reads MAX31855K thermocouple amplifier over SPI
 *  - on/off control with hysteresis + safety cutoff
 *  - drives relay GPIO
 * ============================================================ */

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "thermostat.h"
#include "app_state.h"
#include "config.h"

static const char *TAG = "THERMO";

static spi_device_handle_t s_spi_dev;
static float   s_setpoint   = DEFAULT_SETPOINT_C;
static bool    s_heater_on  = false;

/* ---------- MAX31855K read ----------
 * 32-bit frame:
 *  bit31      : fault (1 = fault)
 *  bit15..0   : 14-bit signed temperature (0.25 °C LSB), bits 13..0 valid
 *  bit18..16  : thermocouple type (ignored here)
 */
static bool read_max31855(float *out_c, bool *out_fault)
{
    uint32_t raw = 0;
    spi_transaction_t t = {
        .length    = 32,
        .rxlength  = 32,
        .tx_buffer = NULL,          /* MOSI unused for read */
        .rx_buffer = &raw,
    };

    esp_err_t ret = spi_device_polling_transmit(s_spi_dev, &t);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SPI read failed: %s", esp_err_to_name(ret));
        return false;
    }

    raw = be32toh(raw);  /* MAX31855 sends MSB first */

    if (raw & (1u << 31)) {
        *out_fault = true;
        *out_c = 0.0f;
        ESP_LOGW(TAG, "MAX31855 fault line asserted");
        return true;   /* read succeeded, but sensor reports fault */
    }

    /* Extract 14-bit signed value from bits [15:2] */
    int16_t adc = (int16_t)((raw >> 2) & 0x3FFF);
    /* Sign-extend if bit13 set */
    if (adc & 0x2000) adc |= (int16_t)0xC000;

    *out_c     = (float)adc * 0.25f;
    *out_fault = false;
    return true;
}

/* ---------- Relay helper ---------- */
static void set_relay(bool on)
{
    gpio_set_level(RELAY_PIN, (on ^ !RELAY_ACTIVE_HIGH) ? 1 : 0);
    s_heater_on = on;
    app_state_set_heater(on);
    ESP_LOGI(TAG, "Relay %s", on ? "ON" : "OFF");
}

/* ---------- Control loop (on-off with hysteresis) ---------- */
static void control_update(float temp, bool tc_ok)
{
    /* Safety: if sensor faulty or over-max, cut heater */
    if (!tc_ok || temp > MAX_TEMP_C) {
        if (s_heater_on) set_relay(false);
        return;
    }

    bool should_on;
    if (s_heater_on) {
        /* Currently heating: turn off when above setpoint + hysteresis */
        should_on = (temp < (s_setpoint + TEMP_HYSTERESIS_C));
    } else {
        /* Currently off: turn on when below setpoint - hysteresis */
        should_on = (temp > (s_setpoint - TEMP_HYSTERESIS_C));
    }

    if (should_on != s_heater_on) {
        set_relay(should_on);
    }
}

/* ---------- Public API ---------- */
void thermostat_set_setpoint(float sp)
{
    if (sp < MIN_VALID_TEMP_C || sp > MAX_TEMP_C) {
        ESP_LOGW(TAG, "Setpoint %.1f out of range, clamped", sp);
        sp = (sp < MIN_VALID_TEMP_C) ? MIN_VALID_TEMP_C : MAX_TEMP_C;
    }
    s_setpoint = sp;
    app_state_set_setpoint(sp);
    ESP_LOGI(TAG, "Setpoint updated → %.1f °C", sp);
}

bool thermostat_get_heater(void) { return s_heater_on; }

void thermostat_init(void)
{
    /* Relay GPIO */
    gpio_config_t io = {
        .pin_bit_mask = (1ULL << RELAY_PIN),
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    gpio_config(&io);
    set_relay(false);

    /* SPI bus for MAX31855 */
    spi_bus_config_t buscfg = {
        .mosi_io_num     = -1,          /* read-only device */
        .miso_io_num     = TC_PIN_MISO,
        .sclk_io_num     = TC_PIN_SCK,
        .quadwp_io_num   = -1,
        .quadhd_io_num   = -1,
        .max_transfer_sz = 8,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(TC_SPI_HOST, &buscfg, SPI_DMA_CH_AUTO));

    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = TC_SPI_CLOCK_HZ,
        .mode           = 0,            /* CPOL=0, CPHA=0 */
        .spics_io_num   = TC_PIN_CS,
        .queue_size     = 1,
    };
    ESP_ERROR_CHECK(spi_bus_add_device(TC_SPI_HOST, &devcfg, &s_spi_dev));

    s_setpoint = DEFAULT_SETPOINT_C;
    app_state_set_setpoint(s_setpoint);
}

void thermostat_task(void *arg)
{
    float   temp  = 0.0f;
    bool    fault = false;
    TickType_t last_wake = xTaskGetTickCount();

    while (1) {
        if (read_max31855(&temp, &fault)) {
            app_state_set_temp(temp, !fault);
            control_update(temp, !fault);
        }
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(TC_READ_INTERVAL_MS));
    }
}

/* ============================================================
 * SSD1306 OLED 128x64 — minimal I2C driver using esp-idf components
 * Uses ssd1306 component from ESP-IDF registry or inline commands
 * For simplicity we use raw I2C + built-in font rendering via u8g2-style approach
 * ============================================================ */

#include <string.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c.h"
#include "esp_log.h"
#include "oled_display.h"
#include "app_state.h"
#include "config.h"

static const char *TAG = "OLED";
static i2c_cmd_handle_t s_i2c_cmd;

/* Simple 5x7 font for digits and few chars (ASCII subset) */
static const uint8_t FONT_5X7[][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, // space
    {0x00, 0x00, 0x5F, 0x00, 0x00}, // !
    {0x00, 0x07, 0x00, 0x07, 0x00}, // "
    {0x14, 0x7F, 0x14, 0x7F, 0x14}, // #
    {0x24, 0x2A, 0x7F, 0x2A, 0x12}, // $
    {0x23, 0x13, 0x08, 0x64, 0x62}, // %
    {0x36, 0x49, 0x55, 0x22, 0x50}, // &
    {0x00, 0x05, 0x03, 0x00, 0x00}, // '
    {0x00, 0x1C, 0x22, 0x41, 0x00}, // (
    {0x00, 0x41, 0x22, 0x1C, 0x00}, // )
    {0x14, 0x08, 0x3E, 0x08, 0x14}, // *
    {0x08, 0x08, 0x3E, 0x08, 0x08}, // +
    {0x00, 0x50, 0x30, 0x00, 0x00}, // ,
    {0x08, 0x08, 0x08, 0x08, 0x08}, // -
    {0x00, 0x60, 0x60, 0x00, 0x00}, // .
    {0x20, 0x10, 0x08, 0x04, 0x02}, // /
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, // 0
    {0x00, 0x42, 0x7F, 0x40, 0x00}, // 1
    {0x42, 0x61, 0x51, 0x49, 0x46}, // 2
    {0x21, 0x41, 0x45, 0x4B, 0x31}, // 3
    {0x18, 0x14, 0x12, 0x7F, 0x10}, // 4
    {0x27, 0x45, 0x45, 0x45, 0x39}, // 5
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, // 6
    {0x01, 0x71, 0x09, 0x05, 0x03}, // 7
    {0x36, 0x49, 0x49, 0x49, 0x36}, // 8
    {0x06, 0x49, 0x49, 0x29, 0x1E}, // 9
    {0x00, 0x36, 0x36, 0x00, 0x00}, // :
    {0x00, 0x56, 0x36, 0x00, 0x00}, // ;
    {0x08, 0x14, 0x22, 0x41, 0x00}, // <
    {0x14, 0x14, 0x14, 0x14, 0x14}, // =
    {0x00, 0x41, 0x22, 0x14, 0x08}, // >
    {0x02, 0x01, 0x51, 0x09, 0x06}, // ?
    {0x32, 0x49, 0x79, 0x41, 0x3E}, // @
    {0x7E, 0x11, 0x11, 0x11, 0x7E}, // A
    {0x7F, 0x49, 0x49, 0x49, 0x36}, // B
    {0x3E, 0x41, 0x41, 0x41, 0x22}, // C
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, // D
    {0x7F, 0x49, 0x49, 0x49, 0x41}, // E
    {0x7F, 0x09, 0x09, 0x09, 0x01}, // F
    {0x3E, 0x41, 0x49, 0x49, 0x7A}, // G
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, // H
    {0x00, 0x41, 0x7F, 0x41, 0x00}, // I
    {0x20, 0x40, 0x41, 0x3F, 0x01}, // J
    {0x7F, 0x08, 0x14, 0x22, 0x41}, // K
    {0x7F, 0x40, 0x40, 0x40, 0x40}, // L
    {0x7F, 0x02, 0x0C, 0x02, 0x7F}, // M
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, // N
    {0x3E, 0x41, 0x41, 0x41, 0x3E}, // O
    {0x7F, 0x09, 0x09, 0x09, 0x06}, // P
    {0x3E, 0x41, 0x51, 0x21, 0x5E}, // Q
    {0x7F, 0x09, 0x19, 0x29, 0x46}, // R
    {0x46, 0x49, 0x49, 0x49, 0x31}, // S
    {0x01, 0x01, 0x7F, 0x01, 0x01}, // T
    {0x3F, 0x40, 0x40, 0x40, 0x3F}, // U
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, // V
    {0x3F, 0x40, 0x38, 0x40, 0x3F}, // W
    {0x63, 0x14, 0x08, 0x14, 0x63}, // X
    {0x07, 0x08, 0x70, 0x08, 0x07}, // Y
    {0x61, 0x51, 0x49, 0x45, 0x43}, // Z
};

static void i2c_write_cmd(uint8_t cmd)
{
    i2c_master_start(s_i2c_cmd);
    i2c_master_write_byte(s_i2c_cmd, (OLED_I2C_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(s_i2c_cmd, 0x00, true); // Co=0, D/C#=0 (command)
    i2c_master_write_byte(s_i2c_cmd, cmd, true);
    i2c_master_stop(s_i2c_cmd);
    i2c_master_cmd_begin(OLED_I2C_PORT, s_i2c_cmd, pdMS_TO_TICKS(100));
}

static void oled_clear(void)
{
    for (int page = 0; page < 8; page++) {
        i2c_write_cmd(0xB0 + page);           // page address
        i2c_write_cmd(0x00 + 0x10);           // lower column addr
        i2c_write_cmd(0x40 | 0x00);           // upper column = 0
        
        s_i2c_cmd = i2c_cmd_link_create();
        i2c_master_start(s_i2c_cmd);
        i2c_master_write_byte(s_i2c_cmd, (OLED_I2C_ADDR << 1) | I2C_MASTER_WRITE, true);
        i2c_master_write_byte(s_i2c_cmd, 0x40, true); // data mode
        
        for (int col = 0; col < 128; col++) {
            i2c_master_write_byte(s_i2c_cmd, 0x00, true);
        }
        i2c_master_stop(s_i2c_cmd);
        i2c_master_cmd_begin(OLED_I2C_PORT, s_i2c_cmd, pdMS_TO_TICKS(100));
        vTaskDelay(pdMS_TO_TICKS(2));
    }
}

static void draw_char(int x, int y, char c)
{
    if (c < ' ' || c > '~') return;
    int idx = c - ' ';
    if (idx >= (sizeof(FONT_5X7)/sizeof(FONT_5X7[0]))) return;

    const uint8_t *glyph = FONT_5X7[idx];
    
    // Set page and column
    i2c_write_cmd(0xB0 + y);         // page
    i2c_write_cmd(0x00 + (x & 0x0F)); // lower col
    i2c_write_cmd(0x10 + ((x >> 4) & 0x0F)); // upper col

    s_i2c_cmd = i2c_cmd_link_create();
    i2c_master_start(s_i2c_cmd);
    i2c_master_write_byte(s_i2c_cmd, (OLED_I2C_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(s_i2c_cmd, 0x40, true); // data
    
    for (int col = 0; col < 5; col++) {
        i2c_master_write_byte(s_i2c_cmd, glyph[col], true);
    }
    i2c_master_stop(s_i2c_cmd);
    i2c_master_cmd_begin(OLED_I2C_PORT, s_i2c_cmd, pdMS_TO_TICKS(100));
}

static void draw_string(int x, int y, const char *str)
{
    while (*str && x < 128) {
        draw_char(x, y, *str);
        x += 6; // 5px + 1px spacing
        str++;
    }
}

esp_err_t oled_display_init(void)
{
    i2c_config_t conf = {
        .mode             = I2C_MODE_MASTER,
        .sda_io_num       = OLED_PIN_SDA,
        .scl_io_num       = OLED_PIN_SCL,
        .sda_pullup_en    = GPIO_PULLUP_ENABLE,
        .scl_pullup_en    = GPIO_PULLUP_ENABLE,
        .master.clk_speed = OLED_I2C_FREQ_HZ,
    };
    ESP_ERROR_CHECK(i2c_param_config(OLED_I2C_PORT, &conf));
    ESP_ERROR_CHECK(i2c_driver_install(OLED_I2C_PORT, conf.mode, 0, 0, 0));

    /* Init sequence for SSD1306 */
    vTaskDelay(pdMS_TO_TICKS(50));
    
    uint8_t init_seq[] = {
        0xAE,       // display off
        0xD5, 0x80, // clock divide
        0xA8, 0x3F, // multiplex ratio (64)
        0xD3, 0x00, // display offset
        0x40,       // start line
        0x8D, 0x14, // charge pump enable
        0x20, 0x02, // memory addressing mode (page)
        0xA1,       // segment remap
        0xC8,       // COM scan dec
        0xDA, 0x12, // COM pins config
        0x81, 0xCF, // contrast
        0xD9, 0xF1, // pre-charge period
        0xDB, 0x40, // VCOM detect
        0xA4,       // output follows RAM
        0xA6,       // not inverted
        0xAF,       // display on
    };

    for (size_t i = 0; i < sizeof(init_seq); i++) {
        i2c_write_cmd(init_seq[i]);
        vTaskDelay(pdMS_TO_TICKS(1));
    }

    oled_clear();
    return ESP_OK;
}

void oled_display_show(float temp, float setpoint, bool heater_on, bool tc_ok)
{
    char buf[32];
    
    // Line 1: Current temperature (big)
    snprintf(buf, sizeof(buf), "%6.1f C", temp);
    draw_string(0, 0, buf);
    
    // Line 2: Setpoint and heater status
    snprintf(buf, sizeof(buf), "SP:%5.1f %s", setpoint, heater_on ? "HTR" : "   ");
    draw_string(0, 2, buf);
    
    // Line 3: Sensor status
    if (!tc_ok) {
        draw_string(0, 4, "TC FAULT!");
    } else {
        draw_string(0, 4, "OK");
    }
}

void oled_display_task(void *arg)
{
    app_state_t state;
    
    while (1) {
        app_state_copy(&state);
        oled_display_show(state.current_temp, state.setpoint_temp, 
                          state.heater_on, state.tc_connected);
        vTaskDelay(pdMS_TO_TICKS(DISPLAY_UPDATE_MS));
    }
}

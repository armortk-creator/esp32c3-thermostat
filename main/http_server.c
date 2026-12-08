/* ============================================================
 * HTTP server using esp_http_server component
 *  GET /          → HTML dashboard (inline)
 *  GET /api/temp  → JSON { "current_temp": ..., "setpoint": ... }
 *  POST /api/setpoint?value=37.5  → update setpoint
 * ============================================================ */

#include <string.h>
#include <stdlib.h>
#include "esp_http_server.h"
#include "esp_log.h"
#include "cJSON.h"
#include "http_server.h"
#include "app_state.h"
#include "thermostat.h"

static const char *TAG = "HTTP";

/* ---------- Handler: root page ---------- */
static esp_err_t root_handler(httpd_req_t *req)
{
    const char *html = 
        "<!DOCTYPE html><html><head><meta charset='UTF-8'>"
        "<title>ESP32 Thermostat</title>"
        "<style>body{font-family:sans-serif;margin:40px;background:#f5f5f5}"
        ".card{background:white;padding:20px;border-radius:8px;box-shadow:0 2px 4px rgba(0,0,0,.1)}"
        "h1{color:#333}.val{font-size:2em;font-weight:bold;color:#007bff}"
        "</style></head><body>"
        "<div class='card'>"
        "<h1>🌡️ ESP32-C3 Thermostat</h1>"
        "<p>Current Temp: <span id='temp' class='val'>--</span> °C</p>"
        "<p>Setpoint: <input type='number' id='sp' value='35' step='0.5'>"
        " <button onclick='setSP()'>Apply</button></p>"
        "<p>Heater: <span id='htr'>--</span></p>"
        "<p>Sensor: <span id='tc'>--</span></p>"
        "</div>"
        "<script>"
        "function refresh(){fetch('/api/temp').then(r=>r.json()).then(d=>{"
        "document.getElementById('temp').textContent=d.current_temp.toFixed(1);"
        "document.getElementById('sp').value=d.setpoint;"
        "document.getElementById('htr').textContent=d.heater?'ON':'OFF';"
        "document.getElementById('tc').textContent=d.tc_ok?'OK':'FAULT';})}"
        "function setSP(){fetch('/api/setpoint?value='+document.getElementById('sp').value)"
        ".then(()=>setTimeout(refresh,500))}"
        "setInterval(refresh,2000);refresh();"
        "</script></body></html>";

    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, html, strlen(html));
}

/* ---------- Handler: JSON temperature API ---------- */
static esp_err_t api_temp_handler(httpd_req_t *req)
{
    app_state_t state;
    app_state_copy(&state);

    cJSON *root = cJSON_CreateObject();
    cJSON_AddNumberToObject(root, "current_temp", state.current_temp);
    cJSON_AddNumberToObject(root, "setpoint", state.setpoint_temp);
    cJSON_AddBoolToObject(root, "heater", state.heater_on);
    cJSON_AddBoolToObject(root, "tc_ok", state.tc_connected);

    char *json_str = cJSON_PrintUnformatted(root);
    httpd_resp_set_type(req, "application/json");
    esp_err_t ret = httpd_resp_send(req, json_str, strlen(json_str));
    free(json_str);
    cJSON_Delete(root);
    return ret;
}

/* ---------- Handler: setpoint update ---------- */
static esp_err_t api_setpoint_handler(httpd_req_t *req)
{
    char query[64] = {0};
    if (httpd_req_get_url_query_str(req, query, sizeof(query)) == ESP_OK) {
        char val_str[32] = {0};
        if (httpd_query_key_value(query, "value", val_str, sizeof(val_str)) == ESP_OK) {
            float sp = atof(val_str);
            thermostat_set_setpoint(sp);
            httpd_resp_sendstr(req, "{\"status\":\"ok\"}");
            return ESP_OK;
        }
    }
    httpd_resp_set_status(req, "400 Bad Request");
    httpd_resp_sendstr(req, "{\"error\":\"missing value param\"}");
    return ESP_FAIL;
}

/* ---------- Server start ---------- */
esp_err_t http_server_start(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = 80;
    config.max_uri_handlers = 8;

    httpd_handle_t server = NULL;
    esp_err_t err = httpd_start(&server, &config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start HTTP server: %s", esp_err_to_name(err));
        return err;
    }

    /* Register handlers */
    httpd_uri_t root_uri = { .uri = "/", .method = HTTP_GET, .handler = root_handler };
    httpd_register_uri_handler(server, &root_uri);

    httpd_uri_t temp_uri = { .uri = "/api/temp", .method = HTTP_GET, .handler = api_temp_handler };
    httpd_register_uri_handler(server, &temp_uri);

    httpd_uri_t sp_uri = { .uri = "/api/setpoint", .method = "POST", .handler = api_setpoint_handler };
    httpd_register_uri_handler(server, &sp_uri);

    ESP_LOGI(TAG, "HTTP server started on port 80");
    return ESP_OK;
}

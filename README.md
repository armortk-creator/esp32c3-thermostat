# ESP32-C3 Thermostat Firmware

Thermostat firmware for ESP32-C3 with thermocouple sensor (MAX6675) and SSD1306 OLED display. Publishes temperature data to a local web dashboard via WiFi.

## Hardware Requirements

- **MCU**: ESP32-C3 (any dev board, e.g., ESP32-C3-DevKitM-1)
- **Thermocouple Sensor**: MAX6675 module (K-type thermocouple amplifier)
- **Display**: SSD1306 128x64 OLED via I2C
- **Power**: 5V USB or 3.3V regulator

## Pin Connections

| Component     | Pin    | GPIO   |
|---------------|--------|--------|
| MAX6675       | SCK    | GPIO4  |
|               | CS     | GPIO5  |
|               | SO     | GPIO6  |
| SSD1306 OLED  | SDA    | GPIO8  |
|               | SCL    | GPIO9  |

## Build & Flash

### Prerequisites

Install [ESP-IDF v5.x](https://docs.espressif.com/projects/esp-idf/en/latest/esp32c3/get-started/index.html):

```bash
git clone --recursive https://github.com/espressif/esp-idf.git
cd esp-idf
./install.sh esp32c3
. ./export.sh
```

### Compile

```bash
cd esp32c3-thermostat
idf.py set-target esp32c3
idf.py build
```

### Flash to Device

Connect your ESP32-C3 via USB and run:

```bash
idf.py -p /dev/ttyUSB0 flash monitor
```

Replace `/dev/ttyUSB0` with your actual serial port (check `ls /dev/tty*`).

## Configuration

Edit `sdkconfig.defaults` before building:

```ini
CONFIG_ESP_WIFI_SSID="YourWiFiName"
CONFIG_ESP_WIFI_PASSWORD="YourWiFiPassword"
CONFIG_ESP_HTTPD_SERVER_HOSTNAME="thermostat"
```

After flashing, the device will be accessible at:
- **Web Dashboard**: `http://thermostat.local` (mDNS) or `http://<device-ip>`
- **API Endpoint**: `GET /api/temp` returns JSON `{ "current_temp": 35.2, "setpoint": 35.0, ... }`

## Features

- ✅ Real-time thermocouple temperature reading (MAX6675)
- ✅ Fixed setpoint control with hysteresis
- ✅ OLED display showing current temp, setpoint, heater status
- ✅ Web dashboard auto-refreshes every 2 seconds
- ✅ REST API for remote setpoint adjustment
- ✅ mDNS hostname resolution (`thermostat.local`)

## Project Structure

```
esp32c3-thermostat/
├── main/
│   ├── CMakeLists.txt       # Component registration
│   ├── config.h             # Pin definitions, constants
│   ├── app_state.h/.c       # Shared state management (mutex-protected)
│   ├── thermostat.h/.c      # Control loop task
│   ├── oled_display.h/.c    # SSD1306 driver + update task
│   ├── wifi_manager.h/.c    # WiFi STA connection handler
│   ├── http_server.h/.c     # HTTP server + web UI
│   └── main.c               # Entry point (app_main)
├── sdkconfig.defaults       # Default SDK config
└── README.md                # This file
```

## License

MIT License — feel free to use and modify.

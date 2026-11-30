# Hardware Setup & Wiring

## Bill of Materials (Existing Prototype)

- ESP32 development board (USB-powered)
- DHT11 temperature & humidity sensor module
- 16×2 character LCD with PCF8574 I²C backpack
- Active/passive buzzer
- 1× Green LED + current-limiting resistor
- 1× Red LED + current-limiting resistor

## Pin Mapping

| Signal | ESP32 GPIO | Notes |
|---|---|---|
| DHT11 Data | `GPIO 4` | Fixed by prototype |
| Green LED | `GPIO 12` | Fixed by prototype (`NORMAL` state) |
| Buzzer | `GPIO 13` | Fixed by prototype (`ALERT` / `SENSOR_ERROR`) |
| Red LED | `GPIO 14` | Fixed by prototype (`ALERT` / `SENSOR_ERROR`) |
| I²C SDA | `GPIO 21` | **Assumed default** — confirm against physical wiring; configurable in `config.h` |
| I²C SCL | `GPIO 22` | **Assumed default** — confirm against physical wiring; configurable in `config.h` |
| I²C LCD Addr | `0x27` | **Assumed default** — confirm with I²C scanner (alternative: `0x3F`) |

> [!NOTE]
> All pin constants are centralized in [firmware/config.h.example](../firmware/config.h.example).

# System Architecture — Cold Chain Monitoring System

## Purpose & Scope

The Cold Chain Monitoring System is an educational/evaluation IoT prototype built around an **ESP32 + DHT11** hardware node, **Firebase Realtime Database**, and a **React + Vite** monitoring dashboard.

> [!WARNING]
> **Prototype Disclaimer**: This system uses a hobbyist DHT11 sensor (`0–50 °C`, `±2 °C` accuracy; `20–90 %RH`, `±5 %RH` accuracy) powered via USB with RAM-only buffering. It is **not** a certified pharmaceutical or medical cold-chain monitoring system.

---

## Hardware Architecture (Fixed Prototype Pins)

| Component | Interface | Pin / Address | Status |
|---|---|---|---|
| DHT11 Temp & Humidity | Digital 1-wire | `GPIO 4` | Fixed by prototype |
| Buzzer | Digital Output | `GPIO 13` | Fixed by prototype |
| Green LED (`NORMAL`) | Digital Output | `GPIO 12` | Fixed by prototype |
| Red LED (`ALERT` / `SENSOR_ERROR`) | Digital Output | `GPIO 14` | Fixed by prototype |
| 16×2 I²C LCD | I²C | `0x27` | Prototype assumption (verify via I²C scanner) |
| LCD SDA / SCL | I²C | `GPIO 21` / `GPIO 22` | Assumed ESP32 defaults (configurable in `config.h`) |

---

## Firmware Modules (`firmware/src/`)

- `sensor/dht_sensor.*` + `sensor/sensor_validation.h`: Reads DHT11 at `≥ 2000 ms` intervals, rejects `NaN` and out-of-range values (`0–50 °C`, `20–90 %RH`).
- `alerts/alert_manager.*`: Pure C++ three-state machine (`NORMAL`, `ALERT`, `SENSOR_ERROR`) with hysteresis (`30.0 °C` threshold: activates `> 30.5 °C`, clears `< 29.5 °C`). On `SENSOR_ERROR` recovery, immediately evaluates the first valid reading against the active threshold.
- `alerts/hardware_outputs.*`: Drives LEDs and buzzer non-blockingly. `SENSOR_ERROR` uses a double-beep fault pattern that is never muted by remote `buzzer_enabled = false`.
- `display/lcd_display.*`: Updates 16×2 LCD with temperature/humidity on Line 1 and operational state + Wi-Fi indicator on Line 2.
- `utils/ring_buffer.h`: RAM-only circular buffer (capacity `10`, ~20s at 2s sampling; lost on power loss).
- `connectivity/wifi_manager.*`: Non-blocking Wi-Fi connect and 30s background reconnect without rebooting.
- `utils/ntp_time.*`: Non-blocking SNTP sync distinguishing `utc_ms` from `uptime_ms`.
- `connectivity/firebase_client.*`: Async `mobizt/FirebaseClient` (`v2.2.13`) wrapper using dedicated Email/Password `UserAuth`.
- `common/config_validator.h`: Validates remote `/config` values before applying (enforces DHT11 `2000 ms` minimum read interval and `0–50 °C` threshold bounds).

---

## Known Technical Limitations

1. **DHT11 Accuracy & Range**: Cannot measure below `0 °C` or above `50 °C`; `±2 °C` error margin.
2. **RAM-Only Buffering**: Buffered readings in `RingBuffer` are lost on power loss or reboot.
3. **NTP Dependency**: Without internet access, timestamps fall back to `uptime_ms` (cannot be mapped to wall-clock time).
4. **History Retention**: `/readings/history` has no server-side TTL; dashboard queries use `limitToLast(200)`.
5. **TLS Certificate Pinning**: `WiFiClientSecure::setInsecure()` is used on ESP32 to avoid firmware breakage on root CA rotation.

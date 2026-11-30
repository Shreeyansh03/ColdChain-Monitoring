# Physical Hardware Verification Checklist (Category C)

> [!NOTE]
> Automated builds and native unit tests verify firmware compilation and pure C++ logic only.
> Physical hardware checks below must be performed manually on the ESP32 prototype.

| # | Check | Expected Result | Status |
|---|---|---|---|
| 1 | Confirm I²C wiring (`SDA=GPIO 21`, `SCL=GPIO 22`) and run I²C scanner | Device responds at `0x27` (or update `LCD_I2C_ADDR` if `0x3F`) | Pending |
| 2 | Power ESP32 via USB and open Serial Monitor (`115200`) | Startup banner + 2s DHT11 readings (`0–50°C`, `20–90% RH`) | Pending |
| 3 | Normal state (`T < 29.5°C`) | Green LED ON (GPIO 12), Red LED OFF, Buzzer OFF, LCD shows `OK` | Pending |
| 4 | Temperature alert (`T > 30.5°C`) | Green LED OFF, Red LED ON (GPIO 14), Buzzer ON (GPIO 13), LCD `ALERT! HIGH` | Pending |
| 5 | Hysteresis dead band (`29.5°C ≤ T ≤ 30.5°C`) | No rapid LED/buzzer flicker near `30.0°C` | Pending |
| 6 | Sensor fault (disconnect DHT11 GPIO 4 for 3+ cycles) | After 3 invalid reads: Red LED ON, non-blocking double-beep buzzer, LCD `SENSOR ERR` | Pending |
| 7 | Sensor recovery (reconnect DHT11) | Resumes `NORMAL` or `ALERT` depending on actual temperature | Pending |
| 8 | Wi-Fi disconnect & reconnect | Local LCD/LEDs/buzzer keep updating every 2s; Wi-Fi reconnects without reboot | Pending |
| 9 | NTP sync vs uptime fallback | `ts_type` transitions from `uptime_ms` to `utc_ms` after NTP sync | Pending |
| 10 | Firebase RTDB upload & `/config` | Readings appear under `/readings/latest`, `/readings/history`, `/devices/esp32-unit-01` | Pending |

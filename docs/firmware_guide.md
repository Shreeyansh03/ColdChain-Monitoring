# Firmware Guide (PlatformIO + ESP32)

## Prerequisites

- [PlatformIO Core](https://platformio.org/install/cli) (or PlatformIO IDE extension for VS Code)
- USB cable for ESP32 flashing and Serial Monitor (`115200` baud)

## Configuration

1. Copy `firmware/config.h.example` to `firmware/src/config.h`:
   ```bash
   cp firmware/config.h.example firmware/src/config.h
   ```
2. Edit `firmware/src/config.h` with your Wi-Fi credentials, Firebase Web API Key, and dedicated device account email/password.
   - `firmware/src/config.h` is in `.gitignore` and must never be committed.

## Build & Unit Tests

```bash
# Run host-side native unit tests (no ESP32 required)
cd firmware
pio test -e native

# Compile ESP32 firmware
pio run -e esp32dev

# Flash to connected ESP32 and open Serial Monitor
pio run -e esp32dev -t upload -t monitor
```

## Troubleshooting

- **LCD blank**: Confirm physical wiring of SDA (`GPIO 21`) and SCL (`GPIO 22`), and verify the I²C address (`0x27` vs `0x3F`) using an I²C scanner sketch.
- **Wi-Fi not connecting**: Local monitoring (LCD, LEDs, buzzer, 2s DHT11 reads) continues uninterrupted. Check SSID/password in `config.h`; ESP32 requires 2.4 GHz Wi-Fi.
- **Firebase auth error**: Verify Email/Password auth is enabled in Firebase Console and `DEVICE_EMAIL` / `DEVICE_PASSWORD` match the created user.
- **Firebase permission denied**: Verify `DEVICE_UID_HERE` in `firebase/database.rules.json` matches the device user's UID and the rules are published.

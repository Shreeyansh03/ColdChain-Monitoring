# Cold Chain Monitoring System

A modular, GitHub-ready IoT monitoring system built on an **ESP32 + DHT11** physical prototype with **Firebase Realtime Database** cloud sync and a **React + Vite** monitoring dashboard (`ColdChain Pro`).

> [!WARNING]
> **Prototype Scope**: This system uses a hobbyist DHT11 sensor (`0–50 °C`, `±2 °C`) powered via USB with RAM-only buffering. It is **not** a certified pharmaceutical cold-chain monitoring system.

---

## Architecture Overview

- **Local-First Firmware (`firmware/`)**: PlatformIO + ESP32 Arduino framework. Non-blocking `millis()` scheduling reads DHT11 (`GPIO 4`) every 2s, evaluates a three-state machine (`NORMAL` / `ALERT` / `SENSOR_ERROR`) with hysteresis (`30.5 °C` trigger, `29.5 °C` recovery), and drives local 16×2 I²C LCD (`0x27`, assumed `SDA=21`, `SCL=22`), Green LED (`GPIO 12`), Red LED (`GPIO 14`), and Buzzer (`GPIO 13`) independently of Wi-Fi or Firebase.
- **Cloud Sync (`firebase/`)**: Async `mobizt/FirebaseClient` (`UserAuth`) uploads buffered readings every 10s, publishes immutable alert events, syncs NTP UTC time (with explicit `uptime_ms` fallback), and validates remote `/config`.
- **Web Dashboard (`dashboard/`)**: Vite + React 18 + Recharts dashboard with real-time Firebase listeners, UTC vs. Uptime clock separation, strict read-only viewer boundaries, and a built-in **Simulation Mode** (`VITE_SIMULATION_MODE=true`) for testing without hardware.

---

## Clean-Clone Quick Start

### 1. Firmware (PlatformIO)

```bash
cp firmware/config.h.example firmware/src/config.h
# Edit firmware/src/config.h with your Wi-Fi & Firebase device credentials

cd firmware
pio test -e native      # Run host-side unit tests (19 tests, no hardware needed)
pio run -e esp32dev     # Compile ESP32 firmware
```

### 2. Dashboard (Simulation Mode — No Hardware or Firebase Required)

```bash
cd dashboard
npm ci
VITE_SIMULATION_MODE=true npm run dev
```

### 3. Dashboard (Live Firebase Mode)

```bash
cp dashboard/.env.example dashboard/.env
# Fill in VITE_FIREBASE_* and VITE_ADMIN_UID in dashboard/.env
cd dashboard
npm ci
npm run dev
```

---

## Verification Status

| Check | Scope | Status |
|---|---|---|
| Firmware ESP32 Build (`pio run -e esp32dev`) | Automated compilation | Verified |
| Firmware Native Unit Tests (`pio test -e native`) | Automated host C++ logic (19 tests) | Verified |
| Dashboard CI (`npm ci`, `lint`, `vitest`, `vite build`) | Automated JS/UI & simulation tests | Verified |
| Physical Hardware & Live Firebase Sync | ESP32 + DHT11 + LCD + live RTDB | **Pending manual verification** |

---

## Documentation

- [System Architecture](docs/architecture.md)
- [Data Flow & Timestamps](docs/data_flow.md)
- [Hardware Setup & Wiring](docs/hardware_setup.md)
- [Physical Hardware Verification Checklist](docs/hardware_verification.md)
- [Firmware Guide](docs/firmware_guide.md)
- [Dashboard Guide](docs/dashboard_guide.md)
- [Firebase Setup & Security Rules](docs/firebase_setup.md)
- [Firebase Data Schema](docs/firebase_schema.md)
- [Testing Guide](docs/testing_guide.md)
- [Contributing](CONTRIBUTING.md)

---

## License

License selection is **pending** user approval (no `LICENSE` file has been added yet).

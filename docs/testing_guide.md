# Testing Guide

Testing is strictly divided into three categories so automated host checks are never confused with physical hardware or live cloud verification.

---

## Category A — Firmware Host-Side Unit Tests (Automated, No Hardware)

Runs pure C++ modules (`AlertManager`, `sensor_validation`, `RingBuffer`, `config_validator`) using PlatformIO's `native` environment and Unity:

```bash
cd firmware
pio test -e native
```

---

## Category B — Dashboard Simulation & Component Tests (Automated, No Hardware)

Runs React component and simulation-mode tests using Vitest + React Testing Library in `jsdom`:

```bash
cd dashboard
npm ci
npm run lint
npm test -- --run
npm run build
```

---

## Category C — Physical Hardware & Live Cloud Verification (Manual)

Requires a physical ESP32 prototype and a configured Firebase project. See the step-by-step checklist in [docs/hardware_verification.md](hardware_verification.md).

# Dashboard Guide (ColdChain Pro)

## Environment Variables

Copy `dashboard/.env.example` to `dashboard/.env` (never commit `.env`):

| Variable | Purpose |
|---|---|
| `VITE_FIREBASE_API_KEY` | Firebase Web App API key |
| `VITE_FIREBASE_AUTH_DOMAIN` | Firebase Auth domain |
| `VITE_FIREBASE_DATABASE_URL` | Existing RTDB endpoint (`asia-southeast1`) |
| `VITE_FIREBASE_PROJECT_ID` | Firebase project ID |
| `VITE_FIREBASE_STORAGE_BUCKET` | Firebase storage bucket |
| `VITE_FIREBASE_MESSAGING_SENDER_ID` | Firebase sender ID |
| `VITE_FIREBASE_APP_ID` | Firebase Web App ID |
| `VITE_SIMULATION_MODE` | Set `"true"` to start in Simulation Mode |
| `VITE_DEVICE_ID` | Default device ID (`esp32-unit-01`) |
| `VITE_ADMIN_UID` | Provisioned Firebase Admin UID (required to unlock UI editing) |

## Simulation Mode vs. Live Mode

- **Simulation Mode** runs an in-memory 2s telemetry generator demonstrating `NORMAL`, `ALERT` (`> 30.5 °C`), hysteresis dead band (`29.5–30.5 °C`), `TEMP_RESOLVED` (`< 29.5 °C`), and `SENSOR_ERROR` / `SENSOR_RECOVERED`.
- It displays a persistent banner: **`SIMULATION MODE — DATA IS NOT FROM A PHYSICAL DEVICE`**.
- Live Firebase errors never silently fall back to simulation data.

## Safety & Access Boundaries

- **Anonymous Viewers**: Read-only access to telemetry, charts, alerts, and configuration.
- **Administrator**: Google Sign-In + `ADMIN_UID_HERE` in `firebase/database.rules.json` (provisioned in Stage 4).
- **`buzzer_enabled` Scope**: Mutes the temperature-alert buzzer only; `SENSOR_ERROR` fault buzzer indication is never muted.

## Scripts

```bash
cd dashboard
npm ci                  # Install exact dependencies
npm run lint            # ESLint check
npm test -- --run       # Run Vitest + React Testing Library suite
npm run build           # Production Vite bundle
```

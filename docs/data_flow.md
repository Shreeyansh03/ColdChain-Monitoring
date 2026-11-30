# Data Flow & Synchronization

## Local vs. Cloud Execution

Local hardware monitoring operates on a **2-second** non-blocking `millis()` cycle and **never** waits on Wi-Fi or Firebase:

```
[Every 2000 ms]
  DHT11 (GPIO 4) ──► sensor_validation.h (0–50°C, 20–90% RH)
                          │
                          ▼
                     AlertManager (NORMAL / ALERT / SENSOR_ERROR)
                          │
            ┌─────────────┼─────────────┐
            ▼             ▼             ▼
      LCD (0x27)    LEDs & Buzzer   RingBuffer (RAM, cap 10 ≈ 20s)
                                        │
[Every 10000 ms when Wi-Fi + Auth ready]│
                                        ▼
                          FirebaseClient (async set/push)
                                        │
        ┌───────────────────────────────┼───────────────────────┐
        ▼                               ▼                       ▼
 /readings/latest               /readings/history           /alerts
 (overwritten)                  (push-keyed log)       (immutable events)
```

## Timestamp Separation

- When SNTP is synchronized (`time(nullptr) > 1700000000`), readings carry `"ts_type": "utc_ms"` with Unix epoch milliseconds.
- Before SNTP sync (or offline), readings carry `"ts_type": "uptime_ms"` with `millis()` since boot.
- The dashboard (`HistoryChart.jsx` and `AlertLog.jsx`) keeps UTC and Uptime records strictly separated and never sorts or plots them on the same time axis.

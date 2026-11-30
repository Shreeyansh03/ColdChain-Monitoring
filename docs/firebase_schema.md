# Firebase Realtime Database Schema

**Database URL**: `https://cold-chain-monitor-96bc9-default-rtdb.asia-southeast1.firebasedatabase.app/`

---

## Top-Level Structure

```jsonc
{
  "readings": {
    "latest": {
      "temperature":  27.4,
      "humidity":     65.2,
      "alert":        false,
      "fault":        false,
      "valid":        true,
      "timestamp":    1748000000000,
      "ts_type":      "utc_ms",         // "utc_ms" | "uptime_ms"
      "device_id":    "esp32-unit-01",
      "firmware_ver": "1.0.0"
    },
    "history": {
      "-OAbc123XYZ": {
        "temperature":  27.4,
        "humidity":     65.2,
        "alert":        false,
        "fault":        false,
        "valid":        true,
        "timestamp":    1748000000000,
        "ts_type":      "utc_ms",
        "device_id":    "esp32-unit-01"
      }
    }
  },
  "config": {
    "temp_threshold":     30.0,         // °C (0.0–50.0 for DHT11)
    "hysteresis_high":     0.5,         // Alert activates above (threshold + hysteresis_high)
    "hysteresis_low":      0.5,         // Alert clears below (threshold - hysteresis_low)
    "read_interval_ms":   2000,         // Minimum 2000 ms (DHT11 datasheet)
    "upload_interval_ms": 10000,        // Clamped >= read_interval_ms
    "buzzer_enabled":     true          // Mutes ALERT buzzer only; never mutes SENSOR_ERROR
  },
  "alerts": {
    "-OAbc456ABC": {
      "type":      "TEMP_EXCEEDED",     // Immutable event: TEMP_EXCEEDED | TEMP_RESOLVED | SENSOR_ERROR | SENSOR_RECOVERED
      "value":     31.2,                // °C at transition (null if SENSOR_ERROR)
      "threshold": 30.0,
      "timestamp": 1748000000000,
      "ts_type":   "utc_ms",
      "device_id": "esp32-unit-01"
    }
  },
  "devices": {
    "esp32-unit-01": {
      "last_seen":    1748000000000,
      "ts_type":      "utc_ms",
      "firmware_ver": "1.0.0",
      "ip_address":   "192.168.1.50",
      "wifi_rssi":    -65,
      "uptime_ms":    3600000,
      "status":       "online"
    }
  }
}
```

## Timestamp Semantics

- `"utc_ms"`: Unix epoch milliseconds from SNTP (`pool.ntp.org` / `time.nist.gov`).
- `"uptime_ms"`: Milliseconds since ESP32 boot (`millis()`), used when NTP has not yet synchronized.
- **Rule**: Never sort or compare `"utc_ms"` and `"uptime_ms"` timestamps on the same axis.

## Alert Event Types (Immutable)

Events under `/alerts` are write-once audit records:
- `TEMP_EXCEEDED`: Temperature rose above `temp_threshold + hysteresis_high` (default `> 30.5 °C`).
- `TEMP_RESOLVED`: Temperature fell below `temp_threshold - hysteresis_low` (default `< 29.5 °C`).
- `SENSOR_ERROR`: 3 consecutive invalid/NaN/out-of-range DHT11 reads.
- `SENSOR_RECOVERED`: Valid DHT11 reading restored after `SENSOR_ERROR`.

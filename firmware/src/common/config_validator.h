// =============================================================================
// common/config_validator.h — Remote configuration validation (pure C++)
//
// Validates and clamps configuration values received from Firebase /config
// so that invalid or out-of-range values can never compromise local monitoring
// or violate DHT11 hardware limits.
// =============================================================================
#pragma once

#include <stdint.h>
#include <math.h>
#include "sensor/sensor_validation.h"

struct RemoteConfig {
    float    tempThreshold;     // °C, valid [0.0, 50.0] (DHT11 range)
    float    hysteresisHigh;    // °C, valid [0.1, 10.0]
    float    hysteresisLow;     // °C, valid [0.1, 10.0]
    uint32_t readIntervalMs;    // ms, valid [2000, 60000]
    uint32_t uploadIntervalMs;  // ms, valid [readIntervalMs, 300000]
    bool     buzzerEnabled;     // Applies to ALERT only, never SENSOR_ERROR
};

// Safe bounds for remote configuration
static const uint32_t CONFIG_MIN_READ_INTERVAL_MS   = 2000UL;    // DHT11 minimum
static const uint32_t CONFIG_MAX_READ_INTERVAL_MS   = 60000UL;   // 1 minute max
static const uint32_t CONFIG_MAX_UPLOAD_INTERVAL_MS = 300000UL;  // 5 minutes max
static const float    CONFIG_MIN_HYSTERESIS_C       = 0.1f;
static const float    CONFIG_MAX_HYSTERESIS_C       = 10.0f;

// ---------------------------------------------------------------------------
// validateRemoteConfig()
// Clamps or reverts any out-of-range / NaN fields in `cfg` using `fallback`.
// Returns true if all fields were already within valid bounds, false if any
// field had to be corrected.
// ---------------------------------------------------------------------------
inline bool validateRemoteConfig(RemoteConfig& cfg, const RemoteConfig& fallback) {
    bool allValid = true;

    if (isnan(cfg.tempThreshold) ||
        cfg.tempThreshold < DHT11_TEMP_MIN ||
        cfg.tempThreshold > DHT11_TEMP_MAX) {
        cfg.tempThreshold = fallback.tempThreshold;
        allValid = false;
    }

    if (isnan(cfg.hysteresisHigh) ||
        cfg.hysteresisHigh < CONFIG_MIN_HYSTERESIS_C ||
        cfg.hysteresisHigh > CONFIG_MAX_HYSTERESIS_C) {
        cfg.hysteresisHigh = fallback.hysteresisHigh;
        allValid = false;
    }

    if (isnan(cfg.hysteresisLow) ||
        cfg.hysteresisLow < CONFIG_MIN_HYSTERESIS_C ||
        cfg.hysteresisLow > CONFIG_MAX_HYSTERESIS_C) {
        cfg.hysteresisLow = fallback.hysteresisLow;
        allValid = false;
    }

    if (cfg.readIntervalMs < CONFIG_MIN_READ_INTERVAL_MS) {
        cfg.readIntervalMs = CONFIG_MIN_READ_INTERVAL_MS;
        allValid = false;
    } else if (cfg.readIntervalMs > CONFIG_MAX_READ_INTERVAL_MS) {
        cfg.readIntervalMs = CONFIG_MAX_READ_INTERVAL_MS;
        allValid = false;
    }

    if (cfg.uploadIntervalMs < cfg.readIntervalMs) {
        cfg.uploadIntervalMs = cfg.readIntervalMs;
        allValid = false;
    } else if (cfg.uploadIntervalMs > CONFIG_MAX_UPLOAD_INTERVAL_MS) {
        cfg.uploadIntervalMs = CONFIG_MAX_UPLOAD_INTERVAL_MS;
        allValid = false;
    }

    return allValid;
}

// =============================================================================
// sensor/sensor_validation.h — Pure C++ DHT11 reading validation
//
// Header-only; no Arduino or hardware-library dependencies.
// Compiles in both the ESP32 Arduino environment and the native test env.
//
// DHT11 datasheet limits (source: Aosong DHT11 datasheet):
//   Temperature : 0 °C  to  50 °C   (accuracy ±2 °C, resolution 1 °C)
//   Humidity    : 20 %RH to  90 %RH (accuracy ±5 %RH, resolution 1 %RH)
//   Min sample period: ≥ 2 seconds (1 Hz recommended maximum)
// =============================================================================
#pragma once

#include <math.h>     // isnan(), NAN

// DHT11 datasheet measurement limits
static const float DHT11_TEMP_MIN  =  0.0f;    // °C
static const float DHT11_TEMP_MAX  = 50.0f;    // °C
static const float DHT11_HUM_MIN   = 20.0f;    // %RH
static const float DHT11_HUM_MAX   = 90.0f;    // %RH

// Minimum period between reads in milliseconds (DHT11 datasheet)
static const unsigned long DHT11_MIN_INTERVAL_MS = 2000UL;

// ---------------------------------------------------------------------------
// validateTemperature()
// Returns true if temp is a finite number within the DHT11 measurement range.
// ---------------------------------------------------------------------------
inline bool validateTemperature(float temp) {
    if (isnan(temp)) return false;
    return (temp >= DHT11_TEMP_MIN && temp <= DHT11_TEMP_MAX);
}

// ---------------------------------------------------------------------------
// validateHumidity()
// Returns true if hum is a finite number within the DHT11 measurement range.
// ---------------------------------------------------------------------------
inline bool validateHumidity(float hum) {
    if (isnan(hum)) return false;
    return (hum >= DHT11_HUM_MIN && hum <= DHT11_HUM_MAX);
}

// ---------------------------------------------------------------------------
// isValidReading()
// Returns true only when both temperature AND humidity pass validation.
// ---------------------------------------------------------------------------
inline bool isValidReading(float temp, float hum) {
    return validateTemperature(temp) && validateHumidity(hum);
}

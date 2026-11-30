// =============================================================================
// common/types.h — Shared data types for the Cold Chain Monitoring System
//
// This header uses only standard C/C++ types so that it compiles in both the
// Arduino (ESP32) environment and the native PlatformIO test environment.
// No Arduino.h, no hardware-library headers.
// =============================================================================
#pragma once

#include <stdint.h>   // uint32_t, uint8_t
#include <stddef.h>   // size_t
#include <math.h>     // NAN, isnan()

// ---------------------------------------------------------------------------
// SensorReading
// Raw, validated output from a single DHT11 measurement cycle.
// ---------------------------------------------------------------------------
struct SensorReading {
    float    temperature;   // °C  — valid range 0–50 per DHT11 datasheet
    float    humidity;      // %RH — valid range 20–90 per DHT11 datasheet
    bool     valid;         // false if the read failed or value is out of range
};

// ---------------------------------------------------------------------------
// AlertState
// The three mutually exclusive operational states of the alert manager.
// SENSOR_ERROR is a hardware-fault state; ALERT is a temperature-threshold
// state.  They are distinct and must not be conflated.
// ---------------------------------------------------------------------------
enum class AlertState : uint8_t {
    NORMAL,        // Temperature in range, sensor healthy
    ALERT,         // Temperature exceeds (threshold + hysteresis_high)
    SENSOR_ERROR   // Sensor producing invalid readings (consecutive failures)
};

// ---------------------------------------------------------------------------
// AlertEventType
// Immutable event record types emitted on state transitions.
// There is no "resolved" flag because events are write-once audit records.
// ---------------------------------------------------------------------------
enum class AlertEventType : uint8_t {
    TEMP_EXCEEDED,     // NORMAL → ALERT  : temperature crossed high band
    TEMP_RESOLVED,     // ALERT  → NORMAL : temperature crossed low band
    SENSOR_ERROR_ENTERED,  // * → SENSOR_ERROR : consecutive failures threshold met
    SENSOR_RECOVERED       // SENSOR_ERROR → * : valid readings restored
};

// ---------------------------------------------------------------------------
// AlertEvent
// Emitted at every state transition.  temperature may be NAN for sensor-fault
// events where no valid temperature exists.
// ---------------------------------------------------------------------------
struct AlertEvent {
    AlertEventType type;
    float          temperature;   // °C at transition time; NAN if unavailable
    float          threshold;     // Active threshold at transition time
};

// ---------------------------------------------------------------------------
// AlertResult
// Return value from AlertManager::evaluate().
// ---------------------------------------------------------------------------
struct AlertResult {
    AlertState state;      // Current state after evaluating the reading
    bool       hasEvent;   // true if a transition occurred this evaluation
    AlertEvent event;      // Valid only when hasEvent == true
};

// ---------------------------------------------------------------------------
// TimestampType
// Distinguishes NTP-synchronised UTC timestamps from device-uptime timestamps.
// The two must never be sorted or compared against each other as if equivalent.
// ---------------------------------------------------------------------------
enum class TimestampType : uint8_t {
    UPTIME_MS,   // millis() since boot — wraps at ~49 days; no calendar meaning
    UTC_MS       // Unix epoch milliseconds — requires NTP synchronisation
};

// ---------------------------------------------------------------------------
// SensorData
// A timestamped, validated reading stored in the ring buffer and later
// uploaded to Firebase.
// ---------------------------------------------------------------------------
struct SensorData {
    float         temperature;      // °C
    float         humidity;         // %RH
    bool          alert;            // Temperature threshold exceeded
    bool          fault;            // SENSOR_ERROR state active
    bool          valid;            // false if the sensor reading was rejected
    uint64_t      timestamp;        // Value whose meaning depends on tsType
    TimestampType tsType;           // UPTIME_MS or UTC_MS
    // device_id is added from config.h constants at upload time (Stage 2)
};

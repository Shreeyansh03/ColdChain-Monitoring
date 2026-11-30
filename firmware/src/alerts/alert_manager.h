// =============================================================================
// alerts/alert_manager.h — Three-state alert state machine
//
// Manages the NORMAL / ALERT / SENSOR_ERROR states for the cold-chain monitor.
// Pure C++; no Arduino or hardware-library headers.
// All hardware output (LED / buzzer) is performed by main.cpp based on the
// AlertState returned — not by this class.
// =============================================================================
#pragma once

#include "common/types.h"

class AlertManager {
public:
    // -------------------------------------------------------------------------
    // Constructor
    //  threshold      : User-facing temperature threshold (°C), e.g. 30.0
    //  hysteresisHigh : Alert ACTIVATES above (threshold + hysteresisHigh)
    //  hysteresisLow  : Alert DEACTIVATES below (threshold - hysteresisLow)
    //  failThreshold  : Consecutive invalid reads before SENSOR_ERROR is entered
    //  recoveryCount  : Consecutive valid reads before SENSOR_ERROR is cleared
    // -------------------------------------------------------------------------
    AlertManager(float threshold,
                 float hysteresisHigh,
                 float hysteresisLow,
                 int   failThreshold  = 3,
                 int   recoveryCount  = 1);

    // -------------------------------------------------------------------------
    // evaluate()
    // Process one SensorReading.  Returns the resulting state and an optional
    // AlertEvent if a state transition occurred.
    //
    // Key behaviours:
    //  - Invalid readings increment the consecutive-failure counter.
    //  - After failThreshold consecutive failures, state → SENSOR_ERROR.
    //  - On recovery from SENSOR_ERROR, the first valid reading is evaluated
    //    against the temperature threshold:
    //      · T > threshold + hysteresisHigh  → state = ALERT
    //      · otherwise                       → state = NORMAL
    //    This ensures the system never silently ignores a temperature event
    //    that occurred while the sensor was faulted.
    //  - In NORMAL / ALERT, hysteresis prevents rapid switching.
    // -------------------------------------------------------------------------
    AlertResult evaluate(const SensorReading& reading);

    // Current state (read-only accessor)
    AlertState getState() const { return _state; }

    // Active threshold (may be updated by remote config in Stage 2)
    float getThreshold() const { return _threshold; }
    void  setThreshold(float t) { _threshold = t; }

    // Hysteresis bands (may be updated by remote config)
    void  setHysteresis(float high, float low) {
        _hysteresisHigh = high;
        _hysteresisLow  = low;
    }

private:
    float      _threshold;
    float      _hysteresisHigh;
    float      _hysteresisLow;
    int        _failThreshold;
    int        _recoveryThreshold;

    AlertState _state;
    int        _consecutiveFailures;
    int        _consecutiveValid;

    // Build an event struct (helper)
    static AlertEvent makeEvent(AlertEventType type, float temp, float threshold);
};

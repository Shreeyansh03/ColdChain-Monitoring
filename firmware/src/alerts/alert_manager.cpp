// =============================================================================
// alerts/alert_manager.cpp — Three-state alert state machine (implementation)
// =============================================================================
#include "alerts/alert_manager.h"
#include <math.h>   // NAN

// ---------------------------------------------------------------------------
// Constructor
// ---------------------------------------------------------------------------
AlertManager::AlertManager(float threshold,
                           float hysteresisHigh,
                           float hysteresisLow,
                           int   failThreshold,
                           int   recoveryCount)
    : _threshold(threshold),
      _hysteresisHigh(hysteresisHigh),
      _hysteresisLow(hysteresisLow),
      _failThreshold(failThreshold),
      _recoveryThreshold(recoveryCount),
      _state(AlertState::NORMAL),
      _consecutiveFailures(0),
      _consecutiveValid(0)
{}

// ---------------------------------------------------------------------------
// evaluate()
// ---------------------------------------------------------------------------
AlertResult AlertManager::evaluate(const SensorReading& reading) {
    AlertResult result;
    result.state    = _state;
    result.hasEvent = false;
    result.event    = makeEvent(AlertEventType::TEMP_EXCEEDED, NAN, _threshold);

    // ── Path A: Invalid reading ────────────────────────────────────────────
    if (!reading.valid) {
        _consecutiveValid = 0;  // Reset recovery counter on any failure
        _consecutiveFailures++;

        if (_consecutiveFailures >= _failThreshold &&
            _state != AlertState::SENSOR_ERROR) {
            _state          = AlertState::SENSOR_ERROR;
            result.hasEvent = true;
            result.event    = makeEvent(AlertEventType::SENSOR_ERROR_ENTERED,
                                       NAN, _threshold);
        }

        result.state = _state;
        return result;
    }

    // ── Path B: Valid reading — recovering from SENSOR_ERROR ───────────────
    if (_state == AlertState::SENSOR_ERROR) {
        _consecutiveFailures = 0;
        _consecutiveValid++;

        if (_consecutiveValid >= _recoveryThreshold) {
            // Emit SENSOR_RECOVERED regardless of where we land next.
            result.hasEvent = true;
            result.event    = makeEvent(AlertEventType::SENSOR_RECOVERED,
                                       reading.temperature, _threshold);

            // Evaluate temperature against threshold using the entry band.
            // We do not know the state before the fault, so we apply the
            // high-band test to decide: alert only if clearly above threshold.
            if (reading.temperature > _threshold + _hysteresisHigh) {
                _state = AlertState::ALERT;
            } else {
                _state = AlertState::NORMAL;
            }

            _consecutiveValid = 0;
        }

        result.state = _state;
        return result;
    }

    // ── Path C: Valid reading in normal operation ──────────────────────────
    _consecutiveFailures = 0;
    _consecutiveValid    = 0;   // Not in error recovery, keep at zero

    if (_state == AlertState::NORMAL) {
        // Alert activates when temperature rises above (threshold + hysteresisHigh)
        if (reading.temperature > _threshold + _hysteresisHigh) {
            _state          = AlertState::ALERT;
            result.hasEvent = true;
            result.event    = makeEvent(AlertEventType::TEMP_EXCEEDED,
                                       reading.temperature, _threshold);
        }
    } else if (_state == AlertState::ALERT) {
        // Alert clears when temperature falls below (threshold - hysteresisLow)
        if (reading.temperature < _threshold - _hysteresisLow) {
            _state          = AlertState::NORMAL;
            result.hasEvent = true;
            result.event    = makeEvent(AlertEventType::TEMP_RESOLVED,
                                       reading.temperature, _threshold);
        }
    }

    result.state = _state;
    return result;
}

// ---------------------------------------------------------------------------
// makeEvent() — private helper
// ---------------------------------------------------------------------------
AlertEvent AlertManager::makeEvent(AlertEventType type, float temp, float threshold) {
    AlertEvent ev;
    ev.type        = type;
    ev.temperature = temp;
    ev.threshold   = threshold;
    return ev;
}

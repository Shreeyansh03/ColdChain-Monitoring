// =============================================================================
// sensor/ISensorReader.h — Abstract sensor interface
//
// Decouples alert logic and unit tests from the concrete DHT11 implementation.
// Tests inject a MockSensorReader; production code uses DHTSensor.
// =============================================================================
#pragma once
#include "common/types.h"

class ISensorReader {
public:
    virtual ~ISensorReader() = default;

    // Perform a single read attempt.
    // Implementations must enforce the sensor's minimum sample period.
    // Returns a SensorReading with valid=false on failure or out-of-range.
    virtual SensorReading read() = 0;
};

// =============================================================================
// sensor/dht_sensor.h — DHT11 hardware sensor wrapper
//
// Implements ISensorReader using the Adafruit DHT sensor library.
// Enforces the DHT11 minimum 2-second sampling period and validates readings
// against the DHT11 datasheet range (0–50°C, 20–90% RH).
// =============================================================================
#pragma once

#include <DHT.h>
#include "sensor/ISensorReader.h"
#include "sensor/sensor_validation.h"

class DHTSensor : public ISensorReader {
public:
    DHTSensor(uint8_t pin, uint8_t type);

    // Initialize GPIO / DHT library
    void begin();

    // Perform a read if at least DHT11_MIN_INTERVAL_MS has elapsed.
    // Returns SensorReading with valid=false on NaN, out-of-range, or if
    // called before the minimum interval has elapsed.
    SensorReading read() override;

private:
    DHT           _dht;
    unsigned long _lastReadMs;
    bool          _hasReadOnce;
};

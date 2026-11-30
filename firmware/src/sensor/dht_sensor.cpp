// =============================================================================
// sensor/dht_sensor.cpp — DHT11 hardware sensor wrapper implementation
// =============================================================================
#include "sensor/dht_sensor.h"
#include <Arduino.h>

DHTSensor::DHTSensor(uint8_t pin, uint8_t type)
    : _dht(pin, type),
      _lastReadMs(0),
      _hasReadOnce(false)
{}

void DHTSensor::begin() {
    _dht.begin();
}

SensorReading DHTSensor::read() {
    SensorReading reading;
    reading.temperature = NAN;
    reading.humidity    = NAN;
    reading.valid       = false;

    const unsigned long now = millis();
    if (_hasReadOnce && (now - _lastReadMs < DHT11_MIN_INTERVAL_MS)) {
        // Respect DHT11 2-second minimum sampling period
        return reading;
    }

    _lastReadMs  = now;
    _hasReadOnce = true;

    const float temp = _dht.readTemperature();
    const float hum  = _dht.readHumidity();

    if (!isValidReading(temp, hum)) {
        Serial.printf("[SENSOR] Invalid DHT11 read: T=%.2f, H=%.2f\n", temp, hum);
        return reading;
    }

    reading.temperature = temp;
    reading.humidity    = hum;
    reading.valid       = true;
    return reading;
}

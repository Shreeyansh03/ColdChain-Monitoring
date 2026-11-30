// =============================================================================
// display/lcd_display.cpp — 16x2 I2C LCD display manager implementation
// =============================================================================
#include "display/lcd_display.h"
#include <Arduino.h>
#include <Wire.h>
#include <stdio.h>
#include <string.h>

LCDDisplay::LCDDisplay(uint8_t addr, uint8_t cols, uint8_t rows,
                       uint8_t sdaPin, uint8_t sclPin)
    : _lcd(addr, cols, rows),
      _addr(addr),
      _cols(cols),
      _rows(rows),
      _sdaPin(sdaPin),
      _sclPin(sclPin),
      _available(false)
{}

bool LCDDisplay::begin() {
    Wire.begin(_sdaPin, _sclPin);
    Wire.beginTransmission(_addr);
    const uint8_t err = Wire.endTransmission();

    if (err != 0) {
        Serial.printf("[LCD] No I2C device found at 0x%02X (SDA=%u, SCL=%u, err=%u)\n",
                      _addr, _sdaPin, _sclPin, err);
        _available = false;
        return false;
    }

    _lcd.init();
    _lcd.backlight();
    _lcd.clear();
    _available = true;
    Serial.printf("[LCD] Initialized 16x2 LCD at 0x%02X (SDA=%u, SCL=%u)\n",
                  _addr, _sdaPin, _sclPin);
    return true;
}

void LCDDisplay::showStartup(const char* version) {
    if (!_available) return;
    char line2[17];
    snprintf(line2, sizeof(line2), "FW v%-12s", version ? version : "1.0.0");
    printPaddedLine(0, "Cold Chain Mon  ");
    printPaddedLine(1, line2);
}

void LCDDisplay::update(const SensorReading& reading, AlertState state, bool wifiConnected) {
    if (!_available) return;

    char line1[17];
    char line2[17];

    // Line 1: Temperature and Humidity (fits comfortably in 16 chars)
    // Example: "T:27.4C  H:65.0%" (16 chars)
    if (reading.valid && state != AlertState::SENSOR_ERROR) {
        snprintf(line1, sizeof(line1), "T:%4.1fC  H:%4.0f%%",
                 reading.temperature, reading.humidity);
    } else {
        snprintf(line1, sizeof(line1), "T:--.-C  H: --%%");
    }

    // Line 2: Operational state + optional offline indicator
    const char* wifiTag = wifiConnected ? "WF" : "--";
    switch (state) {
        case AlertState::NORMAL:
            snprintf(line2, sizeof(line2), "OK          [%s]", wifiTag);
            break;
        case AlertState::ALERT:
            snprintf(line2, sizeof(line2), "ALERT! HIGH [%s]", wifiTag);
            break;
        case AlertState::SENSOR_ERROR:
            snprintf(line2, sizeof(line2), "SENSOR ERR  [%s]", wifiTag);
            break;
    }

    printPaddedLine(0, line1);
    printPaddedLine(1, line2);
}

void LCDDisplay::printPaddedLine(uint8_t row, const char* text) {
    if (row >= _rows) return;

    char buf[17];
    size_t len = strlen(text);
    for (size_t i = 0; i < 16; ++i) {
        buf[i] = (i < len) ? text[i] : ' ';
    }
    buf[16] = '\0';

    _lcd.setCursor(0, row);
    _lcd.print(buf);
}

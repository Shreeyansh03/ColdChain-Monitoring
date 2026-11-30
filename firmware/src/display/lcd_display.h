// =============================================================================
// display/lcd_display.h — 16x2 I2C LCD display manager
//
// Realistic 16x2 layout:
//   Line 1 (16 chars): "T:27.4C  H:65.0%"  (or "T:--.-C  H:--.-%" on fault)
//   Line 2 (16 chars): "Status: OK      "  / "Status: ALERT!  " / "SENSOR ERR      "
//
// Gracefully degrades if the LCD does not acknowledge on the I2C bus.
// =============================================================================
#pragma once

#include <stdint.h>
#include <LiquidCrystal_I2C.h>
#include "common/types.h"

class LCDDisplay {
public:
    LCDDisplay(uint8_t addr, uint8_t cols, uint8_t rows,
               uint8_t sdaPin, uint8_t sclPin);

    // Initialize I2C bus and LCD.  Returns true if device responded at addr.
    bool begin();

    // Show a brief startup splash message
    void showStartup(const char* version);

    // Update the 16x2 display with current reading and alert state
    void update(const SensorReading& reading, AlertState state, bool wifiConnected);

    bool isAvailable() const { return _available; }

private:
    LiquidCrystal_I2C _lcd;
    uint8_t           _addr;
    uint8_t           _cols;
    uint8_t           _rows;
    uint8_t           _sdaPin;
    uint8_t           _sclPin;
    bool              _available;

    void printPaddedLine(uint8_t row, const char* text);
};

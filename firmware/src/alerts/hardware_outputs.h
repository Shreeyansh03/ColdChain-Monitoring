// =============================================================================
// alerts/hardware_outputs.h — Local LED and Buzzer output driver
//
// Drives physical GPIO outputs based on the current AlertState:
//   NORMAL       : Green LED ON,  Red LED OFF, Buzzer OFF
//   ALERT        : Green LED OFF, Red LED ON,  Buzzer ON (if buzzerEnabled)
//   SENSOR_ERROR : Green LED OFF, Red LED ON,  Buzzer non-blocking double-beep
//                                              (NOT muted by buzzerEnabled)
// =============================================================================
#pragma once

#include <stdint.h>
#include "common/types.h"

class HardwareOutputs {
public:
    HardwareOutputs(uint8_t greenLedPin, uint8_t redLedPin, uint8_t buzzerPin);

    void begin();

    // Call on every loop() iteration to update LEDs and non-blocking buzzer
    void update(AlertState state, bool buzzerEnabled, unsigned long nowMs);

private:
    uint8_t _greenPin;
    uint8_t _redPin;
    uint8_t _buzzerPin;

    // Non-blocking fault buzzer pattern (double-beep every 2000 ms)
    static bool computeFaultBuzzerState(unsigned long nowMs);
};

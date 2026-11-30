// =============================================================================
// alerts/hardware_outputs.cpp — Local LED and Buzzer output driver
// =============================================================================
#include "alerts/hardware_outputs.h"
#include <Arduino.h>

HardwareOutputs::HardwareOutputs(uint8_t greenLedPin, uint8_t redLedPin, uint8_t buzzerPin)
    : _greenPin(greenLedPin),
      _redPin(redLedPin),
      _buzzerPin(buzzerPin)
{}

void HardwareOutputs::begin() {
    pinMode(_greenPin, OUTPUT);
    pinMode(_redPin, OUTPUT);
    pinMode(_buzzerPin, OUTPUT);

    digitalWrite(_greenPin, LOW);
    digitalWrite(_redPin, LOW);
    digitalWrite(_buzzerPin, LOW);
}

void HardwareOutputs::update(AlertState state, bool buzzerEnabled, unsigned long nowMs) {
    switch (state) {
        case AlertState::NORMAL:
            digitalWrite(_greenPin, HIGH);
            digitalWrite(_redPin, LOW);
            digitalWrite(_buzzerPin, LOW);
            break;

        case AlertState::ALERT:
            digitalWrite(_greenPin, LOW);
            digitalWrite(_redPin, HIGH);
            digitalWrite(_buzzerPin, buzzerEnabled ? HIGH : LOW);
            break;

        case AlertState::SENSOR_ERROR:
            digitalWrite(_greenPin, LOW);
            digitalWrite(_redPin, HIGH);
            // Safety trade-off: SENSOR_ERROR fault indication is never muted
            // by remote buzzer_enabled=false.
            digitalWrite(_buzzerPin, computeFaultBuzzerState(nowMs) ? HIGH : LOW);
            break;
    }
}

bool HardwareOutputs::computeFaultBuzzerState(unsigned long nowMs) {
    // 2000 ms cycle:
    //   0..149 ms   : ON  (beep 1)
    //   150..299 ms : OFF
    //   300..449 ms : ON  (beep 2)
    //   450..1999ms : OFF
    const unsigned long phase = nowMs % 2000UL;
    return (phase < 150UL) || (phase >= 300UL && phase < 450UL);
}

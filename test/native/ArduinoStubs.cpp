// SPDX-License-Identifier: MIT
// Copyright (c) 2022-2026 Serkan KAYGIN
//
// Desktop stand-ins for the board functions declared in Arduino.h.
#include <chrono>
#include "Arduino.h"
#include "EEPROM.h"

EEPROMClass EEPROM;
NativeSerial Serial;

NativePinCall nativeLastPinCall = {0, 0, 0};
int nativePinReadValue = 0;

void pinMode(uint8_t pin, uint8_t mode) { nativeLastPinCall = {'M', pin, mode}; }
void digitalWrite(uint8_t pin, uint8_t val) { nativeLastPinCall = {'W', pin, val}; }
int digitalRead(uint8_t pin)
{
    nativeLastPinCall = {'R', pin, nativePinReadValue};
    return nativePinReadValue;
}
int analogRead(uint8_t pin)
{
    nativeLastPinCall = {'A', pin, nativePinReadValue};
    return nativePinReadValue;
}
void analogWrite(uint8_t pin, int val) { nativeLastPinCall = {'P', pin, val}; }

// real elapsed time, so Stream timeouts end
unsigned long millis(void)
{
    using namespace std::chrono;
    static const steady_clock::time_point start = steady_clock::now();
    return (unsigned long)duration_cast<milliseconds>(steady_clock::now() - start).count();
}

void delay(unsigned long) {}

// SPDX-License-Identifier: MIT
// Copyright (c) 2022-2026 Serkan KAYGIN
//
// Desktop stand-ins for the board functions declared in Arduino.h.
#include <chrono>
#include "Arduino.h"
#include "EEPROM.h"

EEPROMClass EEPROM;
NativeSerial Serial;

void pinMode(uint8_t, uint8_t) {}
void digitalWrite(uint8_t, uint8_t) {}
int digitalRead(uint8_t) { return 0; }
int analogRead(uint8_t) { return 0; }
void analogWrite(uint8_t, int) {}

// real elapsed time, so Stream timeouts end
unsigned long millis(void)
{
    using namespace std::chrono;
    static const steady_clock::time_point start = steady_clock::now();
    return (unsigned long)duration_cast<milliseconds>(steady_clock::now() - start).count();
}

void delay(unsigned long) {}

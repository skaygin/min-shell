// SPDX-License-Identifier: MIT
// Copyright (c) 2022-2026 Serkan KAYGIN
//
// Minimal Arduino API for the desktop (native) unit tests of MinShell.
// Only what the library and the tests use. Print and Stream are the real
// ArduinoCore-avr classes (LGPL-2.1, see their file headers), so output
// formatting matches the boards. Used only by env:native in platformio.ini;
// never part of the published library.
#ifndef MINSHELL_NATIVE_ARDUINO_H
#define MINSHELL_NATIVE_ARDUINO_H

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "avr/pgmspace.h"

// lets test and tester code tell the desktop build apart from a board build
#define MINSHELL_NATIVE 1

#define HIGH 0x1
#define LOW 0x0

#define INPUT 0x0
#define OUTPUT 0x1
#define INPUT_PULLUP 0x2

#define NUM_DIGITAL_PINS 20 // as on an Uno

typedef bool boolean;
typedef uint8_t byte;
typedef unsigned int word;

// I/O and time: stubs in ArduinoStubs.cpp (pins read 0, writes are ignored)
void pinMode(uint8_t pin, uint8_t mode);
void digitalWrite(uint8_t pin, uint8_t val);
int digitalRead(uint8_t pin);
int analogRead(uint8_t pin);
void analogWrite(uint8_t pin, int val);
unsigned long millis(void);
void delay(unsigned long ms);

#include "WString.h"
#include "Print.h"
#include "Stream.h"

// Serial for the desktop build of the tester (pio run -e native): output is
// discarded, there is never input. Defined in ArduinoStubs.cpp.
class NativeSerial : public Stream
{
public:
    void begin(unsigned long) {}
    void end() {}
    int available() override { return 0; }
    int read() override { return -1; }
    int peek() override { return -1; }
    size_t write(uint8_t) override { return 1; }
    using Print::write;
    operator bool() { return true; }
};
extern NativeSerial Serial;

// The pin functions do nothing on the desktop. They keep the last call, so a test can
// check what a command passed on, and the two read functions return a value the test sets.
struct NativePinCall
{
    char function; // 'M' pinMode, 'W' digitalWrite, 'R' digitalRead, 'A' analogRead, 'P' analogWrite, 0 none
    uint8_t pin;
    int value; // mode or written value; for the read functions the value returned
};
extern NativePinCall nativeLastPinCall;
extern int nativePinReadValue;

#endif // MINSHELL_NATIVE_ARDUINO_H

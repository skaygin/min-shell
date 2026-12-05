// SPDX-License-Identifier: MIT
// Copyright (c) 2026 Serkan KAYGIN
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

#define HIGH 0x1
#define LOW 0x0

#define INPUT 0x0
#define OUTPUT 0x1
#define INPUT_PULLUP 0x2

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

#endif // MINSHELL_NATIVE_ARDUINO_H

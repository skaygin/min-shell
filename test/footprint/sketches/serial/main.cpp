// SPDX-License-Identifier: MIT
// Copyright (c) 2022-2026 Serkan KAYGIN
//
// Comparator: serial echo without the shell.
#include <Arduino.h>
void setup() { Serial.begin(9600); }
void loop()
{
    if (Serial.available())
        Serial.write(Serial.read());
}

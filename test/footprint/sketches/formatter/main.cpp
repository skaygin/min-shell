// SPDX-License-Identifier: MIT
// Copyright (c) 2022-2026 Serkan KAYGIN
//
// Shell core with a single command that writes its answer with the formatter.
#include <Arduino.h>
#include <MinShell.h>
#include <MinShellFormatter.h>

// volatile: the compiler must not know the format and the values
volatile uint8_t format = SHELL_FORMAT_TXT;
volatile uint16_t status = 0x0040;
volatile int16_t count = 123;
volatile bool on = true;

SHELL_COMMAND_HANDLER(STAT, request, response, "Prints the status.")
{
    ShellOutput.begin(response, format);
    ShellOutput.beginObject();
    ShellOutput.beginMember(F("status"));
    ShellOutput.write((uint16_t)status, HEX);
    ShellOutput.beginMember(F("output"));
    ShellOutput.write(on ? F("ON") : F("OFF"));
    ShellOutput.beginMember(F("count"));
    ShellOutput.write((int16_t)count);
    ShellOutput.endObject();
    return 0;
}

SHELL_COMMANDS(commands){
    SHELL_COMMAND(STAT),
    SHELL_COMMANDS_END};

void setup()
{
    Serial.begin(9600);
    Shell.begin(commands, F(">"));
    Shell.addEndpoint(Serial);
}
void loop() { Shell.tick(); }

// SPDX-License-Identifier: MIT
// Copyright (c) 2022-2026 Serkan KAYGIN
//
// Shell core with a single command, no built-in commands.
#include <Arduino.h>
#include <MinShell.h>

SHELL_COMMAND_HANDLER(VER, request, response, "Displays firmware version.")
{
    response.print(F("1.0"));
    return 0;
}

SHELL_COMMANDS(commands){
    SHELL_COMMAND(VER),
    SHELL_COMMANDS_END};

void setup()
{
    Serial.begin(9600);
    Shell.begin(commands, F(">"));
    Shell.addEndpoint(Serial);
}
void loop() { Shell.tick(); }

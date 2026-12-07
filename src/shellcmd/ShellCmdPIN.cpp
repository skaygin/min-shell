// SPDX-License-Identifier: MIT
// Copyright (c) 2022-2026 Serkan KAYGIN
#include "ShellCmdPIN.h"

// A pin number the board does not have is not passed on: the cores do not check it.
// Compared here and not by readInt(): a range given to the reader costs about 90 bytes
// more on AVR. The cast makes a negative number too large.
SHELL_IMPLEMENT_COMMAND_HANDLER(PIN, request, response)
{
    int16_t pin;
    if (request.readInt(&pin) <= 0 || (uint16_t)pin >= NUM_DIGITAL_PINS)
        return SHELL_ERR_BAD_ARGUMENT;
    uint8_t value;
    PGM_P options = PSTR("LOW|HIGH|INPUT|OUTPUT|PULLUP");
    int8_t ret = request.readEnum(&value, options);
    if (ret < 0)
        return SHELL_ERR_BAD_ARGUMENT;
    if (ret)
    {
        if (value < 2) // low,high
            digitalWrite(pin, value);
        else // input,output,pullup
            // the mode constants differ between platforms (AVR 0, 1, 2; ESP32 1, 3, 5)
            pinMode(pin, value == 2 ? INPUT : value == 3 ? OUTPUT : INPUT_PULLUP);
    }
    else
        value = digitalRead(pin);
    response.print(pin);
    response.write(' ');
    shellPrintEnum(response, value, options);
    return SHELL_OK;
}

SHELL_IMPLEMENT_COMMAND_HANDLER(APIN, request, response)
{
    int16_t pin;
    if (request.readInt(&pin) <= 0 || (uint16_t)pin >= NUM_DIGITAL_PINS)
        return SHELL_ERR_BAD_ARGUMENT;
    int16_t value;
    int8_t ret = request.readInt(&value);
    if (ret < 0)
        return SHELL_ERR_BAD_ARGUMENT;
    if (!ret)
        value = analogRead(pin);
    else
        analogWrite(pin, value);
    response.print(pin);
    response.write(' ');
    response.print(value);
    return SHELL_OK;
}

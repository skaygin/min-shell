// SPDX-License-Identifier: MIT
// Copyright (c) 2022-2026 Serkan KAYGIN
#include "ShellCmdRESET.h"
#ifdef __AVR__
#include <avr/wdt.h>
#endif

SHELL_IMPLEMENT_COMMAND_HANDLER(RESET, request, response)
{
#ifdef __AVR__

    wdt_disable();
    wdt_enable(WDTO_15MS);
    delay(100);
    wdt_disable();
    response.println(F("WDT reset failed."));
    delay(100);
    void (*swreset)(void) = 0;
    swreset();
#elif defined(ARDUINO_ARCH_ESP32)
    ESP.restart();
#endif
    return SHELL_ERR_ILLEGAL_OPERATION; // should never come here
}

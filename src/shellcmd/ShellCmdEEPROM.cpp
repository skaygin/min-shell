/*
MIT License

Copyright (c) 2022 Serkan KAYGIN

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
#include "ShellCmdEEPROM.h"
#include <EEPROM.h>

// EEPROM size, a compile-time constant on AVR (same value as EEPROM.length()).
// ESP32 emulates the EEPROM in flash: the sketch calls EEPROM.begin(size) in setup()
// and that size is used here. Without begin() it is 0 and both commands answer
// "bad argument". Sizes above 32767 are not supported (addresses are int16_t).
#if defined(ARDUINO_ARCH_ESP32)
#define SHELL_EEPROM_SIZE ((int16_t)EEPROM.length())
#elif defined(E2END)
#define SHELL_EEPROM_SIZE (E2END + 1)
#else
#define SHELL_EEPROM_SIZE 1024 // native test build: same size as test/native/EEPROM.h
#endif

// EEREAD <addr> [<count>]: count defaults to 256; reading stops at the end of the EEPROM
SHELL_IMPLEMENT_COMMAND_HANDLER(EEREAD, request, response)
{
    int16_t address;
    if (request.readInt(&address) <= 0 || address < 0 || address >= SHELL_EEPROM_SIZE)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    int16_t count = 256;
    if (request.readInt(&count) < 0 || count <= 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    while (count-- && address < SHELL_EEPROM_SIZE)
    {
        uint8_t value = EEPROM.read(address++);
        if (value < 16)
            response.write('0');
        response.print(value, HEX);
    }
    return 0;
}

// value of an uppercase hex digit, 0xff if c is not one
static uint8_t hexDigit(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'A' && c <= 'F')
        return c - ('A' - 10);
    return 0xff;
}

// EEWRITE <addr> <hexbytes>: one or more hex strings, each with an even number of digits.
// The whole command is checked first; nothing is written if any part is bad or does
// not fit into the EEPROM.
SHELL_IMPLEMENT_COMMAND_HANDLER(EEWRITE, request, response)
{
    int16_t address;
    if (request.readInt(&address) <= 0 || address < 0 || address >= SHELL_EEPROM_SIZE)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    char *hexstr;
    char *data = 0;
    int16_t end = address;
    int len;
    while ((len = request.readString(&hexstr, true)))
    {
        if (len & 1)
            return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
        if (!data)
            data = hexstr;
        for (char *p = hexstr; *p; p++)
            if (hexDigit(*p) > 15)
                return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
        end += len / 2;
    }
    if (!data || end > SHELL_EEPROM_SIZE)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    while (address < end)
    {
        while (!*data) // separators between the strings are now 0
            data++;
        uint8_t value = hexDigit(*data++) << 4;
        EEPROM.write(address++, value | hexDigit(*data++));
    }
#ifdef ARDUINO_ARCH_ESP32
    if (!EEPROM.commit()) // nothing reaches the flash before commit()
        return SHELL_RESPONSE_ERR_IO_ERROR;
#endif
    return 0;
}
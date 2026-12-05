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
// Tester firmware: built by `pio run`. Left out of test builds, which are compiled
// together with this folder (test_build_src) and have their own setup/loop.
#ifndef PIO_UNIT_TESTING

#include <Arduino.h>

#include <MinShell.h>
#include <MinShellCmd.h>
#ifdef ARDUINO_ARCH_ESP32
#include <EEPROM.h>
#endif

SHELL_COMMAND_HANDLER(BYTE, request, response, "Conversion for uint8. <value>")
{
    uint8_t v;
    if (request.readInt(&v) <= 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    response.print(v);
    return 0;
}

SHELL_COMMAND_HANDLER(SBYTE, request, response, "Conversion for int8. <value>")
{
    int8_t v;
    if (request.readInt(&v) <= 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    response.print(v);
    return 0;
}

SHELL_COMMAND_HANDLER(WORD, request, response, "Conversion for uint16. <value>")
{
    uint16_t v;
    if (request.readInt(&v) <= 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    response.print(v);
    return 0;
}

SHELL_COMMAND_HANDLER(SHORT, request, response, "Conversion for int16. <value>")
{
    int16_t v;
    if (request.readInt(&v) <= 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    response.print(v);
    return 0;
}

SHELL_COMMAND_HANDLER(LONG, request, response, "Conversion for int32. <value>")
{
    int32_t v;
    if (request.readInt(&v) <= 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    response.print(v);
    return 0;
}

SHELL_COMMAND_HANDLER(ULONG, request, response, "Conversion for uint32. <value>")
{
    uint32_t v;
    if (request.readInt(&v) <= 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    response.print(v);
    return 0;
}

SHELL_COMMAND_HANDLER(DEC, request, response, "Conversion for decimal. <value>")
{
    int32_t v;
    if (request.readDecimal(2, &v) <= 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    response.print(v);
    return 0;
}

SHELL_COMMAND_HANDLER(HEX, request, response, "Conversion for hexadecimal. <value>")
{
    uint32_t v;
    if (request.readHex(&v) <= 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    response.print(v);
    return 0;
}

SHELL_DECLARE_COMMAND_HANDLER(LOGIN, "Logs in and enables user commands.");
SHELL_DECLARE_COMMAND_HANDLER(LOGOUT, "Logs out and disables user commands.");

SHELL_COMMAND_HANDLER(VER, request, response, "Displays firmware version.")
{
    response.print(F("Tester Version 1.0"));
    return 0;
}

DECLARE_SHELL_COMMANDS(user_commands){
    SHELL_COMMAND(VER),
    SHELL_COMMAND(PIN),
    SHELL_COMMAND(APIN),
    SHELL_COMMAND(BYTE),
    SHELL_COMMAND(SBYTE),
    SHELL_COMMAND(WORD),
    SHELL_COMMAND(SHORT),
    SHELL_COMMAND(LONG),
    SHELL_COMMAND(ULONG),
    SHELL_COMMAND(DEC),
    SHELL_COMMAND(HEX),
    // SHELL_COMMAND(EEREAD),
    // SHELL_COMMAND(EEWRITE),
    SHELL_COMMAND(RESET),
    SHELL_COMMAND(LOGOUT),
    SHELL_COMMAND(HELP),
    END_SHELL_COMMANDS};

DECLARE_SHELL_COMMANDS(login_commands){
    SHELL_COMMAND(LOGIN),
    SHELL_COMMAND(HELP),
    END_SHELL_COMMANDS};

DECLARE_SHELL_COMMANDS(admin_commands){
    SHELL_COMMAND(EEREAD),
    SHELL_COMMAND(EEWRITE),
    END_SHELL_COMMANDS};

SHELL_IMPLEMENT_COMMAND_HANDLER(LOGIN, request, response)
{
    Shell.setUserCommands(user_commands);
    Shell.setAdminCommands(admin_commands);
    response.print(F("User commands are available."));
    return 0;
}

SHELL_IMPLEMENT_COMMAND_HANDLER(LOGOUT, request, response)
{
    Shell.setUserCommands(login_commands);
    Shell.setAdminCommands(0);
    response.print(F("Logged out."));
    return 0;
}

void setup()
{
    Serial.begin(9600);
#ifndef MINSHELL_NATIVE
    while (!Serial)
        ; // wait for serial port to connect. Needed for native USB
#endif
#ifdef ARDUINO_ARCH_ESP32
    EEPROM.begin(1024); // EEREAD and EEWRITE use the size given here
#endif
    Shell.begin(login_commands, F(">>"));
    Shell.addEndpoint(Serial);
    Shell.removeEndpoint(Serial);
    Shell.addEndpoint(Serial);
    Shell.exec(F("VER"), Serial);
}

void loop()
{
    Shell.tick();
}

#ifdef MINSHELL_NATIVE
// desktop build (pio run -e native, shim in test/native/): run one loop, for debugging
int main()
{
    setup();
    loop();
    return 0;
}
#endif

#endif // PIO_UNIT_TESTING

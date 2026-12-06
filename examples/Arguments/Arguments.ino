/*
  MinShell example: every kind of argument a command can read.

  Open the serial monitor at 9600 baud and set its line ending to
  "Carriage return" or "Both NL & CR". Then type:
    SUM 2 -5          integers: prints -3
    SUM 0x10 3        integers may be hex with 0x: prints 19
    LEVEL 80          an integer with a range, here 0 to 100
    LEVEL             without an argument it prints the current value
    MASK 0B1          hex, with or without 0x: prints 0xB1
    VOLT 3.3          a decimal number, kept as an integer: prints 3300 mV
    COLOR green       one word out of a list: prints GREEN
    COLOR             prints the current colour
    TAG abc           one word, here turned into upper case: prints ABC (3)
    SAY Hello there   the rest of the line, spaces included
    HELP              lists the commands

  A reader returns > 0 when it read an argument, 0 when there is none left and
  < 0 when the argument is not valid. The variable is only changed when the
  result is > 0. So a required argument is checked with "<= 0" and an optional
  one with "< 0".
*/
#include <MinShell.h>

// Two integers. A value outside the type's range (here int16_t) is not valid.
SHELL_COMMAND_HANDLER(SUM, request, response, "Adds two integers. <a> <b>")
{
    int16_t a, b;
    if (request.readInt(&a) <= 0 || request.readInt(&b) <= 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    response.print((int32_t)a + b);
    return SHELL_RESPONSE_OK;
}

// An optional integer with its own range: LEVEL 101 is answered with an error.
SHELL_COMMAND_HANDLER(LEVEL, request, response, "Sets or prints the level. [<0..100>]")
{
    static uint8_t level = 50;
    if (request.readInt(&level, 0, 100) < 0) // missing is fine: level keeps its value
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    response.print(level);
    return SHELL_RESPONSE_OK;
}

// A hex number, at most FFFF here. readHex always gives a uint32_t.
SHELL_COMMAND_HANDLER(MASK, request, response, "Prints a hex number. <hex, up to FFFF>")
{
    uint32_t mask;
    if (request.readHex(&mask, 0, 0xFFFF) <= 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    response.print(F("0x"));
    response.print(mask, HEX);
    return SHELL_RESPONSE_OK;
}

// A decimal number without floating point: with 3 decimal places 3.3 is read
// as 3300. Further digits are cut off, so 1.23456 gives 1234.
SHELL_COMMAND_HANDLER(VOLT, request, response, "Reads a voltage. <volts, 0 to 5>")
{
    int32_t millivolts;
    if (request.readDecimal(3, &millivolts, 0, 5000) <= 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    response.print(millivolts);
    response.print(F(" mV"));
    return SHELL_RESPONSE_OK;
}

// One word out of a list, kept in flash. The words are numbered from 0, and
// the same list prints the word for a number.
const char COLORS[] PROGMEM = "RED|GREEN|BLUE";

SHELL_COMMAND_HANDLER(COLOR, request, response, "Sets or prints the colour. [RED|GREEN|BLUE]")
{
    static uint8_t color = 0;
    if (request.readEnum(&color, COLORS) < 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    ArgumentReader::printEnum(response, color, COLORS);
    return SHELL_RESPONSE_OK;
}

// One word. The pointer goes into the shell's line buffer: use the text before
// the handler returns, or copy it.
SHELL_COMMAND_HANDLER(TAG, request, response, "Prints a word in upper case and its length. <word>")
{
    char *word;
    int len = request.readString(&word, true); // true: convert to upper case
    if (len == 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    response.print(word);
    response.print(F(" ("));
    response.print(len);
    response.write(')');
    return SHELL_RESPONSE_OK;
}

// The rest of the line as one string.
SHELL_COMMAND_HANDLER(SAY, request, response, "Prints the text back. <text>")
{
    char *text;
    if (request.readToEnd(&text) == 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    response.print(text);
    return SHELL_RESPONSE_OK;
}

DECLARE_SHELL_COMMANDS(commands){
    SHELL_COMMAND(SUM),
    SHELL_COMMAND(LEVEL),
    SHELL_COMMAND(MASK),
    SHELL_COMMAND(VOLT),
    SHELL_COMMAND(COLOR),
    SHELL_COMMAND(TAG),
    SHELL_COMMAND(SAY),
    SHELL_COMMAND(HELP),
    END_SHELL_COMMANDS};

void setup()
{
    Serial.begin(9600);
    Shell.begin(commands, F(">"));
    Shell.addEndpoint(Serial);
}

void loop()
{
    Shell.tick();
}

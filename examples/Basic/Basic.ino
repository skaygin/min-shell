/*
  Basic MinShell example: control pins from the serial monitor.

  Open the serial monitor at 9600 baud and set its line ending to
  "Carriage return" or "Both NL & CR". A line ends with a carriage return;
  with "New Line" alone no command runs. Then type:
    HELP            lists the commands
    LED ON          turns the built-in LED on (LED OFF turns it off)
    MODE 13 OUT     makes pin 13 an output (pin 13 is the LED on Uno and Mega)
    DIO 13 ON       drives pin 13 high, DIO 13 OFF drives it low
    MODE 2 PULLUP   makes pin 2 an input with pull-up
    DIO 2           reads pin 2: ON, or OFF when it is connected to GND

  Commands and enum values are not case sensitive.
  MinShellCmd.h also offers ready-made PIN and APIN commands.
*/
#include <MinShell.h>

// Some boards do not name their LED, e.g. classic ESP32 dev boards, where it is
// usually on GPIO 2. Change the number to match your board.
#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif

// Argument readers return > 0 when an argument was read, 0 when it is missing
// and < 0 when it is not valid.

// Shared by LED and DIO; enum values are numbered from 0: OFF = 0, ON = 1.
const char STATES[] PROGMEM = "OFF|ON";

// A command is a handler function plus a help text.
// "request" reads the arguments, "response" prints the result.
SHELL_COMMAND_HANDLER(LED, request, response, "Switches the built-in LED. <ON|OFF>")
{
    uint8_t on;
    if (request.readEnum(&on, STATES) <= 0) // required: missing or unknown is an error
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    digitalWrite(LED_BUILTIN, on ? HIGH : LOW);
    ArgumentReader::printEnum(response, on, STATES);
    return SHELL_RESPONSE_OK;
}

SHELL_COMMAND_HANDLER(MODE, request, response, "Sets pin direction. <pin> <IN|OUT|PULLUP>")
{
    uint8_t pin, mode;
    if (request.readInt(&pin) <= 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    if (request.readEnum(&mode, PSTR("IN|OUT|PULLUP")) <= 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    pinMode(pin, mode == 0 ? INPUT : mode == 1 ? OUTPUT : INPUT_PULLUP);
    return SHELL_RESPONSE_OK;
}

// Writing ON to a pin that is not an output turns on its pull-up on AVR boards,
// so use MODE <pin> OUT first.
SHELL_COMMAND_HANDLER(DIO, request, response, "Reads a pin, or writes an output pin. <pin> [ON|OFF]")
{
    uint8_t pin, on;
    if (request.readInt(&pin) <= 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    int8_t got = request.readEnum(&on, STATES); // optional: missing means read
    if (got < 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    if (got > 0)
        digitalWrite(pin, on ? HIGH : LOW);
    else
        on = digitalRead(pin) == HIGH;
    response.print(pin);
    response.write(' ');
    ArgumentReader::printEnum(response, on, STATES);
    return SHELL_RESPONSE_OK;
}

// The command table, kept in flash. HELP is a built-in command.
DECLARE_SHELL_COMMANDS(commands){
    SHELL_COMMAND(LED),
    SHELL_COMMAND(MODE),
    SHELL_COMMAND(DIO),
    SHELL_COMMAND(HELP),
    END_SHELL_COMMANDS};

void setup()
{
    pinMode(LED_BUILTIN, OUTPUT);
    Serial.begin(9600);
    Shell.begin(commands, F(">"));
    Shell.addEndpoint(Serial); // any Stream can be an endpoint
}

void loop()
{
    Shell.tick(); // reads input and runs commands
}

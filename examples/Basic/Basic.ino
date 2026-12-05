/*
  Basic MinShell example: switch the built-in LED from the serial monitor.

  Open the serial monitor at 9600 baud (line ending: newline) and type:
    LED 1     turns the LED on
    LED 0     turns the LED off
    HELP      lists the commands
*/
#include <MinShell.h>

// One command = one handler function plus a help text.
// "request" reads the arguments, "response" prints the result.
SHELL_COMMAND_HANDLER(LED, request, response, "Switches the built-in LED. <0|1>")
{
    uint8_t on;
    if (request.readInt(&on, 0, 1) < 0) // only 0 or 1 is accepted
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    digitalWrite(LED_BUILTIN, on ? HIGH : LOW);
    response.print(on ? F("ON") : F("OFF"));
    return SHELL_RESPONSE_OK;
}

// The command table, kept in flash.
DECLARE_SHELL_COMMANDS(commands){
    SHELL_COMMAND(LED),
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

// Shell with one command plus the built-in commands.
#include <Arduino.h>
#include <MinShell.h>

SHELL_COMMAND_HANDLER(VER, request, response, "Displays firmware version.")
{
    response.print(F("1.0"));
    return 0;
}

DECLARE_SHELL_COMMANDS(commands){
    SHELL_COMMAND(VER),
    SHELL_COMMAND(FREEMEM),
    SHELL_COMMAND(RESET),
    SHELL_COMMAND(HELP),
    END_SHELL_COMMANDS};

void setup()
{
    Serial.begin(9600);
    Shell.begin(commands, F(">"));
    Shell.addEndpoint(Serial);
}
void loop() { Shell.tick(); }

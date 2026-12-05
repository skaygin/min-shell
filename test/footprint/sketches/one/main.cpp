// Shell core with a single command, no built-in commands.
#include <Arduino.h>
#include <MinShellCore.h>

SHELL_COMMAND_HANDLER(VER, request, response, "Displays firmware version.")
{
    response.print(F("1.0"));
    return 0;
}

DECLARE_SHELL_COMMANDS(commands){
    SHELL_COMMAND(VER),
    END_SHELL_COMMANDS};

void setup()
{
    Serial.begin(9600);
    Shell.begin(commands, F(">"));
    Shell.addEndpoint(Serial);
}
void loop() { Shell.tick(); }

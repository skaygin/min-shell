// Shell with built-in and optional commands (PIN, APIN, EEREAD, EEWRITE).
#include <Arduino.h>
#include <MinShell.h>
#include <MinShellCmd.h>

SHELL_COMMAND_HANDLER(VER, request, response, "Displays firmware version.")
{
    response.print(F("1.0"));
    return 0;
}

DECLARE_SHELL_COMMANDS(commands){
    SHELL_COMMAND(VER),
    SHELL_COMMAND(PIN),
    SHELL_COMMAND(APIN),
    SHELL_COMMAND(EEREAD),
    SHELL_COMMAND(EEWRITE),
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

/*
  MinShell example: commands that need a login.

  MinShell has no login of its own, but a sketch can swap the command table
  while it runs. This sketch starts with a table that holds only LOGIN and
  HELP. The right password switches to the full table; LOGOUT switches back.

  Open the serial monitor at 9600 baud with line ending "Carriage return" or
  "Both NL & CR" and type:
    LED ON        ERR:Unknown command   (not logged in)
    HELP          lists LOGIN and HELP
    LOGIN 0000    ERR:Illegal operation (wrong password)
    LOGIN 1234    Logged in.
    LED ON        ON
    HELP          lists LED, LOGOUT and HELP
    HELP -a       lists the admin table: RESET
    LOGOUT        Logged out.

  Things to know:
  - The tables belong to the shell, not to a port. With several endpoints a
    login on one port opens the commands on all of them.
  - The password is stored in flash as plain text and travels over the serial
    line as plain text. This keeps commands out of the way; it is not security.
  - The login is forgotten at a reset.
*/
#include <MinShell.h>

#ifndef LED_BUILTIN
#define LED_BUILTIN 2 // classic ESP32 dev boards do not name their LED
#endif

const char PASSWORD[] PROGMEM = "1234";

// LOGIN and LOGOUT use the tables and the tables list LOGIN and LOGOUT. So the
// two commands are declared first and their handlers follow after the tables.
SHELL_DECLARE_COMMAND_HANDLER(LOGIN, "Enables the other commands. <password>");
SHELL_DECLARE_COMMAND_HANDLER(LOGOUT, "Disables the commands again.");

const char STATES[] PROGMEM = "OFF|ON";

SHELL_COMMAND_HANDLER(LED, request, response, "Switches the built-in LED. <ON|OFF>")
{
    uint8_t on;
    if (request.readEnum(&on, STATES) <= 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    digitalWrite(LED_BUILTIN, on ? HIGH : LOW);
    ArgumentReader::printEnum(response, on, STATES);
    return SHELL_RESPONSE_OK;
}

// The table before the login.
DECLARE_SHELL_COMMANDS(login_commands){
    SHELL_COMMAND(LOGIN),
    SHELL_COMMAND(HELP),
    END_SHELL_COMMANDS};

// The table after the login.
DECLARE_SHELL_COMMANDS(user_commands){
    SHELL_COMMAND(LED),
    SHELL_COMMAND(LOGOUT),
    SHELL_COMMAND(HELP),
    END_SHELL_COMMANDS};

// A second table that is searched after the first one. Its commands work like
// the others, but HELP lists them only as HELP -a. Good for service commands.
DECLARE_SHELL_COMMANDS(admin_commands){
    SHELL_COMMAND(RESET),
    END_SHELL_COMMANDS};

SHELL_IMPLEMENT_COMMAND_HANDLER(LOGIN, request, response)
{
    char *password;
    if (request.readString(&password) == 0)
        return SHELL_RESPONSE_ERR_BAD_ARGUMENT;
    if (strcmp_P(password, PASSWORD) != 0)
        return SHELL_RESPONSE_ERR_ILLEGAL_OPERATION;
    Shell.setUserCommands(user_commands);
    Shell.setAdminCommands(admin_commands);
    response.print(F("Logged in."));
    return SHELL_RESPONSE_OK;
}

SHELL_IMPLEMENT_COMMAND_HANDLER(LOGOUT, request, response)
{
    Shell.setUserCommands(login_commands);
    Shell.setAdminCommands(0); // 0 removes the second table
    response.print(F("Logged out."));
    return SHELL_RESPONSE_OK;
}

void setup()
{
    pinMode(LED_BUILTIN, OUTPUT);
    Serial.begin(9600);
    Shell.begin(login_commands, F(">"));
    Shell.addEndpoint(Serial);
}

void loop()
{
    Shell.tick();
}

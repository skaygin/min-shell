/*
  MinShell example: commands behind a password or a service jumper.

  MinShell has no login of its own, but a sketch can swap the command tables
  while it runs. This sketch starts with a table that holds only LOGIN and
  HELP. The right password switches to the full table and adds a second table
  with service commands; LOGOUT switches back. A jumper does the same without
  a password: when pin 4 is connected to GND while the board starts, the sketch
  starts logged in.

  Wiring: none. For the jumper, a wire from pin 4 to GND.

  Serial monitor: 9600 baud, line ending "Carriage return" or "Both NL & CR".
  Started without the jumper, the sketch prints "Locked". Then:
    LED ON        ERR_08:Unknown command   (not logged in)
    HELP          lists LOGIN and HELP
    LOGIN 0000    ERR_06:Illegal operation (wrong password)
    LOGIN 1234    Logged in.
    LED ON        ON
    HELP          lists LED, LOGOUT and HELP
    HELP -a       lists the service commands: PIN and RESET
    PIN 4         4 HIGH
    LOGOUT        Logged out.

  Started with the jumper, it prints "Service mode" and LED, PIN and RESET
  work at once.

  Things to know:
  - The tables belong to the shell, not to a port. With several endpoints a
    login on one port opens the commands on all of them.
  - The password is stored in flash as plain text and travels over the serial
    line as plain text. This keeps commands out of the way; it is not security.
  - The login is forgotten at a reset.
  - The service commands are in the firmware and use flash also while they
    cannot be called.
*/
#include <MinShell.h>
#include <MinShellCommands.h> // PIN, RESET

#ifndef LED_BUILTIN
#define LED_BUILTIN 2 // classic ESP32 dev boards do not name their LED
#endif

const uint8_t SERVICE_PIN = 4; // connect to GND at start-up to start logged in
const char PASSWORD[] PROGMEM = "1234";
const char STATES[] PROGMEM = "OFF|ON";

// LOGIN and LOGOUT use the tables and the tables list LOGIN and LOGOUT. So the
// two commands are declared first and their handlers follow after the tables.
SHELL_DECLARE_COMMAND_HANDLER(LOGIN, "Enables the other commands. <password>");
SHELL_DECLARE_COMMAND_HANDLER(LOGOUT, "Disables the commands again.");

SHELL_COMMAND_HANDLER(LED, request, response, "Switches the built-in LED. <ON|OFF>")
{
    uint8_t on;
    if (request.readEnum(&on, STATES) <= 0)
        return SHELL_ERR_BAD_ARGUMENT;
    digitalWrite(LED_BUILTIN, on ? HIGH : LOW);
    shellPrintEnum(response, on, STATES);
    return SHELL_OK;
}

// The table before the login.
SHELL_COMMANDS(login_commands){
    SHELL_COMMAND(LOGIN),
    SHELL_COMMAND(HELP),
    SHELL_COMMANDS_END};

// The table after the login.
SHELL_COMMANDS(user_commands){
    SHELL_COMMAND(LED),
    SHELL_COMMAND(LOGOUT),
    SHELL_COMMAND(HELP),
    SHELL_COMMANDS_END};

// The advanced table: searched after the first one, and listed by HELP only
// as HELP -a.
SHELL_COMMANDS(service_commands){
    SHELL_COMMAND(PIN),
    SHELL_COMMAND(RESET),
    SHELL_COMMANDS_END};

void unlock()
{
    Shell.setCommands(user_commands);
    Shell.setAdvancedCommands(service_commands);
}

SHELL_IMPLEMENT_COMMAND_HANDLER(LOGIN, request, response)
{
    char *password;
    if (request.readString(&password) == 0)
        return SHELL_ERR_BAD_ARGUMENT;
    if (strcmp_P(password, PASSWORD) != 0)
        return SHELL_ERR_ILLEGAL_OPERATION;
    unlock();
    response.print(F("Logged in."));
    return SHELL_OK;
}

SHELL_IMPLEMENT_COMMAND_HANDLER(LOGOUT, request, response)
{
    Shell.setCommands(login_commands);
    Shell.setAdvancedCommands(0); // 0 removes the advanced table
    response.print(F("Logged out."));
    return SHELL_OK;
}

void setup()
{
    Serial.begin(9600);
    pinMode(LED_BUILTIN, OUTPUT);
    pinMode(SERVICE_PIN, INPUT_PULLUP);
    Shell.begin(login_commands, F(">"));
    Shell.addEndpoint(Serial);

    delay(10); // lets the pull-up settle before the pin is read
    if (digitalRead(SERVICE_PIN) == LOW)
    {
        unlock();
        Serial.println(F("Service mode"));
    }
    else
        Serial.println(F("Locked"));
    Serial.print('>'); // the shell prints its prompt only after an answer
}

void loop()
{
    Shell.tick();
}

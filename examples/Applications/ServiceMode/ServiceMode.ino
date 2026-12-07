/*
  MinShell example: service commands that exist only in service mode.

  The shell can hold a second command table, the advanced commands. This sketch sets
  it only when pin 3 is connected to GND while the board starts, for example
  by a jumper or a held button. A device in the field then answers only the
  everyday commands; on the bench, with the jumper in place, the service
  commands are there too.

  Open the serial monitor at 9600 baud with line ending "Carriage return" or
  "Both NL & CR".

  Started without the jumper, the sketch prints "Ready". Then:
    LED ON              ON
    EEREAD 0 4          ERR_08:Unknown command
    HELP                lists LED and HELP
    HELP -a             lists nothing

  Started with pin 3 connected to GND, it prints "Service mode". Then:
    LED ON              ON
    EEREAD 0 4          the first 4 EEPROM bytes, e.g. FFFFFFFF
    EEWRITE 0 01020304  writes 4 bytes
    PIN 3               3 LOW
    RESET               restarts the board
    HELP                lists LED and HELP, as before
    HELP -a             lists PIN, EEREAD, EEWRITE and RESET

  The advanced table is searched after the normal one, and HELP shows it only as
  HELP -a. Shell.setAdvancedCommands() can be called at any time, also from a
  command, and Shell.setAdvancedCommands(0) removes the table again.
*/
#ifdef ARDUINO_ARCH_ESP32
#include <EEPROM.h> // for EEPROM.begin() in setup()
#endif
#include <MinShell.h>
#include <MinShellCommands.h>

#ifndef LED_BUILTIN
#define LED_BUILTIN 2 // classic ESP32 dev boards do not name their LED
#endif

const uint8_t SERVICE_PIN = 3; // connect to GND at start-up for service mode

const char STATES[] PROGMEM = "OFF|ON";

SHELL_COMMAND_HANDLER(LED, request, response, "Switches the built-in LED. <ON|OFF>")
{
    uint8_t on;
    if (request.readEnum(&on, STATES) <= 0)
        return SHELL_ERR_BAD_ARGUMENT;
    digitalWrite(LED_BUILTIN, on ? HIGH : LOW);
    shellPrintEnum(response, on, STATES);
    return SHELL_OK;
}

// The everyday commands, always there.
SHELL_COMMANDS(commands){
    SHELL_COMMAND(LED),
    SHELL_COMMAND(HELP),
    SHELL_COMMANDS_END};

// The service commands. They are in the firmware in any case and use flash,
// but they can be called only after setAdvancedCommands().
SHELL_COMMANDS(service_commands){
    SHELL_COMMAND(PIN),
    SHELL_COMMAND(EEREAD),
    SHELL_COMMAND(EEWRITE),
    SHELL_COMMAND(RESET),
    SHELL_COMMANDS_END};

void setup()
{
    pinMode(LED_BUILTIN, OUTPUT);
    pinMode(SERVICE_PIN, INPUT_PULLUP);
#ifdef ARDUINO_ARCH_ESP32
    EEPROM.begin(256); // ESP32 needs the EEPROM size before EEREAD and EEWRITE
#endif
    Serial.begin(9600);
    Shell.begin(commands, F(">"));
    Shell.addEndpoint(Serial);

    delay(10); // lets the pull-up settle before the pin is read
    if (digitalRead(SERVICE_PIN) == LOW)
    {
        Shell.setAdvancedCommands(service_commands);
        Serial.println(F("Service mode"));
    }
    else
        Serial.println(F("Ready"));
    Serial.print('>'); // the shell prints its prompt only after an answer
}

void loop()
{
    Shell.tick();
}

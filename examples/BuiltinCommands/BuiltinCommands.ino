/*
  MinShell example: the ready-made commands.

  The library brings a few commands of its own. A command costs flash only when
  it is in a table, so list the ones you want and leave the others out.
    MinShell.h           HELP
    MinShellCommands.h   RESET, PIN, APIN, EEREAD, EEWRITE

  Wiring: none. For PIN 4, a wire from pin 4 to GND.

  Serial monitor: 9600 baud, line ending "Carriage return" or "Both NL & CR".
    PIN 13 OUTPUT       makes pin 13 an output (the LED on Uno and Mega)
    PIN 13 HIGH         drives it high: prints 13 HIGH
    PIN 13              reads it: prints 13 HIGH
    PIN 4 PULLUP        makes pin 4 an input with pull-up
    PIN 4               prints 4 HIGH, or 4 LOW when it is connected to GND
    APIN 0              analogRead: prints the pin and the value, e.g. 0 512
    APIN 9 128          analogWrite of 128 to pin 9
    EEWRITE 16 00FF12   writes the bytes 00 FF 12 to EEPROM address 16 and up
    EEREAD 16 3         reads 3 bytes: prints 00FF12
    RESET               restarts the board; the EEPROM keeps its content
    HELP                lists the commands, HELP PIN shows the syntax of PIN

  PIN and APIN refuse a pin number the board does not have, but they do not
  check whether a pin is safe to use. On classic ESP32 modules keep away from
  GPIO 6 to 11 (flash chip).
*/
#ifdef ARDUINO_ARCH_ESP32
#include <EEPROM.h> // for EEPROM.begin() in setup()
#endif
#include <MinShell.h>
#include <MinShellCommands.h>

SHELL_COMMANDS(commands){
    SHELL_COMMAND(PIN),
    SHELL_COMMAND(APIN),
    SHELL_COMMAND(EEREAD),
    SHELL_COMMAND(EEWRITE),
    SHELL_COMMAND(RESET),
    SHELL_COMMAND(HELP),
    SHELL_COMMANDS_END};

void setup()
{
    Serial.begin(9600);
#ifdef ARDUINO_ARCH_ESP32
    // ESP32 keeps the EEPROM content in flash and needs its size first.
    // EEREAD and EEWRITE work on the size given here.
    EEPROM.begin(256);
#endif
    Shell.begin(commands, F(">"));
    Shell.addEndpoint(Serial);
}

void loop()
{
    Shell.tick();
}

/*
  MinShell example: the same commands on two serial ports.

  Any Stream can be an endpoint. Here the USB serial port and a second
  hardware serial port (Serial1) both accept commands; a Bluetooth serial
  module wired to Serial1 makes the shell available over Bluetooth with no
  other change. Each answer goes to the port the command came from.

  Needs a board with a second serial port: an Arduino Mega or an ESP32. An Uno
  has only one.

  Wiring: a second serial adapter or a Bluetooth serial module on Serial1:
  Mega TX1 = 18, RX1 = 19; ESP32: the pins set below.

  Serial monitor, on both ports: 9600 baud, line ending "Carriage return" or
  "Both NL & CR".
    UPTIME        seconds since start
    ECHO hello    prints the text back
    HELP          lists the commands

  All endpoints share one line buffer, so send one command at a time: lines
  typed on two ports at the same moment get mixed.
*/
#include <MinShell.h>

#if !defined(HAVE_HWSERIAL1) && !defined(ARDUINO_ARCH_ESP32)
#error "This example needs a board with a second serial port (Serial1), e.g. Mega or ESP32."
#endif

// ESP32 only: pins of the second port. Change them to match your wiring.
#define SERIAL1_RX_PIN 16
#define SERIAL1_TX_PIN 17

SHELL_COMMAND_HANDLER(UPTIME, request, response, "Prints the seconds since start.")
{
    response.print(millis() / 1000);
    return SHELL_OK;
}

SHELL_COMMAND_HANDLER(ECHO, request, response, "Prints the text back. <text>")
{
    char *text;
    if (request.readToEnd(&text) <= 0) // the rest of the line, spaces included
        return SHELL_ERR_BAD_ARGUMENT;
    response.print(text);
    return SHELL_OK;
}

SHELL_COMMANDS(commands){
    SHELL_COMMAND(UPTIME),
    SHELL_COMMAND(ECHO),
    SHELL_COMMAND(HELP),
    SHELL_COMMANDS_END};

void setup()
{
    Serial.begin(9600);
#if defined(ARDUINO_ARCH_ESP32)
    Serial1.begin(9600, SERIAL_8N1, SERIAL1_RX_PIN, SERIAL1_TX_PIN);
#else
    Serial1.begin(9600);
#endif
    Shell.begin(commands, F(">"));
    Shell.addEndpoint(Serial);
    Shell.addEndpoint(Serial1); // up to SHELL_MAX_ENDPOINTS (4) streams
}

void loop()
{
    Shell.tick();
}

/*
  MinShell example: frames with a checksum, done in the sketch.

  The shell is made for a person at a terminal: a line ends with a carriage
  return and the answer ends with a new line. When a program talks to the board
  over a noisy line, a frame with a checksum is safer. The library has no
  framing of its own. Any Stream can be an endpoint, so the sketch puts a small
  Stream of its own between the port and the shell: ChecksumStream, in the
  second tab (ChecksumStream.h). The commands stay as they are.

  The frames look like the sentences of a GPS receiver:
    $<text>*<hh>
  <hh> is the XOR of all characters of <text>, as two hex digits. Everything
  before the $ is ignored. The answer is packed the same way and ends with a
  new line.

  Wiring: none.

  Serial monitor: 9600 baud, line ending "Carriage return" or "Both NL & CR".
  The sketch starts with plain text:
    VER                 Framing 1.0
    FRAMING CHECKED     CHECKED        (the last answer in plain text)
  From now on type frames:
    $VER*41             $Framing 1.0*57
    $LED ON*6C          $ON*01
    $LED ON*00          $ERR:Bad frame*65       (wrong checksum: nothing runs)
    $FOO*46             $ERR_08:Unknown command*27
    $FRAMING TEXT*65    $TEXT*1D       (the last answer in a frame)
    VER                 Framing 1.0

  After the $TEXT answer an empty line follows: the terminal's carriage return
  arrives when the port is back to plain text and is answered as an empty line.

  Letters count as typed: the checksum of "led on" differs from "LED ON".

  The same idea works for one endpoint out of several: give the shell the
  wrapped stream for the radio link and the plain Serial for the USB port.
*/
#include <MinShell.h>
#include "ChecksumStream.h"

#ifndef LED_BUILTIN
#define LED_BUILTIN 2 // classic ESP32 dev boards do not name their LED
#endif

ChecksumStream port(Serial); // the shell talks to "port", "port" talks to Serial

SHELL_COMMAND_HANDLER(VER, request, response, "Prints the version.")
{
    response.print(F("Framing 1.0"));
    return SHELL_OK;
}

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

const char FRAMINGS[] PROGMEM = "TEXT|CHECKED";

// The switch happens after the answer to this command, so the answer still
// arrives the way the command was sent.
SHELL_COMMAND_HANDLER(FRAMING, request, response, "Selects the framing. <TEXT|CHECKED>")
{
    uint8_t framing;
    if (request.readEnum(&framing, FRAMINGS) <= 0)
        return SHELL_ERR_BAD_ARGUMENT;
    port.setFramed(framing);
    shellPrintEnum(response, framing, FRAMINGS);
    return SHELL_OK;
}

SHELL_COMMANDS(commands){
    SHELL_COMMAND(VER),
    SHELL_COMMAND(LED),
    SHELL_COMMAND(FRAMING),
    SHELL_COMMAND(HELP),
    SHELL_COMMANDS_END};

void setup()
{
    Serial.begin(9600);
    pinMode(LED_BUILTIN, OUTPUT);
    Shell.begin(commands); // no prompt: it would become part of every frame
    Shell.addEndpoint(port);
}

void loop()
{
    Shell.tick();
}

# MinShell guide

The [README](https://github.com/skaygin/min-shell/blob/main/README.md) shows a first command,
the argument readers, the error codes and the built-in commands. This guide has the rest, in the
order a sketch usually needs it.

- [Arguments in detail](#arguments-in-detail)
- [Answers and error codes](#answers-and-error-codes)
- [Commands in several files](#commands-in-several-files)
- [Command tables and switching them](#command-tables-and-switching-them)
- [Running a command line from the sketch](#running-a-command-line-from-the-sketch)
- [Output formats](#output-formats)
- [Several endpoints](#several-endpoints)
- [Framing](#framing)
- [Network](#network)
- [Limits and build flags](#limits-and-build-flags)
- [Library version](#library-version)
- [A free memory command](#a-free-memory-command)
- [ESP32 notes](#esp32-notes)

## Arguments in detail

Arguments are separated by spaces and read in order. The number and enum readers return more
than 0 when an argument was read, 0 when it is missing and less than 0 when it is there but not
valid (not a number, out of range, unknown word). So a required argument is checked with `<= 0`
and an optional one with `< 0`:

```cpp
SHELL_COMMAND_HANDLER(TONE, request, response, "Plays a tone. <pin> <Hz> [<seconds>]")
{
    uint8_t pin;
    uint16_t hz;
    int32_t ms = 500;                                   // default when <seconds> is missing
    if (request.readInt(&pin, 2, 13) <= 0)              // required, 2..13
        return SHELL_ERR_BAD_ARGUMENT;
    if (request.readInt(&hz, 31, 20000) <= 0)           // required
        return SHELL_ERR_BAD_ARGUMENT;
    if (request.readDecimal(&ms, 3, 1, 60000) < 0)      // optional: "1.5" gives 1500
        return SHELL_ERR_BAD_ARGUMENT;
    tone(pin, hz, ms);
    return SHELL_OK;
}
```

`shellPrintEnum(response, index, options)` prints the word for an index, so the same
option string serves for reading and for printing.

Things to know:

- Strings are not copied. `readString` and `readToEnd` return pointers into the shell's line
  buffer, valid only until the handler returns.
- There is no floating point. `readDecimal` gives a scaled integer; extra digits are cut off.
- Declare the variables with fixed-width types such as `int32_t`, not `int` or `long`. Which plain
  type is 32 bits wide differs between the boards, and a sketch with `int` or `long` does not
  compile on every ESP32 core.
- Integers are decimal or, with `0x`, hex. `readHex` reads hex with or without `0x`.

[examples/Arguments](https://github.com/skaygin/min-shell/blob/main/examples/Arguments/Arguments.ino) has one command for each reader.

## Answers and error codes

Every command gets exactly one answer, sent to the port the command came from: what the handler
printed, or `ERR` with a code, then CR LF, then the prompt. The README has the table of the
return values and their answers.

- There is no `OK` text: an answer that does not start with `ERR` is a success. The text is for
  a person, the two-digit code for a program.
- A handler's own code is a negative number: `return -3;` is answered with `ERR-3`. It has no
  text: list the numbers in the documentation of your device.
- The shell itself answers `ERR_08:Unknown command` and `ERR_09:Command too long`. A handler
  returns only the codes of the table or a negative number: any other positive number is answered
  with `ERR_07:Unknown error`. The one exception is 8, which gives `ERR_08`; `HELP` returns
  it for a command name it does not find.
- An empty line is not an error; it gives a new prompt. Spaces in front of a command name are
  skipped.
- The prompt is printed after each answer, not at start-up.
- The shell does not echo what it receives.

In a handler, check the arguments first and print afterwards. What a handler prints before it
returns an error stays in the answer, in front of `ERR`, and a program that looks for `ERR` at
the start of the answer no longer finds it.

[examples/CustomErrors](https://github.com/skaygin/min-shell/blob/main/examples/CustomErrors/CustomErrors.ino) shows the built-in codes and a code
of its own in use.

## Commands in several files

To define a handler in one file and use it in a table in another, put
`SHELL_DECLARE_COMMAND_HANDLER(NAME, "help text");` in a header and
`SHELL_IMPLEMENT_COMMAND_HANDLER(NAME, request, response)` in the `.cpp` file:

```cpp
// valve.h
#include <MinShell.h>
SHELL_DECLARE_COMMAND_HANDLER(VALVE, "Opens or closes the valve. OPEN|CLOSE");

// valve.cpp
#include "valve.h"
SHELL_IMPLEMENT_COMMAND_HANDLER(VALVE, request, response)
{
    uint8_t open;
    if (request.readEnum(&open, PSTR("CLOSE|OPEN")) <= 0)
        return SHELL_ERR_BAD_ARGUMENT;
    shellPrintEnum(response, open, PSTR("CLOSE|OPEN"));
    return SHELL_OK;
}
```

The sketch includes `valve.h` and lists `SHELL_COMMAND(VALVE)` in its table.

## Command tables and switching them

`Shell.setCommands(table)` replaces the command table at run time. A second table, the advanced
commands, can be set with `Shell.setAdvancedCommands(table)` and removed again with
`Shell.setAdvancedCommands(0)`; its commands run like the others, but `HELP` does not list them,
only `HELP -a` does.

The shell checks nothing itself: the sketch decides when a table is set. This is enough to build
a login: start with a table that holds only a `LOGIN` command and switch the tables when the
password is right. MinShell has no login of its own;
[examples/Applications/Login](https://github.com/skaygin/min-shell/blob/main/examples/Applications/Login/Login.ino) shows one, and
also enables the same commands with a jumper at start-up.

## Running a command line from the sketch

A sketch can run a command line itself. `Shell.exec` writes the complete answer to the `Print`
it is given: the output or the `ERR` answer, the line end and the prompt.

```cpp
Shell.exec(F("PIN 13 HIGH"), Serial); // a line in flash

char line[] = "PIN 13 LOW";           // a line in RAM; the shell changes it while reading
Shell.exec(line, Serial);
```

- Call it from the sketch, not from inside a command handler: the shell has one reader for the
  arguments, and the running handler would lose its own.
- A line that is being typed on an endpoint at that moment is discarded.
- The shell prints nothing at start-up, not even a prompt. A sketch that wants a welcome message
  and a first prompt runs a command of its own in `setup()`.

See [examples/Applications/ScriptedStartup](https://github.com/skaygin/min-shell/blob/main/examples/Applications/ScriptedStartup/ScriptedStartup.ino).

## Output formats

A handler normally prints its answer itself. When the same answer has to suit a person, a program
and a spreadsheet, include `MinShellFormatter.h` as well. The handler then says what the answer
contains, and a format chosen at run time decides how it is printed:

```cpp
#include <MinShell.h>
#include <MinShellFormatter.h>

uint8_t format = SHELL_FORMAT_TXT; // changed by a command of the sketch, for example

SHELL_COMMAND_HANDLER(STAT, request, response, "Prints the status.")
{
    ShellOutput.begin(response, format);
    ShellOutput.beginObject();
    ShellOutput.beginMember(F("id"));
    ShellOutput.write((uint16_t)0x2A01, HEX);
    ShellOutput.beginMember(F("uptime"));
    ShellOutput.write(millis() / 1000);
    ShellOutput.beginMember(F("led"));
    ShellOutput.write(digitalRead(LED_BUILTIN) ? F("ON") : F("OFF"));
    ShellOutput.endObject();
    return SHELL_OK;
}
```

| Format | Answer |
|---|---|
| `SHELL_FORMAT_TXT` | `{id:0x2A01,uptime:12,led:"OFF"}` |
| `SHELL_FORMAT_JSON` | `{"id":"0x2A01","uptime":12,"led":"OFF"}` |
| `SHELL_FORMAT_CSV` | `0x2A01,12,OFF` |
| `SHELL_FORMAT_TAB` | the same with a tab instead of the comma |

`beginArray()` and `endArray()` enclose a list of values or objects. `write()` takes integers up
to 32 bits (with `HEX` as second argument: `0x` and two digits for every byte of the type), a
text in flash (`F("...")`) and `bool`; `writeNull()` writes `null`.

Things to know:

- To stay small the formatter checks nothing. Every `beginObject()` needs its `endObject()`, and
  a member name is followed by exactly one value, object or array. A wrong order gives a wrong
  text, not an error.
- TAB and CSV print the values only, without names and without a header line. Every further
  object starts a new line, so an array of objects becomes a table. A tab or comma inside a text
  is not escaped.
- JSON has no hex numbers; a hex value is written as a string.
- There is no floating point and no text from RAM.
- It costs 706 bytes of flash and 9 bytes of RAM on an Uno, compared with the shell with one
  command (the last row of the README's footprint table against the third). A sketch that does
  not include the header pays nothing.

[examples/Advanced/Formatter](https://github.com/skaygin/min-shell/blob/main/examples/Advanced/Formatter/Formatter.ino) has a
command that switches the format, an object and a table.

## Several endpoints

```cpp
Shell.addEndpoint(Serial);
Shell.addEndpoint(Serial1); // for example a Bluetooth serial module
```

Up to four streams by default. Each answer goes only to the stream that sent the command.
`Shell.removeEndpoint(stream)` takes a stream out again. To keep RAM use low, all endpoints share
one line buffer and one set of command tables:

- send one command at a time; lines typed on two ports at the same moment get mixed;
- a table switch (such as a login) applies to all ports;
- adding a fifth endpoint is ignored without an error.

Inside a handler, `Shell.requestingEndpoint()` gives the stream the command came from.

[examples/Advanced/TwoEndpoints](https://github.com/skaygin/min-shell/blob/main/examples/Advanced/TwoEndpoints/TwoEndpoints.ino)
needs a board with a second serial port: a Mega or an ESP32.

## Framing

The shell is made for a person at a terminal. What goes over the wire is fixed:

- a received CR runs the line, and LF is ignored;
- a received NUL (character 0) empties the line collected so far;
- every answer ends with CR LF, followed by the prompt when there is one;
- after each answer the shell calls `flush()` on the endpoint the line came from.

A program on the other end may want more, for example frames with a start character and a
checksum. The library has no framing interface for that, so that sketches which do not need one
do not pay for it. Because any `Stream` can be an endpoint, a framing is a small `Stream` of your
own between the port and the shell:

- its `read()` takes the frame apart and hands the shell the command line and a CR, or a NUL
  when the frame is damaged;
- its `write()` and `flush()` pack the answer: `flush()` marks the end of the answer.

[examples/Advanced/Framing](https://github.com/skaygin/min-shell/blob/main/examples/Advanced/Framing/Framing.ino) has a
complete one, about 160 lines, with a checksum and a command that switches it on and off. The
commands do not change.

Things to know:

- The wrapper belongs to one endpoint. Another endpoint can stay plain text.
- Start the shell without a prompt, or the prompt becomes part of every frame.
- The shell keeps 7 bits of each received character and treats backspace, NUL, CR and LF as
  described above, so a frame carries a text command line, not arbitrary bytes.
- After `Shell.exec(line, stream)`, called by the sketch itself, the shell does not call
  `flush()`; call it yourself when the stream is such a wrapper.

## Network

A network connection is a `Stream` too. The library itself has no network code; two sketches
that show the way are in [extras/drafts](https://github.com/skaygin/min-shell/tree/main/extras/drafts).
They compile but have not been run on a board yet, so they are not among the examples:

- `Telnet` puts the shell on TCP port 23, over an Ethernet shield on an Uno or Mega and over
  Wi-Fi on an ESP32;
- `WebConsole` is a terminal in a web page on an ESP32, where each typed line is run with
  `Shell.exec`.

Both are without password and without encryption.

## Limits and build flags

| Flag | Default | Meaning |
|---|---:|---|
| `SHELL_MAX_COMMAND_LEN` | 80 | longest command line in characters, command name and arguments included; one byte of RAM each. The answer has no length limit |
| `SHELL_MAX_ENDPOINTS` | 4 | number of streams; one pointer of RAM each |
| `SHELL_HELP_NAME_WIDTH` | 9 | width of the name column in `HELP` |
| `SHELL_BACKSPACE_CHAR` | 8 | the character that deletes the last one; 0 switches it off |

A longer line is answered with `ERR_09:Command too long` and not run. With the default, the longest
single argument is therefore about 78 characters. If the line length is raised above 127, the
number and enum readers still return at most 127, also for a longer argument.

The flags must be set for the whole build, for example in PlatformIO:

```ini
build_flags = -D SHELL_MAX_COMMAND_LEN=40
```

A `#define` in the sketch has no effect, because the library is compiled separately. The Arduino
IDE has no simple setting for this.

A command line is ASCII. Characters outside ASCII, such as UTF-8 letters, are not supported.
Backspace is the only editing: there is no echo, no history and no cursor keys.

## Library version

`MinShell.h` defines the version as numbers, `MINSHELL_VERSION_MAJOR`, `MINSHELL_VERSION_MINOR`
and `MINSHELL_VERSION_PATCH`, and as text, `MINSHELL_VERSION`. They cost nothing unless they are
used. A sketch can print the text, or stop the build on a version it was not written for:

```cpp
#include <MinShell.h>

#if MINSHELL_VERSION_MAJOR != 0
#error "This sketch was written for MinShell 0.x"
#endif

void setup()
{
    Serial.begin(9600);
    Serial.println(F("MinShell " MINSHELL_VERSION)); // F(): the text stays in flash on AVR
}
```

## A free memory command

MinShell has no built-in memory command. On AVR it is a few lines in your sketch:

```cpp
SHELL_COMMAND_HANDLER(FREEMEM, request, response, "Prints the free RAM in bytes.")
{
    extern int __heap_start, *__brkval;
    int top; // a local variable: its address is the top of the stack
    response.print((int)&top - (__brkval ? (int)__brkval : (int)&__heap_start));
    return SHELL_OK;
}
```

On ESP32 print `ESP.getFreeHeap()` instead.

## ESP32 notes

MinShell compiles for classic ESP32, ESP32-S3 and ESP32-C3 boards with Arduino-ESP32 core 2, 3 and 4.
What has been run on boards, all with core 3:

- Classic ESP32: every example, without extra wiring. So the parts that need it have not been tried:
  pin 4 connected to GND, an I2C chip, the second port of TwoEndpoints.
- ESP32-S3: `HELP`, `PIN`, `EEWRITE` and `EEREAD` (the BuiltinCommands example).
- ESP32-C3: the same four commands, once, by hand. Its on-board test has not been run: `pio test` lost
  the serial port when the board reset over its own USB.

Cores 2 and 4 have not been run on a board.

Things to know:

- Call `EEPROM.begin(size)` in `setup()` before `EEREAD` and `EEWRITE` are used. Without it both
  answer `ERR_01:Bad or missing argument`. Sizes up to 32,767 bytes are supported.
- Many classic ESP32 boards define no `LED_BUILTIN`. The Basic example falls back to GPIO 2.
- On the ESP32-S3 dev kit `LED_BUILTIN` is 97: it stands for the RGB LED and is not a GPIO number, so `PIN`
  answers `ERR_01` for it. Give `PIN` a real GPIO number.
- On a board whose USB port is the chip's own (the second port of many S3 boards, most C3 boards) `Serial`
  prints nothing unless the build has `-DARDUINO_USB_MODE=1 -DARDUINO_USB_CDC_ON_BOOT=1`. The `esp32c3`
  environment of this project does not set them. The flags were tried on an ESP32-C3 with only the chip's
  own USB port; the S3 was run over its UART port.
- `analogRead` returns 12-bit values (0 to 4095), not 10-bit as on AVR.
- On classic ESP32 modules GPIO 6 to 11 are connected to the flash chip. Do not use them with `PIN`.
- `RESET` restarts the board with `ESP.restart()`. This may leave pins as they are: on a classic ESP32 an
  output that was high was still high after `RESET`, and low after the reset button. If a pin drives a
  relay or a motor, set it in `setup()`.

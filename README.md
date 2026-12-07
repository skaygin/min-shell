# MinShell

A command shell for Arduino firmware that is built to stay small. You write one function per
command; MinShell reads lines from the serial port (or any other `Stream`), parses the arguments
and prints the answer in a fixed format.

On an Arduino Uno the shell with one command adds about 1.4 KB of flash and 121 bytes of RAM to a
sketch that already uses `Serial`. It uses no heap.

```cpp
#include <MinShell.h>

SHELL_COMMAND_HANDLER(ADD, request, response, "Adds two numbers. <a> <b>")
{
    int16_t a, b;
    if (request.readInt(&a) <= 0 || request.readInt(&b) <= 0)
        return SHELL_ERR_BAD_ARGUMENT;
    response.print((long)a + b);
    return SHELL_OK;
}

SHELL_COMMANDS(commands){
    SHELL_COMMAND(ADD),
    SHELL_COMMAND(HELP),
    SHELL_COMMANDS_END};

void setup()
{
    Serial.begin(9600);
    Shell.begin(commands, F(">"));
    Shell.addEndpoint(Serial);
}

void loop()
{
    Shell.tick();
}
```

```text
>ADD 2 0x10
18
>ADD 2
ERR_01:Bad or missing argument
>HELP
ADD       Adds two numbers.
HELP      Provides Help information for commands.

For more information on commands use HELP <cmd>.

>
```

Set the serial monitor's line ending to **Carriage return** or **Both NL & CR**. A line ends with
a carriage return; with "New Line" alone no command runs. The shell does not echo what you type;
the transcript above is what a terminal with local echo shows.

## What it is for

- **A command line in a finished product**, for service, production test or configuration.
- **Trying things out.** A function becomes callable from the serial monitor in a few lines.
- **Bringing up a new chip.** Expose register reads and writes as commands and explore the chip
  by hand before writing a driver. See [examples/Applications/I2CRegisters](https://github.com/skaygin/min-shell/blob/main/examples/Applications/I2CRegisters/I2CRegisters.ino).
- **More than one port.** The same commands work on every `Stream` you add: USB serial today, a
  Bluetooth serial module tomorrow, with one more line of code. See
  [examples/Advanced/TwoEndpoints](https://github.com/skaygin/min-shell/blob/main/examples/Advanced/TwoEndpoints/TwoEndpoints.ino).

## Footprint

Sizes in bytes on AVR, measured by the sketches in [test/footprint](https://github.com/skaygin/min-shell/tree/main/test/footprint) with a pinned
toolchain. CI fails when any of these numbers changes without the table being updated.

| Sketch | Uno flash | Uno RAM | Mega flash | Mega RAM |
|---|---:|---:|---:|---:|
| Empty sketch | 444 | 9 | 662 | 9 |
| Serial echo, no shell | 1,468 | 184 | 1,814 | 184 |
| Shell with one command (`MinShell.h`) | 2,846 | 305 | 3,202 | 305 |
| plus HELP and RESET | 3,726 | 305 | 4,090 | 305 |
| plus PIN, APIN, EEREAD, EEWRITE (all of `MinShellCommands.h`) | 6,444 | 305 | 7,542 | 305 |
| Shell with one command that uses the formatter (`MinShellFormatter.h`) | 3,552 | 314 | 3,908 | 314 |

RAM is static RAM (`.data` + `.bss`); the stack is not counted. The RAM figure does not grow with
the number of commands: names, help texts and the command table stay in flash. Built-in commands
you do not put in your table are not linked.

## Installing

> Version 0.9.0 is not published yet. Until it is, download the repository as a zip and use
> *Sketch > Include Library > Add .ZIP Library* in the Arduino IDE.

- **Arduino IDE:** Library Manager, search for `MinShell`.
- **PlatformIO:** add `lib_deps = skaygin/MinShell` to `platformio.ini`.

Supported boards: AVR (run on a Mega 2560; the Uno build is checked for size on every change)
and ESP32 (see [ESP32 notes](#esp32-notes)).

## Writing a command

```cpp
SHELL_COMMAND_HANDLER(NAME, request, response, "Summary sentence. <arg> [<optional arg>]")
{
    // read arguments from request, print the result to response
    return SHELL_OK;
}
```

- `NAME` is the command as the user types it. Commands are not case sensitive.
- `request` is an `ArgumentReader`, `response` is a `Print`. You choose both names.
- The help text has two parts, split at the first full stop: the summary shown by `HELP`, and the
  syntax shown by `HELP NAME`.
- The return value is `SHELL_OK` (0) or an error code (see [Responses](#responses)).

Commands are listed in a table that stays in flash, and the table is given to `Shell.begin()`
together with an optional prompt:

```cpp
SHELL_COMMANDS(commands){
    SHELL_COMMAND(NAME),
    SHELL_COMMAND(HELP),
    SHELL_COMMANDS_END};
```

In `setup()` call `Shell.begin(commands, F(">"))` first, then `Shell.addEndpoint(stream)` for each
port. In `loop()` call `Shell.tick()`; it reads what has arrived and runs a command when a line is
complete. A handler runs inside `tick()`, so a slow handler blocks the loop for that long.

To define a handler in one file and use it in a table in another, put
`SHELL_DECLARE_COMMAND_HANDLER(NAME, "help text")` in a header and
`SHELL_IMPLEMENT_COMMAND_HANDLER(NAME, request, response)` in the `.cpp` file.

## Reading arguments

Arguments are separated by spaces and read in order.

| Reader | Accepts | Example input |
|---|---|---|
| `readInt(&v, min, max)` | integer into `uint8_t`, `int8_t`, `uint16_t`, `int16_t`, `uint32_t` or `int32_t`; decimal or `0x` hex | `42` `-7` `0x2A` |
| `readHex(&v, min, max)` | hex into `uint32_t`, with or without `0x` | `2A` `0x2A` |
| `readDecimal(&v, places, min, max)` | fixed-point number into `int32_t`, scaled by 10^places | `1.5` with 3 places gives 1500 |
| `readEnum(&v, PSTR("OFF\|ON"))` | one of the listed words, not case sensitive; gives its index | `on` gives 1 |
| `readString(&s)` | one word | `hello` |
| `readToEnd(&s)` | the rest of the line, spaces included | `hello world` |

`min` and `max` are optional. The number and enum readers return:

- **more than 0**: an argument was read,
- **0**: the argument is missing,
- **less than 0**: the argument is there but not valid (not a number, out of range, unknown word).

So a required argument is checked with `<= 0` and an optional one with `< 0`:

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

[examples/Arguments](https://github.com/skaygin/min-shell/blob/main/examples/Arguments/Arguments.ino) has one command for each reader.

## Responses

Every command gets exactly one answer, sent to the port the command came from:

| Case | Answer |
|---|---|
| Success | whatever the handler printed (may be nothing), then CR LF, then the prompt |
| Error | `ERR`, a code and a fixed text (`ERR_01:Bad or missing argument`), then CR LF, then the prompt |

There is no `OK` text: an answer that does not start with `ERR` is a success. The
text is for a person, the two-digit code for a program.

| Return value | Answer |
|---|---|
| `SHELL_OK` (0) | no error text |
| `SHELL_ERR_BAD_ARGUMENT` (1) | `ERR_01:Bad or missing argument` |
| `SHELL_ERR_TIMEOUT` (2) | `ERR_02:Operation timed out` |
| `SHELL_ERR_ILLEGAL_STATE` (3) | `ERR_03:Illegal state` |
| `SHELL_ERR_IO` (4) | `ERR_04:I/O error` |
| `SHELL_ERR_COMMUNICATION` (5) | `ERR_05:Communication fault` |
| `SHELL_ERR_ILLEGAL_OPERATION` (6) | `ERR_06:Illegal operation` |
| any negative number, e.g. `-3` | `ERR-3` |

A handler's own code has no text: list the numbers in the documentation of your device.
The shell itself answers `ERR_08:Unknown command` and `ERR_09:Command too long`, and
`ERR_07:Unknown error` when a handler returns a positive number that is not in the table.
An empty line is not an error; it gives a new prompt. The prompt is printed after each answer, not at start-up.

In a handler, check the arguments first and print afterwards. What a handler prints before it
returns an error stays in the answer, in front of `ERR`, and a program that looks for `ERR` at
the start of the answer no longer finds it.

[examples/CustomErrors](https://github.com/skaygin/min-shell/blob/main/examples/CustomErrors/CustomErrors.ino) shows the built-in codes and a code
of its own in use.

## Built-in commands

Add the ones you want to your table. `MinShell.h` declares HELP; include
`MinShellCommands.h` as well for the others. A command that is not in a table costs no flash.

| Command | Does | Answer |
|---|---|---|
| `HELP` | lists the commands with their summaries | the list |
| `HELP <cmd>` | shows summary and syntax of one command | two lines; `ERR_08:Unknown command` when there is no such command |
| `RESET` | restarts the board (watchdog on AVR, `ESP.restart()` on ESP32) | none |
| `PIN <pin>` | reads a digital pin | `13 HIGH` |
| `PIN <pin> LOW\|HIGH` | writes a digital pin | `13 HIGH` |
| `PIN <pin> INPUT\|OUTPUT\|PULLUP` | sets the pin mode | `13 OUTPUT` |
| `APIN <pin>` | `analogRead` | `0 512` |
| `APIN <pin> <value>` | `analogWrite` | `9 128` |
| `EEREAD <addr> [<count>]` | reads EEPROM bytes; count defaults to 256 | hex digits, e.g. `00FF12` |
| `EEWRITE <addr> <hexbytes>` | writes EEPROM bytes, e.g. `EEWRITE 16 00FF12` | none |

`PIN` and `APIN` answer `ERR_01:Bad or missing argument` for a pin number the board does not have.
`EEWRITE` checks the whole line first and writes nothing if any part is wrong or does not fit.
[examples/BuiltinCommands](https://github.com/skaygin/min-shell/blob/main/examples/BuiltinCommands/BuiltinCommands.ino) is a sketch with all of them.

`Shell.setCommands(table)` replaces the command table at run time. A second table, the advanced
commands, can be set with `Shell.setAdvancedCommands(table)` and removed again with
`Shell.setAdvancedCommands(0)`; its commands run like the others, but `HELP` does not list them,
only `HELP -a` does. The shell checks nothing itself: the sketch decides when a table is set. This
is enough to build a login: start with a table that holds only a `LOGIN` command and switch the
tables when the password is right. MinShell has no login of its own;
[examples/Applications/Login](https://github.com/skaygin/min-shell/blob/main/examples/Applications/Login/Login.ino) shows one, and
[examples/Applications/ServiceMode](https://github.com/skaygin/min-shell/blob/main/examples/Applications/ServiceMode/ServiceMode.ino) enables service commands with a
jumper at start-up.

A sketch can also run a command line itself: `Shell.exec(F("PIN 13 HIGH"), Serial)`. Call it
from the sketch, not from inside a command handler. See
[examples/Applications/ScriptedStartup](https://github.com/skaygin/min-shell/blob/main/examples/Applications/ScriptedStartup/ScriptedStartup.ino).

## Output formats

A handler normally prints its answer itself. When the same answer has to suit a person, a program
and a spreadsheet, include `MinShellFormatter.h` as well. The handler then says what the answer
contains, and a format chosen at run time decides how it is printed:

```cpp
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
- It costs about 450 bytes of flash and 5 bytes of RAM on an Uno compared with printing the same
  answer by hand, and about 100 bytes more for every further handler that uses it. A sketch
  that does not include the header pays nothing.

[examples/Advanced/Formatter](https://github.com/skaygin/min-shell/blob/main/examples/Advanced/Formatter/Formatter.ino) has a
command that switches the format, an object and a table.

## Several endpoints

```cpp
Shell.addEndpoint(Serial);
Shell.addEndpoint(Serial1); // for example a Bluetooth serial module
```

Up to four streams by default. Each answer goes only to the stream that sent the command.
To keep RAM use low, all endpoints share one line buffer and one set of command tables:

- send one command at a time; lines typed on two ports at the same moment get mixed;
- a table switch (such as a login) applies to all ports;
- adding a fifth endpoint is ignored without an error.

A network connection is a `Stream` too.
[examples/Advanced/Telnet](https://github.com/skaygin/min-shell/blob/main/examples/Advanced/Telnet/Telnet.ino) puts the
shell on TCP port 23, over an Ethernet shield on an Uno or Mega and over Wi-Fi on an ESP32, with
one sketch.
[examples/Advanced/WebConsole](https://github.com/skaygin/min-shell/blob/main/examples/Advanced/WebConsole/WebConsole.ino)
is a terminal in a web page on an ESP32: each typed line is run with `Shell.exec`, which writes
the answer into the HTTP response. The library itself has no network code.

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
complete one, about 100 lines, with a checksum and a command that switches it on and off. The
commands do not change.

Things to know:

- The wrapper belongs to one endpoint. Another endpoint can stay plain text.
- Start the shell without a prompt, or the prompt becomes part of every frame.
- The shell keeps 7 bits of each received character and treats backspace, NUL, CR and LF as
  described above, so a frame carries a text command line, not arbitrary bytes.
- After `Shell.exec(line, stream)`, called by the sketch itself, the shell does not call
  `flush()`; call it yourself when the stream is such a wrapper.

## Limits and build flags

| Flag | Default | Meaning |
|---|---:|---|
| `SHELL_MAX_COMMAND_LEN` | 80 | longest command line in characters, command name and arguments included; one byte of RAM each. The answer has no length limit |
| `SHELL_MAX_ENDPOINTS` | 4 | number of streams; one pointer of RAM each |
| `SHELL_HELP_NAME_WIDTH` | 9 | width of the name column in `HELP` |
| `SHELL_BACKSPACE_CHAR` | 8 | the character that deletes the last one; 0 switches it off |

A longer line is answered with `ERR_09:Command too long` and not run. With the default, the longest
single argument is therefore about 78 characters. If the line length is raised above 127, one
number or enum argument is still limited to 127 characters.

The flags must be set for the whole build, for example in PlatformIO:

```ini
build_flags = -D SHELL_MAX_COMMAND_LEN=40
```

A `#define` in the sketch has no effect, because the library is compiled separately. The Arduino
IDE has no simple setting for this.

## Free memory command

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

MinShell compiles for classic ESP32 and ESP32-S3 boards with Arduino-ESP32 core 2, 3 and 4.
**It has not been run on an ESP32 board yet**; the AVR version is the tested one.

- Call `EEPROM.begin(size)` in `setup()` before `EEREAD` and `EEWRITE` are used. Without it both
  answer `ERR_01:Bad or missing argument`. Sizes up to 32,767 bytes are supported.
- Many classic ESP32 boards define no `LED_BUILTIN`. The Basic example falls back to GPIO 2.
- `analogRead` returns 12-bit values (0 to 4095), not 10-bit as on AVR.
- On classic ESP32 modules GPIO 6 to 11 are connected to the flash chip. Do not use them with `PIN`.

## Trade-offs

The small footprint is the point of this library, and it was paid for. What you do not get:

- **No echo, no history, no cursor keys.** Backspace is the only editing.
- **ASCII only.** Characters outside ASCII, such as UTF-8 letters, are not supported in a
  command line.
- **No floating point.** Fixed-point numbers are read as scaled integers.
- **Fixed error texts.** A handler returns a code; it cannot return its own error sentence
  (it can print one as a normal answer, or return a negative number).
- **Short lines.** 80 characters unless you change the flag.
- **Commands are fixed at build time.** The table is a constant in flash; commands cannot be
  registered while the program runs. Whole tables can be switched.
- **Shared state between endpoints.** One line buffer and one set of tables for all ports.
- **Arguments are not copied.** They are cut out of the line buffer in place.
- **Macros instead of classes** for defining commands, so that names and help texts land in flash
  without any code at start-up.
- **No heap, no `String`, no STL.** Buffers have a fixed size chosen at build time.

What that buys: the numbers in the [Footprint](#footprint) table, RAM use that is known when the
sketch is built and does not change while it runs, and no heap fragmentation from the shell.

## Development

Unit tests run on the desktop, integration tests on a Mega; every pull request builds the
library, the examples and the footprint sketches for Uno, Mega and ESP32. See
[CONTRIBUTING.md](CONTRIBUTING.md) for how to build and test, [CHANGELOG.md](CHANGELOG.md) for
what changed, and [docs/DECISIONS.md](docs/DECISIONS.md) for why things are the way they are.

## License

MIT, see [LICENSE](LICENSE).

The desktop tests use five files of the Arduino AVR core, which are under the LGPL. They are in
[test/native](https://github.com/skaygin/min-shell/tree/main/test/native), are used only to run the tests on a computer, and are not
part of the library.

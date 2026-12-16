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
  by hand before writing a driver.
- **More than one port.** The same commands work on every `Stream` you add: USB serial today, a
  Bluetooth serial module tomorrow, with one more line of code.

## Footprint

Sizes in bytes on AVR, measured by the sketches in [test/footprint](https://github.com/skaygin/min-shell/tree/main/test/footprint) with a pinned
toolchain. CI fails when any of these numbers changes without the table being updated.

| Sketch | Uno flash | Uno RAM | Mega flash | Mega RAM |
|---|---:|---:|---:|---:|
| Empty sketch | 444 | 9 | 662 | 9 |
| Serial echo, no shell | 1,468 | 184 | 1,814 | 184 |
| Shell with one command (`MinShell.h`) | 2,864 | 305 | 3,222 | 305 |
| plus HELP and RESET | 3,746 | 305 | 4,108 | 305 |
| plus PIN, APIN, EEREAD, EEWRITE (all of `MinShellCommands.h`) | 6,464 | 305 | 7,560 | 305 |
| Shell with one command that uses the formatter (`MinShellFormatter.h`) | 3,570 | 314 | 3,928 | 314 |

RAM is static RAM (`.data` + `.bss`); the stack is not counted. The RAM figure does not grow with
the number of commands: names, help texts and the command table stay in flash. Built-in commands
you do not put in your table are not linked.

## Installing

> Version 0.9.0 is not published yet. Until it is, download the repository as a zip and use
> *Sketch > Include Library > Add .ZIP Library* in the Arduino IDE.

- **Arduino IDE:** Library Manager, search for `MinShell`.
- **PlatformIO:** add `lib_deps = skaygin/MinShell@^0.9.0` to `platformio.ini`.

Supported boards: AVR (run on a Mega 2560; the Uno build is checked for size on every change)
and ESP32 (classic ESP32, ESP32-S3 and ESP32-C3; built on Arduino-ESP32 core 2, 3 and 4; run on the
first two boards and tried once on the C3, all with core 3: see the
[ESP32 notes](https://github.com/skaygin/min-shell/blob/main/docs/GUIDE.md#esp32-notes)).

## Writing a command

A command is defined with `SHELL_COMMAND_HANDLER(NAME, request, response, "help text")`, as `ADD`
in the sketch at the top. The handler reads its arguments from `request` and prints the result to
`response`.

- `NAME` is the command as the user types it. Commands are not case sensitive.
- `request` is an `ArgumentReader`, `response` is a `Print`. You choose both names.
- The help text has two parts, split at the first full stop: the summary shown by `HELP`, and the
  syntax shown by `HELP NAME`, for example `"Adds two numbers. <a> <b>"`.
- The return value is `SHELL_OK` (0) or an error code (see [Responses](#responses)).

Commands are listed in a table that stays in flash (`SHELL_COMMANDS` in the sketch above). In
`setup()` call `Shell.begin(table, prompt)` first, then `Shell.addEndpoint(stream)` for each
port. In `loop()` call `Shell.tick()`; it reads what has arrived and runs a command when a line is
complete. A handler runs inside `tick()`, so a slow handler blocks the loop for that long.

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

`min` and `max` are optional. The number and enum readers return **more than 0** when an argument
was read, **0** when it is missing and **less than 0** when it is there but not valid. So a
required argument is checked with `<= 0` and an optional one with `< 0`. More in the guide:
[Arguments in detail](https://github.com/skaygin/min-shell/blob/main/docs/GUIDE.md#arguments-in-detail).

## Responses

Every command gets exactly one answer, sent to the port the command came from: whatever the
handler printed (may be nothing), or `ERR` with a code, then CR LF, then the prompt. There is no
`OK` text: an answer that does not start with `ERR` is a success. The text is for a person, the
two-digit code for a program.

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

The shell itself answers `ERR_08:Unknown command` and `ERR_09:Command too long`. A handler
that returns a positive number above 6 gets `ERR_07:Unknown error` (8 gives `ERR_08`). More in
the guide: [Answers and error codes](https://github.com/skaygin/min-shell/blob/main/docs/GUIDE.md#answers-and-error-codes).

## Built-in commands

Add the ones you want to your table. `MinShell.h` declares HELP; include
`MinShellCommands.h` as well for the others. A command that is not in a table costs no flash.

| Command | Does | Answer |
|---|---|---|
| `HELP` | lists the commands with their summaries | the list |
| `HELP <cmd>` | shows summary and syntax of one command | two lines; `ERR_08:Unknown command` when there is no such command |
| `RESET` | restarts the board | none |
| `PIN <pin>` | reads a digital pin | `13 HIGH` |
| `PIN <pin> LOW\|HIGH` | writes a digital pin | `13 HIGH` |
| `PIN <pin> INPUT\|OUTPUT\|PULLUP` | sets the pin mode | `13 OUTPUT` |
| `APIN <pin>` | `analogRead` | `0 512` |
| `APIN <pin> <value>` | `analogWrite` | `9 128` |
| `EEREAD <addr> [<count>]` | reads EEPROM bytes; count defaults to 256 | hex digits, e.g. `00FF12` |
| `EEWRITE <addr> <hexbytes>` | writes EEPROM bytes, e.g. `EEWRITE 16 00FF12` | none |

`PIN` and `APIN` answer `ERR_01:Bad or missing argument` for a pin number the board does not have.
`EEWRITE` checks the whole line first and writes nothing if any part is wrong or does not fit.
After `RESET`, wait until the board has started (about 3 seconds on a Mega) before sending the next
line: what arrives earlier goes to the Mega's bootloader, and the shell does not answer.

## Examples

In the Arduino IDE under *File > Examples > MinShell*.

| Example | Shows |
|---|---|
| [Basic](https://github.com/skaygin/min-shell/blob/main/examples/Basic/Basic.ino) | commands that control pins from the serial monitor |
| [Arguments](https://github.com/skaygin/min-shell/blob/main/examples/Arguments/Arguments.ino) | one command for each argument reader |
| [CustomErrors](https://github.com/skaygin/min-shell/blob/main/examples/CustomErrors/CustomErrors.ino) | the built-in error codes and a code of the sketch's own |
| [BuiltinCommands](https://github.com/skaygin/min-shell/blob/main/examples/BuiltinCommands/BuiltinCommands.ino) | HELP, RESET, PIN, APIN, EEREAD and EEWRITE in one sketch |
| [Applications/I2CRegisters](https://github.com/skaygin/min-shell/blob/main/examples/Applications/I2CRegisters/I2CRegisters.ino) | reading and writing the registers of an I2C chip by hand |
| [Applications/Login](https://github.com/skaygin/min-shell/blob/main/examples/Applications/Login/Login.ino) | commands behind a password or a service jumper |
| [Applications/ScriptedStartup](https://github.com/skaygin/min-shell/blob/main/examples/Applications/ScriptedStartup/ScriptedStartup.ino) | command lines run by the sketch: start-up settings, a push button |
| [Advanced/TwoEndpoints](https://github.com/skaygin/min-shell/blob/main/examples/Advanced/TwoEndpoints/TwoEndpoints.ino) | the same commands on two serial ports (Mega or ESP32) |
| [Advanced/Framing](https://github.com/skaygin/min-shell/blob/main/examples/Advanced/Framing/Framing.ino) | frames with a checksum, done by a `Stream` of the sketch's own |
| [Advanced/Formatter](https://github.com/skaygin/min-shell/blob/main/examples/Advanced/Formatter/Formatter.ino) | one answer as TXT, JSON, TAB or CSV |

## More in the guide

[docs/GUIDE.md](https://github.com/skaygin/min-shell/blob/main/docs/GUIDE.md) has the details:

- **[Output formats](https://github.com/skaygin/min-shell/blob/main/docs/GUIDE.md#output-formats).** With `MinShellFormatter.h` a handler says what its answer contains, and a format chosen at run time prints it as TXT, JSON, TAB or CSV. A sketch that does not include it pays nothing.
- **[Several endpoints](https://github.com/skaygin/min-shell/blob/main/docs/GUIDE.md#several-endpoints).** `Shell.addEndpoint(Serial1)` adds a port, up to four by default. Each answer goes only to the port that sent the command.
- [Switching command tables](https://github.com/skaygin/min-shell/blob/main/docs/GUIDE.md#command-tables-and-switching-them) at run time, for example for a login, and [running a command line from the sketch](https://github.com/skaygin/min-shell/blob/main/docs/GUIDE.md#running-a-command-line-from-the-sketch) with `Shell.exec`.
- [Framing](https://github.com/skaygin/min-shell/blob/main/docs/GUIDE.md#framing) and [network](https://github.com/skaygin/min-shell/blob/main/docs/GUIDE.md#network) connections through a `Stream` of your own.
- [Build flags](https://github.com/skaygin/min-shell/blob/main/docs/GUIDE.md#limits-and-build-flags), [commands in several files](https://github.com/skaygin/min-shell/blob/main/docs/GUIDE.md#commands-in-several-files), [a free memory command](https://github.com/skaygin/min-shell/blob/main/docs/GUIDE.md#a-free-memory-command) and the [ESP32 notes](https://github.com/skaygin/min-shell/blob/main/docs/GUIDE.md#esp32-notes).

## Things to know

The small footprint is the point of this library, and it was paid for:

- **A line ends with a carriage return.** A terminal that sends only a line feed gets no answer.
- **ASCII only**, at most 80 characters in a line unless you change a build flag. No echo, no
  history, no cursor keys; backspace is the only editing.
- **One line buffer and one set of command tables for all endpoints.** Send one command at a time.
- **Use fixed-width types with `readInt`**, such as `int32_t`, not `int` or `long`: a sketch with
  the plain types does not compile on every ESP32 core.
- **Strings point into the line buffer.** `readString` and `readToEnd` give pointers that are
  valid only until the handler returns.
- **Do not call `Shell.exec()` inside a command handler.**

Also: no floating point, fixed error texts, and commands that are fixed at build time. The reasons
are in [docs/DECISIONS.md](https://github.com/skaygin/min-shell/blob/main/docs/DECISIONS.md).

## Development

Unit tests run on the desktop, a few tests that need hardware on a board; every pull request builds the
library and the examples for Uno, Mega and ESP32, and compares the size of the footprint sketches for
Uno and Mega. See [CONTRIBUTING.md](https://github.com/skaygin/min-shell/blob/main/CONTRIBUTING.md) for how to build and test,
[CHANGELOG.md](https://github.com/skaygin/min-shell/blob/main/CHANGELOG.md) for what changed,
[docs/VERSIONS.md](https://github.com/skaygin/min-shell/blob/main/docs/VERSIONS.md) for what a version number promises, and
[docs/DECISIONS.md](https://github.com/skaygin/min-shell/blob/main/docs/DECISIONS.md) for why things are the way they are.

## License

MIT, see [LICENSE](https://github.com/skaygin/min-shell/blob/main/LICENSE).

The desktop tests use five files of the Arduino AVR core, which are under the LGPL. They are in
[test/native](https://github.com/skaygin/min-shell/tree/main/test/native), are used only to run the tests on a computer, and are not
part of the library.

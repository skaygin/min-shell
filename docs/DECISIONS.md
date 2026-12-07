# Design decisions

Decisions that shape the library, with their reasons, so that they are not reopened by accident.
Newest last.

## Footprint comes first

Small flash and RAM use on AVR is the defining property and wins against convenience, generality
and elegance. Every change is measured with the sketches in `test/footprint`, and CI fails when a
size differs from `test/footprint/baseline.csv`.

## No heap

The library allocates nothing at run time. All state is in fixed-size members whose sizes are set
by the `SHELL_*` build flags. On AVR this also keeps `malloc` and `free` out of sketches that do
not use them (about 620 bytes of flash on an Uno).

## Commands are macros and constant tables

A command is defined with a macro so that its name and help text are placed in flash without
start-up code, and tables are constant arrays in flash. The price is that commands cannot be
registered at run time; whole tables can be switched instead.

## One shared line buffer for all endpoints

Endpoints share one line buffer and one set of command tables. A buffer per endpoint would cost
81 bytes of RAM each by default. The consequence, one command at a time across all ports, is
documented in the README.

## No built-in FREEMEM command

It was not essential, it kept the allocator's variables linked, and it is easy to write as a
user command where it is wanted. The README shows the code.

## One PIN command

`PIN` reads, writes and sets the mode of a pin. Splitting it into PIN and PINMODE was considered
and rejected: it would cost flash on AVR and bring nothing the single command lacks.

## Platform differences live in the command files

ESP32 support is a few `#if`s inside the files that need them (EEPROM, RESET). There is no
platform header and no abstraction layer, so AVR builds are byte-identical with and without ESP32
support.

## EEPROM on ESP32: the sketch calls `EEPROM.begin`

On ESP32 the EEPROM is emulated in flash and needs a size. The sketch chooses it with
`EEPROM.begin(size)`; the commands use `EEPROM.length()`. The library does not call `begin`
itself, because the size is the application's decision.

## Supported ESP32 cores

Classic ESP32 and ESP32-S3 on Arduino-ESP32 core 2, 3 and 4, using the official PlatformIO
platform, one pinned version per core. Core 3 is built on every pull request; all cores and both
boards are built by a manually started workflow before a release.

## Warnings are errors, except where the ESP32 platform prevents it

Library, test shim, test code and the example sketches are built with `-Wall -Wextra -Werror` in CI. On ESP32 the
platform's own flags stop several warnings from failing the build. This is accepted: the shared
code is fully checked on AVR and on the desktop, and only the few ESP32-only lines are checked
less strictly.

## Desktop tests use a small shim, not a full Arduino emulation

`test/native/` holds a minimal Arduino API for the desktop unit tests. `Print` and `Stream` are
copied from the Arduino AVR core with their LGPL headers; the rest is MIT. The shim is not part
of the library and is excluded from the PlatformIO package.

## A line ends with a carriage return

CR ends a line and LF is ignored, so CR and CR LF both work without the shell having to remember
the previous character. A terminal that sends LF only must be set to send CR.

## No framing interface in the library

The library had an interface for packing lines and answers into frames (`ShellFraming`). Every
sketch paid about 300 bytes of flash and 20 bytes of RAM for it on an Uno, and few need it. A
framing is now a `Stream` in the sketch, placed between the port and the shell; the Framing
example has one, at the same size as before. For this the wire behaviour of the shell is fixed
and tested: CR runs a line, LF is ignored, NUL empties the line, an answer ends with CR LF and
the prompt, and `flush()` is called on the endpoint after each answer.

## The output formatter is optional and does not check its use

`MinShellFormatter.h` prints one answer as TXT, JSON, TAB or CSV. It is a header of its own and
uses nothing of the shell, so a sketch that does not include it pays nothing. Its whole state is
one "separator due" flag: there is no nesting stack and no check of the call order, and a wrong
order gives a wrong text without an error. A checking version with a state stack and error texts
was measured at about 2.4 KB more flash on an Uno. In TAB and CSV only the values are printed and
every further object starts a new line, so that an array of objects becomes a table; a header
line would need a second pass or a buffer. A binary format with a checksum and YAML were left
out as unused.

## Names of the second table and of the calls a sketch makes

The second command table is the "advanced" table (`setAdvancedCommands`, `HELP -a`), not an
"admin" table: the shell does no access control, the sketch decides when the table is set. The
main table is set with `setCommands`. A sketch runs a command line with `exec` only; the inner
`call` is not part of the API, because a sketch that wants a result code can share a plain
function with the handler at a lower cost. Reading a line without running it is not offered
either: `tick` reads and runs. HELP lists the tables of the global `Shell`. The line length flag is `SHELL_MAX_COMMAND_LEN`: it limits the received command line, as
the text `ERR_09:Command too long` says, and not the answer.

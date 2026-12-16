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
not use them, which was measured at about 620 bytes of flash on an Uno. RAM use is known when the
sketch is built and does not change while it runs.

## Commands are macros and constant tables

A command is defined with a macro so that its name and help text are placed in flash without
start-up code, and tables are constant arrays in flash. The price is that commands cannot be
registered at run time; whole tables can be switched instead.

## One shared line buffer for all endpoints

Endpoints share one line buffer and one set of command tables. A buffer per endpoint would cost
81 bytes of RAM each by default. The consequence: one command at a time across all ports, and a
table switch applies to all of them. The line is 80 characters long unless the build flag is
changed, for the same reason: one byte of RAM for each.

## No built-in free memory command

It is not essential, it would keep the allocator's variables linked, and it is easy to write as a
command of the sketch where it is wanted. The guide shows the code.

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

Classic ESP32, ESP32-S3 and ESP32-C3 on Arduino-ESP32 core 2, 3 and 4, using the official PlatformIO
platform, one pinned version per core. Core 3 is built on every pull request; all cores and all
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

An interface inside the library for packing lines and answers into frames was measured at about
300 bytes of flash and 20 bytes of RAM on an Uno, paid by every sketch, and few need it. A
framing is a `Stream` in the sketch, placed between the port and the shell; the Framing
example has one. For this the wire behaviour of the shell is fixed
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

## The second table is the "advanced" table

A second command table can be set beside the main one (`setAdvancedCommands`); `HELP` does not
list it, `HELP -a` does. It is not called an "admin" table, because the shell does no access
control: the sketch decides when the table is set.

## A sketch runs a command line with `exec`, and `tick` reads and runs

`exec` writes a complete answer. A call that returns the handler's result code is not offered: a
sketch that wants the code can share a plain function with the handler at a lower cost. Reading
a line without running it is not offered either.

## The line length flag limits the command, not the answer

`SHELL_MAX_COMMAND_LEN` limits the received command line, as the text `ERR_09:Command too long`
says. An answer is written as the handler prints it and is never held in RAM, so it has no limit.

## An answer is the handler's output or `ERR` with a code

There is no `OK` text; an answer that does not start with `ERR` is a success. An error is
`ERR_01:Bad or missing argument`: an underscore, two digits, a colon and a fixed text. A program
reads the code, a person the text. Codes 1 to 6 are for handlers, 7 to 9 are the shell's own
(unknown error, unknown command, command too long). The digit is written as one character and
not with the number printer, which keeps the shell smaller; that is why the codes end at 9.

A handler that needs more codes returns a negative number, answered as `ERR-3`, without a text:
texts for a sketch's own codes would need a table and a way to register it. A handler cannot
return an error sentence of its own either; it can print one as a normal answer.

## ASCII only

The shell keeps the lower 7 bits of each received character. Names, option words, the comparison
without case and backspace all work on single characters, which is only right for ASCII.
Characters outside ASCII, such as UTF-8 letters, are not supported in a command line.

## No echo, no history, no cursor keys

Backspace is the only editing. A terminal can echo locally, and a program on the other end does
not want an echo. A history needs a second line buffer in RAM.

## No floating point

Fixed-point numbers are read as scaled integers (`readDecimal`), and the formatter writes
integers. Floating-point parsing and printing are large on AVR.

## Arguments are not copied

The readers cut the arguments out of the line buffer in place, so there is no second buffer.
The price: a string argument is valid only until the handler returns, and the line given to
`exec` is modified.

## Drafts stay in `extras/drafts` until they have run on a board

A sketch that compiles but has not been run on a board is not offered as an example. It is kept
in `extras/drafts`, built in CI, left out of the PlatformIO package, and moves to `examples/`
after a run on a board.

## No code pull requests from outside

Reports and requests come as issues; every change is written by the maintainer and measured
before it is merged. The reasons are in
[CONTRIBUTING.md](https://github.com/skaygin/min-shell/blob/main/CONTRIBUTING.md).
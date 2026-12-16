# Changelog

Versions follow [semantic versioning](https://semver.org/). While the version is below 1.0.0,
a new minor version may change the interface; what a version number promises is in
[docs/VERSIONS.md](https://github.com/skaygin/min-shell/blob/main/docs/VERSIONS.md).

## 0.9.0 (unreleased)

First release.

- A command shell for Arduino firmware: one handler function and one help text per command,
  listed in a table that stays in flash. `HELP` lists the commands and shows the syntax of one.
- Small footprint: on an Uno the shell with one command adds about 1.4 KB of flash and 121 bytes
  of RAM to a sketch that already uses `Serial`. No heap, no `String`. The sizes are measured for
  Uno and Mega on every change (`test/footprint`).
- Argument readers: integers of 8, 16 and 32 bits with a range, hex, fixed-point decimals, one
  word out of a list, one word, the rest of the line.
- Fixed answers: what the handler printed, or `ERR` with a two-digit code and a text
  (`ERR_01:Bad or missing argument`); `ERR-3` for a handler's own negative code.
- Several endpoints: any `Stream` can be added, four by default. Each answer goes to the stream
  the command came from.
- Command tables can be switched at run time, and a second table holds commands that `HELP` does
  not list. `Shell.exec()` runs a command line from the sketch.
- Built-in commands, linked only when they are in a table: `HELP` (`MinShell.h`); `RESET`, `PIN`,
  `APIN`, `EEREAD`, `EEWRITE` (`MinShellCommands.h`).
- An optional output formatter (`MinShellFormatter.h`, object `ShellOutput`): a handler describes
  its answer once and it is printed as TXT, JSON, TAB or CSV, chosen at run time. 706 bytes of
  flash and 9 bytes of RAM on an Uno, compared with the shell with one command; nothing in a
  sketch that does not include it.
- The library version as macros (`MINSHELL_VERSION_MAJOR`, `_MINOR`, `_PATCH` and the text
  `MINSHELL_VERSION`), for a sketch that prints it or needs a minimum version.
- Boards: AVR (Uno, Mega) and ESP32 (classic ESP32, ESP32-S3 and ESP32-C3 on Arduino-ESP32
  core 2, 3 and 4). Run on a Mega 2560 (`Basic` and `BuiltinCommands`) and, with core 3, on a
  classic ESP32 (every example, without extra wiring), an ESP32-S3 and an ESP32-C3 (both: `HELP`,
  `PIN`, `EEWRITE` and `EEREAD`; the C3 once, by hand).
- Examples: `Basic`, `Arguments`, `CustomErrors` and `BuiltinCommands`; under `Applications`
  `I2CRegisters`, `Login` and `ScriptedStartup`; under `Advanced` `TwoEndpoints`, `Framing` and
  `Formatter`.
- Drafts in `extras/drafts`: `Telnet` (Ethernet shield or ESP32 Wi-Fi) and `WebConsole` (ESP32).
  They are compiled but not yet run on a board.
- Documentation: README, a guide (`docs/GUIDE.md`), API comments in the headers, and the design
  decisions with their reasons (`docs/DECISIONS.md`).

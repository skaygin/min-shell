# Changelog

Versions follow [semantic versioning](https://semver.org/). While the version is below 1.0.0,
a new minor version may change the API.

## 0.9.0 (unreleased)

First published version. The library existed before under the name ArduinoShell (up to 0.8.0),
but was never released to a registry.

### Changed

- Renamed to **MinShell**. The headers are `MinShell.h` (shell, HELP, RESET), `MinShellCore.h`
  (shell only) and `MinShellCommands.h` (PIN, APIN, EEREAD, EEWRITE).
- Public names, compared with ArduinoShell 0.8.0: every macro starts with `SHELL_`
  (`SHELL_COMMAND_HANDLER`, `SHELL_COMMANDS(name)`, `SHELL_COMMANDS_END`); the return codes are
  `SHELL_OK` and `SHELL_ERR_*` (`SHELL_ERR_BAD_ARGUMENT`, `SHELL_ERR_TIMEOUT`,
  `SHELL_ERR_ILLEGAL_STATE`, `SHELL_ERR_IO`, `SHELL_ERR_COMMUNICATION`,
  `SHELL_ERR_ILLEGAL_OPERATION`); the types are `ShellCommand` and `ShellCommandHandler`;
  `getRequestingEndpoint()` is `requestingEndpoint()`; the build flag for the HELP name column
  is `SHELL_HELP_NAME_WIDTH`; `setUserCommands()` is `setCommands()` and `setAdminCommands()` is
  `setAdvancedCommands()` (`HELP -a` is unchanged); `ArgumentReader::printEnum()` is the function
  `shellPrintEnum()`; `Shell.available(greedy)` is `Shell.pollLine(greedy)`; the build flag
  `SHELL_MAX_REQUEST_LEN` is `SHELL_MAX_COMMAND_LEN` (a build that still sets the old name stops
  with an error).
- The repository has the standard Arduino library layout: sources in `src/`, sketches in `examples/`.
- The library uses no heap. On an Uno this saves about 620 bytes of flash and 7 bytes of RAM in a
  sketch that does not use `malloc` itself.

### Added

- ESP32 support at build level: classic ESP32 and ESP32-S3, Arduino-ESP32 core 2, 3 and 4.
  Not yet run on an ESP32 board.
- Examples: `Basic`, `Arguments`, `CustomErrors` and `BuiltinCommands`; under `Applications`
  `I2CRegisters`, `Login`, `ServiceMode` and `ScriptedStartup`; under `Advanced` `TwoEndpoints`,
  `Framing`, `Formatter`, `Telnet` (Ethernet shield or ESP32 Wi-Fi) and `WebConsole` (ESP32).
  `Telnet` and `WebConsole` are compiled but not yet run on a board.
- An optional output formatter (`MinShellFormatter.h`, object `ShellOutput`): a handler describes its
  answer once and it is printed as TXT, JSON, TAB or CSV, chosen at run time. About 450 bytes of
  flash and 5 bytes of RAM on an Uno; nothing in a sketch that does not include it.
- Flash and RAM sizes are measured for Uno and Mega on every change (`test/footprint`).
- API documentation comments.

### Removed

- `Shell.call()` from the public API. `Shell.exec()` is the way to run a command line from the
  sketch.
- The built-in `FREEMEM` command. The README shows how to write it as a command of your own.
- The integer prefixes `0b` (binary) and `0o` (octal). Integers are decimal or, with `0x`, hex.
- The framing interface (`ShellFraming`, `Shell.setFraming()`, `ERR:Bad frame`). A framing is now
  a `Stream` of the sketch's own between the port and the shell; `examples/Advanced/Framing` shows one.
  Every sketch gets about 300 bytes of flash and 20 bytes of RAM smaller on an Uno.

### Fixed

- `PIN` and `APIN` accepted a missing or invalid pin number.
- `EEREAD` and `EEWRITE` check address, length and hex digits, and `EEWRITE` writes nothing when
  any part of the line is wrong.
- A number or enum argument of 128 or more characters could be taken as valid or as missing.
- `Shell.exec()` with a flash string of the full line length was not terminated.
- `readHex` rejected a value that starts with `0B` (for example `0B1`). It is now read as hex.
- `HELP <cmd>` for a command that does not exist answers `ERR_08:Unknown command`. Before, the
  text came without `ERR:`, as if the command had succeeded.

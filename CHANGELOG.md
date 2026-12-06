# Changelog

Versions follow [semantic versioning](https://semver.org/). While the version is below 1.0.0,
a new minor version may change the API.

## 0.9.0 (unreleased)

First published version. The library existed before under the name ArduinoShell (up to 0.8.0),
but was never released to a registry.

### Changed

- Renamed to **MinShell**. The headers are `MinShell.h` (shell, HELP, RESET), `MinShellCore.h`
  (shell only) and `MinShellCmd.h` (PIN, APIN, EEREAD, EEWRITE).
- The repository has the standard Arduino library layout: sources in `src/`, sketches in `examples/`.
- The library uses no heap. On an Uno this saves about 620 bytes of flash and 7 bytes of RAM in a
  sketch that does not use `malloc` itself.

### Added

- ESP32 support at build level: classic ESP32 and ESP32-S3, Arduino-ESP32 core 2, 3 and 4.
  Not yet run on an ESP32 board.
- Examples: `Basic`, `Arguments`, `CustomErrors` and `BuiltinCommands`; under `Applications`
  `I2CRegisters`, `Login`, `ServiceMode` and `ScriptedStartup`; under `Advanced` `TwoEndpoints`
  and `Framing`.
- Flash and RAM sizes are measured for Uno and Mega on every change (`test/footprint`).
- API documentation comments.

### Removed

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
- `HELP <cmd>` for a command that does not exist answers `ERR:Unknown command`. Before, the
  text came without `ERR:`, as if the command had succeeded.

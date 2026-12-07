# Arduino API for the desktop tests

The unit tests in `test/test_unit` run on a desktop computer (`pio test -e native`), where there
is no Arduino core. This folder supplies the small part of the Arduino API that the library and
the tests use. It is used by the `native` environment in `platformio.ini` only and is not part of
the library: the PlatformIO package leaves out `test/`, and no file under `src/` includes
anything from here.

## Files copied from the Arduino core (LGPL-2.1-or-later)

`Print` and `Stream` are the classes of the AVR core, so numbers are printed on the desktop
exactly as on a board. The files come from
[ArduinoCore-avr](https://github.com/arduino/ArduinoCore-avr) 1.8.8, directory `cores/arduino`,
and keep their licence headers.

| File | Changes |
|---|---|
| `Print.h` | none |
| `Printable.h` | none |
| `Stream.h` | none |
| `Print.cpp` | `print(const String &)` and `println(const String &)` removed |
| `Stream.cpp` | `readString()` and `readStringUntil()` removed |

The removed functions need the `String` class, which the tests do not have. Both `.cpp` files
say so in their header.

## Files written for MinShell (MIT)

`Arduino.h`, `ArduinoStubs.cpp`, `EEPROM.h`, `WString.h`, `avr/pgmspace.h`: constants, pin and
EEPROM stand-ins, and `F()` / `PROGMEM` for a computer where flash and RAM are the same memory.

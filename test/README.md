# Tests

| Folder | What | How to run |
|---|---|---|
| `test_unit/` | Unit tests on the desktop: everything that needs no hardware | `pio test -e native` (needs a desktop GCC) |
| `test_board/` | The few tests that need a board: texts read from flash, the real EEPROM, a real pin | `pio test -e mega` with the board connected; also `-e uno`, `-e esp32dev`, `-e esp32s3`, `-e esp32c3` |
| `native/` | The small part of the Arduino API that the desktop tests need ([README](native/README.md)) | used by `test_unit` |
| `footprint/` | Sketches that measure flash and RAM use ([README](footprint/README.md)) | `pio run -d test/footprint`, then `python test/footprint/sizes.py` |
| `examples.txt`, `build_examples.py` | The list of example sketches and the script that builds them all | `python test/build_examples.py avr` or `esp32` |

`TesterStream.h` and `TesterPrint.h` are helpers of the tests: a `Stream` and a `Print` that
keep what the shell writes, so a test can compare it.

`RESET` is not tested automatically (a test ends at the reset). Type it once by hand, for
example in the BuiltinCommands example.

# MinShell

A small-footprint serial command shell library for Arduino boards. Firmware registers commands in a table; the library reads lines from one or more `Stream` endpoints, parses arguments and calls the handlers.

Originally AVR only. ESP32 is supported at build level: classic ESP32, ESP32-S3 and ESP32-C3 compile on Arduino-ESP32 core 2, 3 and 4. Run on boards, all on core 3: classic ESP32 (the on-board test 5 of 5; all ten examples by script, without extra wiring, so not: pin 4 to GND, an I2C chip, the second port of `TwoEndpoints`); ESP32-S3 over its UART port (the on-board test 5 of 5 since the test drives GPIO 2 where `LED_BUILTIN` is 97, not a GPIO; `BuiltinCommands` `HELP`, `PIN`, `EEWRITE`, `EEREAD` by hand). ESP32-C3 (a board with only the chip's own USB, built with `-DARDUINO_USB_CDC_ON_BOOT=1`, which the `esp32c3` environment does not set; its on-board test ERRORED after 36 minutes because `pio test` lost the port when the board reset over its own USB, so it has not run) tried by hand: `BuiltinCommands` `HELP`, `PIN`, `EEWRITE`, `EEREAD`. Not run: cores 2 and 4; on the S3 and C3 `APIN`, `RESET` and the other examples. AVR: on a Mega 2560 the on-board test 5 of 5, `Basic` and `BuiltinCommands` (all commands); the other examples have not been run on AVR.

This file is deliberately short. The project is being revived after a long pause, and layout, build commands and conventions will be added here as each is settled and verified.

## What the library is for

A framework that makes a command-line interface cheap to add to firmware, both for finished products and for quick experiments.

- **One function per command.** A command is a handler function plus a help string; arguments are parsed for it (integers of several widths, hex, fixed-point decimals, enums, strings).
- **Uniform responses.** Results and errors are written in a small set of fixed formats, so a person or a program can read them.
- **Interactive hardware bring-up.** When a new chip is integrated, its functions can be exposed as commands with register values as parameters and tried interactively, which shortens the learning time.
- **Multiple endpoints.** Any `Stream` can be an endpoint. The same commands work over USB serial today and Bluetooth tomorrow by adding one stream.

## Design priority: small footprint

Small flash and RAM use is the defining property of this library and comes before convenience, generality and elegance. Some compromises in the code exist for this reason and are intentional.

- No heap use at runtime, no `String`, no STL, no exceptions or RTTI.
- Fixed-size static buffers, sized by `SHELL_*` build flags.
- Command names, help text and tables stay in flash (`PROGMEM`, `F()`), also when a target does not need it.
- Platform differences are resolved at compile time. Supporting a new platform must cost nothing on AVR.
- Do not add a feature, abstraction, virtual call or dependency without stating its flash and RAM cost on an AVR build. Optional features must be removable by not including or not registering them.
- If something looks awkward, assume it may be a size trade-off and ask before "cleaning it up".

## How we work

The owner is in charge; Claude assists.

- **Plan first.** For anything beyond a small fix, write a short plan and wait for approval before changing code.
- **Decisions belong to the owner.** API, naming, layout, platform scope and trade-offs are proposed, not chosen. Once made, they are recorded so later sessions do not reopen them.
- **Small, reviewable changes.** One topic per branch, small enough to read as a whole. The owner reviews, pushes and merges.
- **Hardware is the final test.** Desktop tests passing is not proof for code that touches pins, memory or storage; such a change is done when the owner has run it on a board.
- **The owner releases.** Version numbers, tags and publishing are the owner's steps.
- **Say what was verified.** Separate what was checked from what was assumed, and say when something was not run.

## Rules

1. **Never push to a remote.** Local commits, branches and tags are fine. The owner pushes.
2. **No co-author trailer** in commit messages, and no other AI attribution lines.
3. **Stay inside this repository.** Do not create, change or delete anything outside it. That includes the system temp folder and Claude's memory folder in the user profile. Use `.work/` (git-ignored) for notes, downloads and scratch files. Editing `.gitignore` is allowed.
4. **Use subagents and skills** for reading, summarising and routine work, on Opus, Sonnet or Haiku. Reserve the most capable model for critical or architectural decisions.
5. **Ask before hard-to-reverse or outward-facing steps**: restructuring the repo, renaming the library, anything that touches a registry or the GitHub repository settings.

## Current state

If `.work/00-HANDOFF.md` exists, read it first. It holds the assessment of the project, the decisions made so far, the open ones, and the planned order of work.

## Where things are today

- Library sources: `src/` (standard Arduino/PlatformIO library layout). Public headers: `MinShell.h` (shell + HELP + version macros from `shell/ShellVersion.h`), `MinShellCommands.h` (RESET, PIN, APIN, EEREAD, EEWRITE), `MinShellFormatter.h` (optional output formatter, object `ShellOutput`: TXT, JSON, TAB, CSV; uses nothing of the shell); internals in `src/shell/` and `src/shellcmd/`
- Examples: `examples/` (built with `pio ci examples/<path> --lib src --board uno`; all of them with `python test/build_examples.py avr` or `esp32`), in three groups, shown by the Arduino IDE as sub-menus. Top level, first steps: `Basic`, `Arguments` (one command per argument reader), `CustomErrors` (error codes), `BuiltinCommands` (PIN, APIN, EEREAD, EEWRITE, RESET). `Applications/`: `I2CRegisters` (chip bring-up over I2C), `Login` (table switch behind a password, or by a pin at start-up), `ScriptedStartup` (`Shell.exec` from the sketch). `Advanced/`: `TwoEndpoints` (needs `Serial1`: Mega or ESP32, not Uno), `Framing` (checksum frames by a `Stream` of the sketch's own, `ChecksumStream.h`; the library has no framing interface), `Formatter` (one answer as TXT, JSON, TAB or CSV). A new example is also added to `test/examples.txt`, the one list that CI and the local check build from
- Drafts: `extras/drafts/` holds sketches that compile but have not been run on a board; they are not offered as examples, are left out of the PlatformIO package and are built in CI. `Telnet` (the shell on TCP port 23 through a `Stream` of the sketch's own, `TelnetStream.h`; Ethernet shield on AVR, which needs the Arduino `Ethernet` library as `lib_deps` in the `pio ci` call, Wi-Fi on ESP32), `WebConsole` (ESP32 only: a terminal in a web page, lines run with `Shell.exec` into the HTTP response; uses the core's `WebServer` library; in the ESP32 lists of the workflows only). Known faults are listed in `extras/drafts/README.md`
- User documentation: `README.md` (kept to about 200 lines: what the library is, what it costs, a first command, the tables; its footprint table repeats `test/footprint/baseline.csv`: update both together), `docs/GUIDE.md` (everything else a user needs; the formatter's cost there, in the Formatter example and in `ShellFormatter.h` is the formatter row of the baseline minus the one-command row), `docs/VERSIONS.md` (what a version number promises), `docs/RELEASING.md` (the maintainer's release checklist; not on the API pages), `CHANGELOG.md`, `CONTRIBUTING.md`, `docs/DECISIONS.md` (lasting design decisions with reasons). Code snippets in README and guide were compiled before they went in. Links from the README to files under `docs/` and `examples/` are full GitHub addresses, because the README is also shown where those files are not
- API documentation: Doxygen comments in the public headers under `src/shell/`; `doxygen Doxyfile` writes HTML to `docs/api/` (git-ignored). `.github/workflows/docs.yml` publishes it on GitHub Pages and is started by hand
- A line ends with CR; LF is ignored. A terminal that sends LF only gets no answer (documented in the README and the examples)
- ESP32: `platformio.ini` has three environments, `esp32dev`, `esp32s3` and `esp32c3`, on a pinned platform for Arduino-ESP32 core 3, the main target. Cores 2 and 4 are built with the examples only, in `esp32-all.yml`. The AVR platform, core and compiler are pinned too. Platform differences are `#if`s inside the command files (EEPROM, RESET); there is no platform header. The ESP32 platform's own flags weaken `-Werror`, which is accepted: shared code is fully checked on AVR and the desktop
- Footprint: `test/footprint/` holds six size sketches built for Uno and Mega with a pinned AVR toolchain (`pio run -d test/footprint`, then `python test/footprint/sizes.py`). `test/footprint/baseline.csv` is the size reference; a change that alters any size updates it in the same commit (`sizes.py --update`)
- CI: `.github/workflows/ci.yml` runs on pull requests to `main` and on pushes to it: native unit tests, the on-board test (built, not run) and the examples for Uno and Mega, footprint check (fails when any size differs from `baseline.csv`), the on-board test and the examples for classic ESP32 on core 3 (sizes printed, not compared), the version check, and arduino-lint (strict, `submit` until the registry has the library). A pushed `v*` tag runs all of it again and checks the tag against the version. Library, tests and sketches are built with warnings as errors. `.github/workflows/esp32-all.yml` builds the examples on all ESP32 cores and all three boards and is started by hand before a release. Both publish nothing; only `docs.yml` publishes (the API pages)
- Tests: `test/test_unit` (desktop, `pio test -e native`; everything that needs no hardware) and `test/test_board` (needs a board: `pio test -e mega`, `-e uno`, `-e esp32dev`, `-e esp32s3`, `-e esp32c3`; only what a desktop cannot show: texts from flash, the real EEPROM, a real pin). There is no firmware in this project: `pio run` builds nothing. The native build gets its Arduino API from the shim in `test/native/` (Print/Stream copied from ArduinoCore-avr, LGPL headers kept)
- `platformio.ini` is for developing the library only: it compiles `src/` as project sources, not as a library dependency (reason in the file)
- Package manifests: `library.json` and `library.properties` at the repo root. The version is in four places (both manifests, `src/shell/ShellVersion.h`, the newest dated `CHANGELOG.md` heading `## X.Y.Z (YYYY-MM-DD)`); on `main` it is the last released one (0.8.0 until the 0.9.0 release pull request, though 0.8.0 was never published). `python tools/check_version.py` checks them
- Issue forms: `.github/ISSUE_TEMPLATE/` (bug, feature, documentation; blank issues off)
- `tools/`: maintainer scripts, left out of the PlatformIO package (`check_version.py`)

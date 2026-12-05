# Contributing to MinShell

Bug reports and pull requests are welcome. Please open an issue before a larger change, so the
direction can be agreed first.

## The one rule: footprint first

MinShell exists to be small. Flash and RAM use on AVR come before convenience, generality and
elegance, and some code looks the way it does for that reason.

- No heap, no `String`, no STL, no exceptions.
- Names, help texts and tables stay in flash (`PROGMEM`, `F()`).
- Platform differences are settled at compile time. Support for another platform must cost
  nothing on AVR.
- A new feature states its cost in bytes on an Uno, and must be removable by not including or not
  registering it.
- If something looks awkward, it may be a size trade-off. Ask before cleaning it up.

## Building and testing

The repository is a [PlatformIO](https://platformio.org/) project for developing the library.

```sh
pio test -e native                        # unit tests on the desktop (needs a desktop GCC)
pio run -e uno -e mega                    # tester firmware for Uno and Mega
pio run -e esp32dev                       # tester firmware for a classic ESP32
pio ci examples/Basic --lib src --board uno
pio test -e mega                          # integration tests on a connected Mega
```

Measure the footprint before and after your change:

```sh
pio run -d test/footprint
python test/footprint/sizes.py            # sizes and the difference from baseline.csv
```

If a size changes on purpose, run `python test/footprint/sizes.py --update` and commit
`test/footprint/baseline.csv` with the change, so the pull request shows the difference.
Details are in [test/footprint/README.md](https://github.com/skaygin/min-shell/blob/main/test/footprint/README.md).

Desktop tests are not proof for code that touches pins, memory or storage. Say in the pull
request what was run on a board and what was not.

## Pull requests

- One topic per pull request, small enough to read as a whole.
- Branch from `main`; branch names start with `feat/`, `fix/`, `chore/` or `docs/`.
- CI must pass: unit tests, AVR and ESP32 builds with warnings as errors, and the footprint check.
- Pull requests are squash-merged.
- Add a line to [CHANGELOG.md](CHANGELOG.md) for anything a user of the library would notice.

## How AI assistance is used

Parts of the code, tests and documentation in this repository are written with the help of an
AI coding assistant (Claude). The maintainer decides what is built, reviews every change, runs
the hardware tests and makes the releases; the assistant proposes and drafts. Design decisions
and their reasons are recorded in [docs/DECISIONS.md](docs/DECISIONS.md).

Contributors may use such tools too. You are responsible for what you submit: read it, test it,
and say what you verified.

## License

By contributing you agree that your contribution is released under the MIT license of this
project. The files in `test/native/` that are copied from the Arduino AVR core keep their LGPL
headers and are used for the desktop tests only.

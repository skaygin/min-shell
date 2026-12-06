# Contributing to MinShell

Thank you for your interest in MinShell. The most helpful contribution is a good report: a bug,
a board that does not work, a missing feature, or a place where the documentation is unclear.

## Reports are welcome, code changes are made by the maintainer

MinShell is maintained by one person. Every change is written by the maintainer, with the help
of an AI coding assistant, and is measured and tested before it is merged.

For that reason this project **does not merge pull requests that change code**. Please open an
[issue](https://github.com/skaygin/min-shell/issues) instead.

This says nothing about the quality of anyone's code. The library has one hard goal, a small
footprint, and it is easier to keep flash use, RAM use, the API and the style consistent when all
changes go through the same hands and the same process.

If you already have a patch, you are welcome to link it or paste it into the issue as an
illustration of the idea. It will be read with thanks, and the change will then be written again
for this repository. A pull request that changes code will be closed with a pointer to this page.

MinShell is MIT licensed, so you are free to fork it and change it for your own needs.

## Reporting a bug

Please include:

- the board and the core version (for example "Uno, Arduino AVR Boards 1.8.6" or "ESP32-S3,
  Arduino-ESP32 3.1.0"), and the MinShell version;
- the smallest sketch that shows the problem;
- what you sent, what came back, and what you expected;
- the line ending your terminal sends. A line must end with a carriage return.

## Asking for a feature

Describe what you want to do with your firmware, not only the function you would add. Often
there is already a way, or a smaller one.

Please keep in mind what the library is for. Flash and RAM use on AVR come before convenience
and generality:

- no heap, no `String`, no STL, no exceptions;
- names, help texts and tables stay in flash;
- support for another platform must cost nothing on AVR;
- a feature must be removable by not including or not registering it.

A request may be declined, or answered with an example sketch instead of a library change, when
it would cost bytes in every build. The reasons behind the design are in
[docs/DECISIONS.md](docs/DECISIONS.md).

## What happens to your report

The maintainer answers the issue, decides whether and how to do it, and makes the change. Things
a user would notice are listed in [CHANGELOG.md](CHANGELOG.md), with thanks to the reporter.
This is a spare-time project, so an answer can take a while.

## Building and testing it yourself

Useful for checking a bug or working on a fork. The repository is a
[PlatformIO](https://platformio.org/) project.

```sh
pio test -e native                        # unit tests on the desktop (needs a desktop GCC)
pio run -e uno -e mega                    # tester firmware for Uno and Mega
pio run -e esp32dev                       # tester firmware for a classic ESP32
pio ci examples/Basic --lib src --board uno
pio test -e mega                          # integration tests on a connected Mega
```

Flash and RAM sizes:

```sh
pio run -d test/footprint
python test/footprint/sizes.py            # sizes and the difference from baseline.csv
```

Details are in [test/footprint/README.md](https://github.com/skaygin/min-shell/blob/main/test/footprint/README.md).

## How AI assistance is used

The code, tests and documentation in this repository are written with the help of an AI coding
assistant (Claude). The maintainer decides what is built, reviews every change, runs the
hardware tests and makes the releases.

## License

MinShell is released under the MIT license. The files in `test/native/` that are copied from the
Arduino AVR core keep their LGPL headers and are used for the desktop tests only.

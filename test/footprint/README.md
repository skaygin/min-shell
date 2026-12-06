# Footprint sketches

Six small sketches that measure what MinShell costs in flash and RAM on an Arduino Uno and an Arduino Mega.

| Sketch | What it contains |
|---|---|
| `bare` | empty `setup`/`loop` |
| `serial` | serial echo, no shell (the comparison point) |
| `one` | shell core with one command (`MinShellCore.h`) |
| `builtin` | plus HELP, RESET (`MinShell.h`) |
| `full` | plus PIN, APIN, EEREAD, EEWRITE (`MinShellCommands.h`) |
| `formatter` | shell core with one command that writes its answer with the formatter (`MinShellFormatter.h`) |

`baseline.csv` holds the reference sizes in bytes: flash = `.text` + `.data`, RAM = `.data` + `.bss` (static RAM only; the stack is not counted).

## Use

From the repository root:

```sh
pio run -d test/footprint                 # build all twelve sketches
python test/footprint/sizes.py            # print sizes and the difference from baseline.csv
```

`sizes.py` exits with an error when any size differs from `baseline.csv`. CI runs both commands on every pull request, so a change that alters the footprint fails until the table is updated.

When a change in size is intended:

```sh
python test/footprint/sizes.py --update   # write the new sizes to baseline.csv
```

Commit `baseline.csv` together with the change, so the pull request shows the size difference.

The AVR toolchain versions are pinned in `platformio.ini` so that sizes match on every machine. Changing the pins belongs in a branch of its own, with `baseline.csv` updated in the same commit.

"""Compare the footprint sketches' flash and RAM sizes with baseline.csv.

Run after `pio run -d test/footprint`:

    python test/footprint/sizes.py            print sizes and differences;
                                              exit 1 if any size differs
    python test/footprint/sizes.py --update   write the measured sizes to baseline.csv

Flash = .text + .data, RAM = .data + .bss (static RAM only), read with avr-size -A.
In GitHub Actions the table is also written to the job summary.
"""

import csv
import os
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
BUILD = HERE / ".pio" / "build"
BASELINE = HERE / "baseline.csv"


def avr_size_tool():
    core = Path(os.environ.get("PLATFORMIO_CORE_DIR", Path.home() / ".platformio"))
    exe = "avr-size.exe" if os.name == "nt" else "avr-size"
    tool = core / "packages" / "toolchain-atmelavr" / "bin" / exe
    if not tool.exists():
        sys.exit(f"avr-size not found at {tool}; build the sketches first")
    return tool


def measure(tool, elf):
    out = subprocess.run([str(tool), "-A", str(elf)], check=True, capture_output=True, text=True).stdout
    sec = {}
    for line in out.splitlines():
        parts = line.split()
        if len(parts) >= 2 and parts[0] in (".text", ".data", ".bss"):
            sec[parts[0]] = int(parts[1])
    text, data, bss = sec.get(".text", 0), sec.get(".data", 0), sec.get(".bss", 0)
    return text + data, data + bss


def read_baseline():
    if not BASELINE.exists():
        return {}
    with BASELINE.open(newline="") as f:
        return {r["env"]: (int(r["flash"]), int(r["ram"])) for r in csv.DictReader(f)}


def delta(new, old):
    if old is None:
        return "new"
    d = new - old
    return f"{d:+d}" if d else "0"


def main():
    update = "--update" in sys.argv[1:]
    tool = avr_size_tool()
    base = read_baseline()

    measured = {}
    for env_dir in sorted(p for p in BUILD.iterdir() if p.is_dir()) if BUILD.exists() else []:
        elf = env_dir / "firmware.elf"
        if elf.exists():
            measured[env_dir.name] = measure(tool, elf)

    missing = sorted(set(base) - set(measured))
    if missing:
        sys.exit("not built: " + ", ".join(missing) + " (run: pio run -d test/footprint)")
    if not measured:
        sys.exit("nothing was built (run: pio run -d test/footprint)")
    if not base and not update:
        sys.exit("baseline.csv is missing or empty: nothing to compare with")

    if update:
        with BASELINE.open("w", newline="") as f:
            w = csv.writer(f, lineterminator="\n")
            w.writerow(["env", "flash", "ram"])
            for env, (flash, ram) in sorted(measured.items()):
                w.writerow([env, flash, ram])
        print(f"wrote {len(measured)} rows to {BASELINE.name}")
        return 0

    rows, changed = [], []
    for env, (flash, ram) in sorted(measured.items()):
        old = base.get(env)
        df = delta(flash, old[0] if old else None)
        dr = delta(ram, old[1] if old else None)
        if df != "0" or dr != "0":
            changed.append(env)
        rows.append((env, flash, df, ram, dr))

    head = ("sketch", "flash", "diff", "RAM", "diff")
    widths = [max(len(str(r[i])) for r in rows + [head]) for i in range(5)]
    fmt = lambda r: "  ".join(str(c).ljust(w) if i == 0 else str(c).rjust(w) for i, (c, w) in enumerate(zip(r, widths)))
    print(fmt(head))
    for r in rows:
        print(fmt(r))

    if changed:
        verdict = (f"Sizes differ from baseline.csv: {', '.join(changed)}. "
                   "If the change is intended, run `python test/footprint/sizes.py --update` "
                   "and commit baseline.csv with it.")
    else:
        verdict = "All sizes match baseline.csv."
    print()
    print(verdict)

    summary = os.environ.get("GITHUB_STEP_SUMMARY")
    if summary:
        with open(summary, "a", encoding="utf-8") as f:
            f.write("## Footprint (bytes, AVR)\n\n| Sketch | Flash | Diff | RAM | Diff |\n|---|---:|---:|---:|---:|\n")
            for r in rows:
                f.write("| " + " | ".join(str(c) for c in r) + " |\n")
            f.write(f"\n{verdict}\n")

    return 1 if changed else 0


if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2022-2026 Serkan KAYGIN
"""Checks that the library version is the same in all the places that hold it.

    python tools/check_version.py                 the four places agree
    python tools/check_version.py --tag v0.9.0    also: the tag is "v" + version,
                                                  and the version is released

The places: library.properties, library.json, src/shell/ShellVersion.h
(three numbers and the text) and the newest dated heading of CHANGELOG.md.
Changelog headings are "## X.Y.Z (unreleased)" or "## X.Y.Z (YYYY-MM-DD)", the
latter with " [YANKED]" after it for a withdrawn version.
Before the first release there is no dated heading, and that point is skipped.
Prints one line per fault; exit code 1 on a fault.
"""
import argparse
import json
import os
import re
import sys

VERSION = re.compile(r"^(\d+)\.(\d+)\.(\d+)$")
HEADING = re.compile(r"^## (\S+) \((unreleased|\d{4}-\d{2}-\d{2})\)( \[YANKED\])?\s*$")


def read(root, name):
    with open(os.path.join(root, name), encoding="utf-8") as f:
        return f.read()


def check(root, tag):
    faults = []

    props = re.search(r"^version=(.*)$", read(root, "library.properties"), re.M)
    version = props.group(1).strip() if props else ""
    if not VERSION.match(version):
        return [f"library.properties: version '{version}' is not MAJOR.MINOR.PATCH"]
    numbers = tuple(int(n) for n in VERSION.match(version).groups())

    manifest = json.loads(read(root, "library.json")).get("version")
    if manifest != version:
        faults.append(f"library.json: version '{manifest}', library.properties has '{version}'")

    header = read(root, "src/shell/ShellVersion.h")
    found = {}
    for part in ("MAJOR", "MINOR", "PATCH"):
        m = re.search(rf"^#define MINSHELL_VERSION_{part} (\d+)\s*$", header, re.M)
        found[part] = int(m.group(1)) if m else None
    m = re.search(r'^#define MINSHELL_VERSION "([^"]*)"\s*$', header, re.M)
    text = m.group(1) if m else None
    if (found["MAJOR"], found["MINOR"], found["PATCH"]) != numbers:
        faults.append(f"ShellVersion.h: numbers {found['MAJOR']}.{found['MINOR']}.{found['PATCH']}, "
                      f"expected {version}")
    if text != version:
        faults.append(f"ShellVersion.h: text '{text}', expected '{version}'")

    headings = []
    for line in read(root, "CHANGELOG.md").splitlines():
        if line.startswith("## "):
            m = HEADING.match(line)
            if not m or not VERSION.match(m.group(1)):
                faults.append(f"CHANGELOG.md: heading '{line}' is not '## X.Y.Z (unreleased)' "
                              f"or '## X.Y.Z (YYYY-MM-DD)'")
                continue
            headings.append((m.group(1), m.group(2)))
    for i, (v, when) in enumerate(headings):
        if when == "unreleased" and i > 0:
            faults.append(f"CHANGELOG.md: '{v} (unreleased)' is not the top heading")
    dated = [v for v, when in headings if when != "unreleased"]
    if dated and dated[0] != version:
        faults.append(f"CHANGELOG.md: newest dated heading is {dated[0]}, expected {version}")
    if headings and headings[0][1] == "unreleased":
        top = tuple(int(n) for n in VERSION.match(headings[0][0]).groups())
        if top <= numbers:
            faults.append(f"CHANGELOG.md: '{headings[0][0]} (unreleased)' is not higher than {version}")

    if tag is not None:
        if tag != "v" + version:
            faults.append(f"tag '{tag}' is not 'v{version}'")
        if not headings or headings[0][1] == "unreleased" or headings[0][0] != version:
            faults.append(f"tag '{tag}': the top changelog heading must be {version} with a date")
    return faults


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--tag", help="the pushed tag, e.g. v0.9.0")
    parser.add_argument("--root", default=os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                        help="repository folder (default: the one this script is in)")
    args = parser.parse_args()
    faults = check(args.root, args.tag)
    for fault in faults:
        print(fault)
    if faults:
        return 1
    print("version", re.search(r"^version=(.*)$", read(args.root, "library.properties"), re.M)
          .group(1).strip() + ": OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())

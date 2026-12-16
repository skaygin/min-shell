#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
# Copyright (c) 2022-2026 Serkan KAYGIN
"""Builds the sketches listed in test/examples.txt with `pio ci`.

    python test/build_examples.py avr
    python test/build_examples.py esp32 [--boards esp32dev,esp32-s3-devkitc-1,esp32-c3-devkitm-1]
                                        [--platform platformio/espressif32@9.0.0]

The sketches are compiled with warnings as errors (the Arduino core and other
libraries are not). Platform versions come from platformio.ini, sections [avr]
and [esp32], unless --platform is given. Exit code 1 if any build fails.
"""
import argparse
import configparser
import os
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
AVR_BOARDS = {"uno": "uno", "mega": "megaatmega2560"}
WARNINGS = "build_src_flags=-Wall -Wextra -Werror"


def read_list():
    entries = []
    with open(os.path.join(ROOT, "test", "examples.txt"), encoding="utf-8") as f:
        for line in f:
            line = line.split("#")[0].strip()
            if not line:
                continue
            words = line.split()
            boards = [w for w in words[1:] if w in ("uno", "mega", "esp32")]
            lib_deps = [w for w in words[1:] if w not in boards]
            entries.append((words[0], boards, lib_deps))
    return entries


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("target", choices=["avr", "esp32"])
    parser.add_argument("--boards", default="esp32dev", help="ESP32 boards, comma separated")
    parser.add_argument("--platform", help="ESP32 platform, instead of the one in platformio.ini")
    parser.add_argument("--build-dir", help="build folder (removed after each sketch)")
    args = parser.parse_args()

    ini = configparser.ConfigParser(interpolation=None)
    ini.read(os.path.join(ROOT, "platformio.ini"), encoding="utf-8")
    jobs = []  # (path, board, options)
    for path, boards, lib_deps in read_list():
        if args.target == "avr":
            packages = ", ".join(ini["avr"]["platform_packages"].split())
            for name in boards:
                if name in AVR_BOARDS:
                    options = ["platform=" + ini["avr"]["platform"], "platform_packages=" + packages]
                    if lib_deps:
                        options.append("lib_deps=" + ", ".join(lib_deps))
                    jobs.append((path, AVR_BOARDS[name], options))
        elif "esp32" in boards:
            platform = args.platform or ini["esp32"]["platform"]
            for board in args.boards.split(","):
                jobs.append((path, board, ["platform=" + platform]))
    if not jobs:
        sys.exit("no sketch to build: is test/examples.txt empty?")

    failed = []
    for path, board, options in jobs:
        print("== %s %s" % (path, board), flush=True)
        command = ["pio", "ci", os.path.join(ROOT, path), "--lib", os.path.join(ROOT, "src"), "--board", board]
        for option in options + [WARNINGS]:
            command += ["--project-option", option]
        if args.build_dir:
            command += ["--build-dir", args.build_dir]
        result = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace")
        if result.returncode != 0:
            print(result.stdout)
            failed.append("%s %s" % (path, board))
        else:
            for line in result.stdout.splitlines():
                if line.startswith(("RAM:", "Flash:")):
                    print(line)
        if args.build_dir:
            shutil.rmtree(args.build_dir, ignore_errors=True)
    print("%d built, %d failed" % (len(jobs) - len(failed), len(failed)))
    for name in failed:
        print("FAILED: " + name)
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()

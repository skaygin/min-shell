// SPDX-License-Identifier: MIT
// Copyright (c) 2022-2026 Serkan KAYGIN
#ifndef MINSHELL_SHELL_VERSION_H
#define MINSHELL_SHELL_VERSION_H

/**
 * @file ShellVersion.h
 * @brief The library version, as numbers and as text. Included by MinShell.h.
 *
 * Macros only: nothing is added to a sketch that does not use them.
 * The same version is in library.properties, library.json and the newest dated
 * heading of CHANGELOG.md; tools/check_version.py checks that they agree.
 */

/** Major version: a new one may break a sketch (see docs/VERSIONS.md). */
#define MINSHELL_VERSION_MAJOR 0
/** Minor version. */
#define MINSHELL_VERSION_MINOR 8
/** Patch version: fixes only. */
#define MINSHELL_VERSION_PATCH 0
/** The version as text, e.g. for `Serial.println(F(MINSHELL_VERSION));`. On AVR print it with `F()`, or the text is copied to RAM. */
#define MINSHELL_VERSION "0.8.0"

#endif //MINSHELL_SHELL_VERSION_H

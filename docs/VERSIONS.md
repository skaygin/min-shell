# Versions

MinShell versions are `MAJOR.MINOR.PATCH`, after [semantic versioning](https://semver.org/).
This page says what a version number promises.

## What the promise covers

The public interface:

- the header names (`MinShell.h`, `MinShellCommands.h`, `MinShellFormatter.h`);
- everything documented in the README, the guide and the API pages: `Shell` and its functions,
  the argument readers, `ShellOutput`, the `SHELL_*` macros, return codes and build flags;
- what goes over the wire: the line ending, the answer format, the error codes and texts, the
  prompt;
- the syntax and answers of the built-in commands (HELP, RESET, PIN, APIN, EEREAD, EEWRITE);
- the supported platforms and cores.

Not covered: files under `src/shell/` and `src/shellcmd/` that a sketch does not include itself,
anything marked internal, the examples, `extras/`, the tests, and exact flash and RAM numbers.

## Below 1.0.0 (now)

- 0.x means: usable, but the public interface is not yet promised.
- A new **0.MINOR** version (0.9.x to 0.10.0) may break a sketch. The changelog says what to
  change.
- A new **0.x.PATCH** version (0.9.0 to 0.9.1) is fixes only: a sketch that built and worked
  keeps building and working.
- After 0.9 comes 0.10 if another breaking round is needed. 0.10 is not 1.0.

### What 0.9.0 is

The first published version: all planned features are in, and it builds for AVR and ESP32. It is
called 0.9 and not 1.0 because the interface has not yet been proven by use: parts were never
run on a board, and nobody outside has tried it.

### When it becomes 1.0.0

All of these:

1. Every example in `examples/` has been run on an Uno or Mega, and on one classic ESP32 and one
   ESP32-S3.
2. The library has been used in at least one real firmware project.
3. A 0.9.x version has been public for about three months and no report or own use has asked
   for a change to the public interface. If one is needed, it goes into 0.10.0 and the three
   months start again.
4. README, guide and API pages describe everything covered by the promise.

Drafts in `extras/` do not block 1.0.0.

## From 1.0.0 on

- **PATCH** (1.0.0 to 1.0.1): bug fixes only. A sketch that built and worked keeps building and
  working. Size may change by a few bytes when a fix needs it; the changelog says how much.
- **MINOR** (1.0.1 to 1.1.0): new things that an existing sketch does not have to use: a new
  reader, command, build flag, example, platform or core. An unchanged sketch still builds and
  behaves the same, and does not grow unless the changelog says so and why. A name may be marked
  as deprecated here; it keeps working.
- **MAJOR** (1.x to 2.0.0): anything that can break an existing sketch or a program talking to
  it: a renamed or removed name, a changed parameter order, a changed answer format or error
  text, a changed default of a build flag, a platform or core no longer supported, a size
  increase that every sketch pays.
- A name is removed only in a MAJOR version, and only after it was marked deprecated in an
  earlier release.

## How versions are published

- The version is written in four places: `library.properties`, `library.json`, the macros
  `MINSHELL_VERSION_*` in `src/shell/ShellVersion.h`, and the newest dated heading of the
  changelog. CI checks that they agree. On `main` they hold the last released version and change
  only in the release pull request.
- The git tag is `v` and the version, for example `v0.9.0`.
- A published version is never changed. A mistake is fixed by the next patch version.
- There are no pre-release versions (`-rc`, `-beta`) in the registries.
- In PlatformIO, `lib_deps = skaygin/MinShell@^0.9.0` gets 0.9.x only; after 1.0, `^1.0.0` gets
  every 1.x.

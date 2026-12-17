# Releasing MinShell

The maintainer's checklist. Every step that pushes, tags or publishes is done by hand; nothing in
the repository tags, publishes or opens a pull request by itself. CI only checks.

What a version number promises is in [VERSIONS.md](VERSIONS.md).

## Where a release goes

| Target | How it gets the release | Can it be undone |
|---|---|---|
| Git tag `vX.Y.Z` | the maintainer pushes it | yes, until a registry or a GitHub Release has it |
| Arduino Library Manager | its indexer looks at the repository every hour and takes each new tag whose `library.properties` has a new version | no: a version is indexed once |
| PlatformIO Registry | `pio pkg publish` from the maintainer's computer | no: unpublishing within 72 hours is possible, but the number stays used |
| GitHub Release | created from the tag, with the changelog section as text | the text stays editable; with immutable releases the tag is locked |
| API pages (GitHub Pages) | the `API docs` workflow, started by hand | yes |

## The version in four places

1. `library.properties`, `version=`
2. `library.json`, `"version"`
3. `src/shell/ShellVersion.h`: `MINSHELL_VERSION_MAJOR`, `_MINOR`, `_PATCH` and the text
   `MINSHELL_VERSION`
4. `CHANGELOG.md`: the newest heading with a date, `## X.Y.Z (YYYY-MM-DD)`

On `main` they hold the last released version and change only in the release pull request.
Changes made since then are listed under one heading `## X.Y.Z (unreleased)` at the top of the
changelog, where X.Y.Z is the next version and higher than the released one.

`python tools/check_version.py` checks all of this. CI runs it on every pull request, and on a
pushed tag with `--tag`, which also checks that the tag is `v` + version and that the version has
its date.

## Before

1. `main` is green. The `(unreleased)` section of the changelog says everything a user would
   notice, written for users, with the size effect where there is one.
2. What changed has been run on a board. For 0.9.0: Basic and BuiltinCommands on an Uno or Mega,
   the examples on one ESP32, and the on-board test (`pio test -e mega`, `pio test -e esp32dev`).
   The drafts in `extras/drafts` do not have to run.
3. The `ESP32 all cores` workflow, started by hand, is green.
4. The release candidate is tried **without publishing**: in an empty PlatformIO project with
   `lib_deps = https://github.com/skaygin/min-shell.git#main`, and in the Arduino IDE with
   *Add .ZIP Library* and the zip of `main`. This replaces `-rc` versions.

## Release pull request

5. Branch `chore/release-X.Y.Z`:
   - the version in the four places; in the changelog, `(unreleased)` becomes the date;
   - the README install note, if it changes (for 0.9.0: the "not published yet" note goes);
   - `python tools/check_version.py` passes.

   CI green, including the version and lint jobs; squash-merge.

## Publish

Step 7 was tried as written in the rehearsal before 0.9.0, on `main` and in PowerShell 7. The
commands that push or publish (steps 6, 8, 9 and 11) cannot be rehearsed; steps 6, 8 and 9
were done for 0.9.0 (step 8 with the mistake noted there).

6. Tag and push:
   ```
   git pull
   git tag -a vX.Y.Z -m "MinShell X.Y.Z"
   git push origin vX.Y.Z
   ```
   CI runs on the tag. Wait for green. If it fails, delete the tag locally and on GitHub, fix on a
   branch, tag again; this is allowed as long as no registry or GitHub Release has the version.
7. Clean export and a last look:
   ```
   mkdir .work/release
   git archive --format=tar --prefix=MinShell/ vX.Y.Z -o .work/release/export.tar
   tar -x -f .work/release/export.tar -C .work/release
   pio pkg pack .work/release/MinShell -o .work/release/
   tar -tzf .work/release/MinShell-X.Y.Z.tar.gz
   arduino-lint --library-manager update --compliance strict .work/release/MinShell
   ```
   `.work/release` must not exist before. The tarball holds `src/`, `examples/`, the two
   manifests, `keywords.txt`, README, LICENSE, CHANGELOG and CONTRIBUTING, and nothing else. For
   the first release, before the library is in Arduino's index, use `--library-manager submit`.
8. **First release only: the Arduino registry**, before PlatformIO. In a fork of
   `arduino/library-registry`, add `https://github.com/skaygin/min-shell` to `repositories.txt`
   and open a pull request. A bot checks the repository. The pull request goes **from the fork's
   branch to `arduino/library-registry`, base `main`**. For 0.9.0 the first one was opened inside
   the fork (`skaygin:main` from a `skaygin` branch), where the bot does not look; it was closed
   and opened again.
   - Refused: nothing has used the number yet. Delete the tag, fix on a branch, tag again, and
     comment in the registry pull request.
   - Accepted and merged: the version is in the index within the hour, in the IDE within a day.
     The lint job in `.github/workflows/ci.yml` has used `update` since 0.9.0.

   From the second release on the indexer takes the new tag by itself; there is no step here.
9. `pio account show` names the account that will own the package (`pio account login` if it
   shows none). Then publish the tarball that was looked at in step 7:
   `pio pkg publish .work/release/MinShell-X.Y.Z.tar.gz`
10. After about one hour:
    - `pio pkg show skaygin/MinShell` shows X.Y.Z; an empty project with
      `lib_deps = skaygin/MinShell@^X.Y.Z` builds Basic.
    - The Arduino indexer log at
      `http://downloads.arduino.cc/libraries/logs/github.com/skaygin/min-shell/` shows the tag
      taken; the next day the IDE offers X.Y.Z and Basic compiles. The line
      `Release MinShell:X.Y.Z already loaded, skipping` means the indexer has the version.
11. GitHub Release from the tag; its text is the version's changelog section. For 0.9.0, turn on
    immutable releases after this step. Start the `API docs` workflow.

## After

12. The next change that a user would notice adds `## X.Y.Z (unreleased)` at the top of the
    changelog, with the version it needs. Not before.

## When something goes wrong

| Situation | What to do |
|---|---|
| Version check or lint fails on the release pull request | fix on the branch; nothing is out |
| CI fails on the pushed tag | delete the tag locally and on GitHub, fix, tag again; allowed while no registry or Release has the version |
| The Arduino bot refuses the first submission | as above, then comment in the registry pull request |
| `pio pkg publish` refuses the version | the number is used; release the next patch version |
| A bug is found after publishing | fix on a branch, release X.Y.(Z+1); do not unpublish for an ordinary bug |
| The release is harmful (does not compile, damages data) | PlatformIO: `pio pkg unpublish skaygin/MinShell@X.Y.Z` within 72 hours. Arduino: release the fix; removal only by their request form. In the changelog the heading becomes `## X.Y.Z (YYYY-MM-DD) [YANKED]`, with one line why below it, and say so in the GitHub Release |
| Arduino does not show the version after a day | read the indexer log (step 10) |

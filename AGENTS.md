# AGENTS.md

Instructions for AI coding agents (Claude Code, Codex, Gemini/Antigravity,
Cursor, ...) and a quick start for human contributors. This file is the
single source of truth: `CLAUDE.md` and `GEMINI.md` only point here. Keep it
short; details live in [`docs/guidelines/`](docs/guidelines/README.md).

## Project

OpenCPN Weather Routing plugin (`weather_routing_pi`): computes optimal
sailing routes from boat polars and weather (GRIB forecasts, climatology),
shown in OpenCPN. C++17, wxWidgets 3.x, CMake, GPL v3+.

## Build and test

```sh
# Tests (unit + e2e), in the repository root
cmake -S . -B build -DOCPN_BUILD_TEST=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target weather_routing_pi_tests weather_routing_e2e -j8
ctest --test-dir build -j8 --output-on-failure

# Installable plugin tarball (for manual testing in OpenCPN)
rm -rf build && mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=RelWithDebInfo .. && make -j8 tarball
```

Use `build/` in the repository; it may be wiped at any time.

## Must

- **Never merge a PR.** The maintainer merges after testing it manually.
- **One change per branch and PR.** Branch names: `YYYY-MM-DD-short-topic`.
  PRs target `quinton-hoole/weather_routing_pi`, branch `master`.
- **Every build handed over for testing has a distinct version.** Commit
  first, then configure from scratch, so the version carries the commit
  hash.
- **Changes to plugin code get a manual test build** (tarball) and a
  description of what to test in the PR.
- **Never commit secrets, personal data, or private files** (e.g. the
  maintainer's own boat polars or configurations) without asking.
- **Don't use `git stash`** or anything that resets the whole working tree;
  copy files aside instead. Stage explicit paths, not `git add -A`.
- **State confidence explicitly.** Separate what was verified from what is
  inferred; don't present a guess as a diagnosis. Report failures plainly.
- **Keep tests green.** Add or update tests with every behaviour change.

<!-- EDIT: add or remove hard rules here. Keep this list short: these are
the rules an agent must never break. Preferences belong in the docs below. -->

## Guidelines (read the relevant one before starting)

- [Workflow](docs/guidelines/WORKFLOW.md): branches, commits, PRs, CI,
  manual testing, versions, definition of done, reporting.
- [Code style](docs/guidelines/CODE_STYLE.md): C++, CMake, Python.
- [Architecture](docs/guidelines/ARCHITECTURE.md): modules, boundaries,
  where new code goes.
- [UI design](docs/guidelines/UI_DESIGN.md): dialogs, wording, units,
  messages.
- [Testing](docs/guidelines/TESTING.md): unit and end-to-end tests, test
  data.

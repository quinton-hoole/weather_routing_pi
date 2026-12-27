# Code style

Conventions for C++, CMake and Python in this repository. When existing
code differs, follow the surrounding code in small edits and these rules in
new code; don't reformat untouched code.

## Must

- **Format new and changed C++ with the repository's `.clang-format`**
  (Google-based, 80 columns, 2-space indent). Format only the lines you
  change, e.g. with `git clang-format`.
- **No compiler warnings in new code** (GCC/Clang `-Wall`, MSVC level 3).
- **Portable code**: it must build with GCC, Clang and MSVC on Linux,
  macOS and Windows (x86 and ARM). Guard platform-specific code with
  `#ifdef` and keep the fallback working.
- **Don't edit generated files** (`src/WeatherRoutingUI.cpp`,
  `include/WeatherRoutingUI.h`): change `WeatherRouting.fbp` in
  wxFormBuilder and regenerate.
- **Initialise every member** at its declaration or in the constructor.
- **No new global mutable state**; pass dependencies in.

<!-- EDIT: .editorconfig asks for 4-space indents in *.cpp/*.h, but
.clang-format uses 2. Pick one and fix the other file. -->

## C++

- C++17. Prefer the standard library (`std::vector`, `std::unique_ptr`,
  `<algorithm>`) to hand-written equivalents; use wxWidgets types where the
  API requires them (`wxString`, `wxDateTime`).
- Ownership is explicit: `std::unique_ptr` for owning pointers, raw
  pointers/references only for non-owning access.
- Naming follows the existing code: `CamelCase` for classes and methods,
  `m_` prefix for members in UI classes, `snake_case` or `lowerCamel` for
  locals. <!-- EDIT: settle one convention for new code. -->
- Functions do one thing; prefer early returns to deep nesting.
- Errors: return a status (`bool`, or an error `wxString`) and report it to
  the user where it matters; don't throw across the plugin API. Never
  ignore an error silently.
- Logging: `wxLogMessage` for information useful in the OpenCPN log,
  `wxLogWarning` for problems. Avoid logging inside routing hot loops.
- Comments explain *why*, not *what*. Doxygen-style `/** */` on public
  APIs in headers.
- Floating point: compare with tolerances; write doubles to XML with
  `SetDoubleAttribute`, not the `int` overloads.
- Units in names where ambiguous: `speed_kn`, `dist_nm`, `dt_s`.

## CMake

- Formatted per `.cmake-format.yaml`.
- Targets and properties (`target_link_libraries`, `target_include_…`), not
  directory-wide settings.
- New source files are listed explicitly; no globbing.

## Python (tools and scripts)

- Python 3, standard library first; list third-party needs in the
  script's docstring.
- `argparse` for options, a `main()` and `if __name__ == "__main__":`.
- Formatted with `black` defaults. <!-- EDIT: confirm. -->

## Prefer

- Readability over cleverness.
- Small, focused functions and files.
- Deleting dead code over commenting it out.

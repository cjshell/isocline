# Contributing to Isocline

This repository packages and distributes `cjsh-isocline` as a standalone C11 library.

## Where changes belong

| Change area | Repository |
| --- | --- |
| Editor C implementation, public C API, terminal handling, completion engine | [cjshell/cjsh](https://github.com/cjshell/cjsh) (`cjsh-isocline/`) |
| CMake packaging, `pkg-config`, presets, single-header generator (`tools/`), examples, library tests, CI workflows, library documentation | `cjshell/isocline` (this repository) |

Do not edit files under `cjsh-isocline/` directly in this repository.
CI verifies that `HEAD:cjsh-isocline` matches the commit recorded in `CJSH_COMMIT` from `cjshell/cjsh`.
Submit editor fixes and features to `cjshell/cjsh`. Each change to `cjsh-isocline/` on `master` starts a mirror update.
CI tests the update and verifies it against current sources before it merges the pull request.

## Tooling

- C11 compiler (GCC or Clang)
- C++17 compiler (for C++ consumer tests and `examples/cpp_repl.cpp`)
- CMake 3.25 or newer for `CMakePresets.json` (CMake 3.16+ for downstream `add_subdirectory` / `FetchContent`)
- Ninja
- Python 3.9 or newer
- `pkg-config` (optional locally, used by packaging consumer tests when installed)
- LLVM 23 `clang-format` for standalone C/C++ formatting checks

## Build and test locally

Configure, build, and run all CTest suites for the static release preset:

```sh
cmake --preset release
cmake --build --preset release --parallel 2
ctest --preset release -j 2
```

Also run the shared library and sanitizer presets when changing CMake or C/C++ tests:

```sh
cmake --preset shared
cmake --build --preset shared --parallel 2
ctest --preset shared -j 2

cmake --preset debug
cmake --build --preset debug --parallel 2
ctest --preset debug -j 2
```

Run the standalone linter before opening a pull request:

```sh
python3 tools/lint.py
```

Format standalone C and C++ files under `examples/` and `tests/` with:

```sh
python3 tools/lint.py --fix
```

## Documentation

Build and check the MkDocs site locally:

```sh
python3 -m pip install -r docs/requirements.txt
mkdocs build --strict --config-file docs/mkdocs.yml
python3 tests/docs/check.py
```

## Release automation

Maintainers can run the [Publish Isocline](.github/workflows/publish.yml) workflow manually with any published stable `cjshell/cjsh` tag (`vX.Y.Z`).
The workflow builds the tagged editor in a separate checkout. It tests both formats on Linux and macOS before it publishes the assets and `SHA256SUMS`.
The API reference uses the latest stable release. Publishing an older tag leaves `main` unchanged.

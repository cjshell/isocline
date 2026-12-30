# Isocline [![Version](https://img.shields.io/github/v/release/cjshell/isocline?label=version)](https://github.com/cjshell/isocline/releases/latest) [![CI](https://img.shields.io/github/actions/workflow/status/cjshell/isocline/ci.yml?label=tests)](https://github.com/cjshell/isocline/actions/workflows/ci.yml) [![Documentation](https://img.shields.io/badge/documentation-online-blue)](https://cjshell.github.io/isocline/)

Isocline is a pure C11 interactive line editor library maintained by The CJShell Project.
It powers [CJ's Shell](https://github.com/cjshell/cjsh) and ships as a single-header file, a static library, and a shared library with CMake and `pkg-config` integration.

[Documentation](https://cjshell.github.io/isocline/) · [C API reference](https://cjshell.github.io/isocline/reference/api/) · [Examples](examples/) · [Releases](https://github.com/cjshell/isocline/releases)

## Capabilities

- **Multiline editing.** Edit multiline buffers with continuation callbacks, automatic indentation, line numbers, scrollbars, word wrap, undo/redo, and bracketed paste.
- **Completions and discovery.** Add word, quoted-word, and filename completers with fuzzy menus, inline hints, preview, spell correction, `Ctrl+R` history search, and a command palette.
- **Highlighting and BBCode.** Style live input, highlight matching braces, and print formatted terminal text with automatic 24-bit RGB to ANSI fallback.
- **Extensibility.** Use Emacs or modal Vi bindings, runoff key handlers, searchable custom menus, fish-style abbreviations, and metadata-backed shared history.

## Use the single header

Download [`isocline.h`](https://github.com/cjshell/isocline/releases/latest/download/isocline.h) from the latest release.
Define `ISOCLINE_IMPLEMENTATION` in one C11 file before any system headers.
Include `"isocline.h"` normally in every other C or C++ file.

```c
#define ISOCLINE_IMPLEMENTATION
#include "isocline.h"
#include <stdio.h>

int main(void) {
    ic_readline_result_t line = ic_readline_with_status("demo", NULL, NULL);
    if (line.input != NULL) {
        if (line.disposition == IC_READLINE_DISPOSITION_SUBMIT) {
            puts(line.input);
        }
        ic_free(line.input);
    }
    return line.disposition == IC_READLINE_DISPOSITION_ERROR;
}
```

Compile and run on macOS or Linux:

```sh
cc -std=c11 -pthread demo.c -o demo
./demo
```

For C++ programs, compile the `ISOCLINE_IMPLEMENTATION` unit with a C11 compiler and link that object into your C++ binary.

## Use with CMake or `pkg-config`

### CMake `FetchContent`

```cmake
include(FetchContent)
FetchContent_Declare(
    isocline
    GIT_REPOSITORY https://github.com/cjshell/isocline.git
    GIT_TAG        v2.2.0
)
FetchContent_MakeAvailable(isocline)

target_link_libraries(my_app PRIVATE isocline::isocline)
```

### Installed package (`find_package` or `pkg-config`)

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
cmake --install build --prefix /usr/local
```

Then link from CMake with `find_package(isocline REQUIRED CONFIG)` and `isocline::isocline`, or compile directly with `pkg-config`:

```sh
cc -std=c11 app.c $(pkg-config --cflags --libs isocline) -o app
```

See the [integration guide](docs/src/how-to/integration.md) for shared libraries (`-DBUILD_SHARED_LIBS=ON`), `add_subdirectory`, and `isocline::single_header`.

## Build and test locally

```sh
git clone https://github.com/cjshell/isocline.git
cd isocline
cmake --preset release
cmake --build --preset release --parallel 2
ctest --preset release -j 2
```

Run `./build/release/examples/isocline_example_completion_highlight` to try completions and highlighting interactively.

## Mirror and contribution policy

The `main` branch mirrors [cjsh-isocline/](https://github.com/cjshell/cjsh/tree/master/cjsh-isocline) after each editor change passes the standalone tests.
[CJSH_COMMIT](CJSH_COMMIT) identifies the source commit. [VERSION](VERSION) tracks the latest stable cjsh release.
Development builds can include changes since that release. Use a [release tag](https://github.com/cjshell/isocline/releases) to reproduce a stable build.

- [Report editor bugs and submit C source changes](https://github.com/cjshell/cjsh/issues) in `cjshell/cjsh`.
- [Contributing](CONTRIBUTING.md) explains how to develop packaging, CMake, examples, tests, and documentation here.
- [Packaging](PACKAGING.md) covers distribution builds, installed files, and checksums.
- [Security policy](SECURITY.md) explains private vulnerability reporting and security boundaries.

## Credits and license

Daan Leijen created [Isocline](https://github.com/daanx/isocline).
Caden Finley and contributors maintain this fork for The CJShell Project.
See [LICENSE](LICENSE) and [THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES).

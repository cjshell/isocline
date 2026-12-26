# Isocline for cjsh

This repository mirrors [the Isocline directory in cjsh](https://github.com/cjshell/cjsh/tree/master/cjsh-isocline).
Each stable cjsh release updates the mirror. All development happens in [cjshell/cjsh](https://github.com/cjshell/cjsh).

[![Build and test](https://github.com/cjshell/isocline/actions/workflows/ci.yml/badge.svg)](https://github.com/cjshell/isocline/actions/workflows/ci.yml)
[Releases](https://github.com/cjshell/isocline/releases) · [C API](cjsh-isocline/src/isocline.h) · [Example](test/example.c)

Isocline adds interactive line editing to C programs. This fork powers [CJ's Shell](https://github.com/cjshell/cjsh).
It supports multiline input, fuzzy completion, syntax highlighting, persistent history, and configurable key bindings.

## Use the single header

Download [isocline.h](https://github.com/cjshell/isocline/releases/latest/download/isocline.h) from a release.
Define `ISOCLINE_IMPLEMENTATION` in one C file before any system headers.
Include `isocline.h` normally in all other files.

```c
#define ISOCLINE_IMPLEMENTATION
#include "isocline.h"
#include <stdio.h>

int main(void) {
    ic_readline_result_t line = ic_readline_with_status("demo> ", NULL, NULL);
    if (line.input != NULL) {
        if (line.disposition == IC_READLINE_DISPOSITION_SUBMIT) {
            puts(line.input);
        }
        ic_free(line.input);
    }
    return line.disposition == IC_READLINE_DISPOSITION_ERROR;
}
```

Save the example as `demo.c` next to the header. On macOS or Linux, run these commands.

```sh
cc -std=c11 -pthread demo.c -o demo
./demo
```

For a C++ program, compile the implementation as C. Link that object into your program.

## Link the static library

Clone this repository in your project as `isocline`. Select a release tag to pin the API.
Add these lines after you define your application target.

```cmake
add_subdirectory(isocline EXCLUDE_FROM_ALL)
target_link_libraries(my_app PRIVATE isocline::isocline)
```

Include `<isocline.h>` in your source. Omit `ISOCLINE_IMPLEMENTATION` when you link the library.

## Build and test

Use a C11 compiler, CMake 3.16 or later, and Python 3.9 or later for header generation.
The [example](test/example.c) shows completion and highlighting callbacks.

```sh
git clone https://github.com/cjshell/isocline.git
cd isocline
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
(cd build && ctest -j 2 --output-on-failure)
./build/test/isocline_example
```

The tests run the same input through the static library and an isolated copy of the header.
Run `python3 tools/amalgamate.py --check` to check that the header matches the sources.

## Release and contribution policy

Each stable release from `v2.0.3` onward uses the corresponding cjsh tag.
The number identifies the cjsh release. Review the public header for API changes before you upgrade.
The `main` branch can contain newer development code.

- [Report issues](https://github.com/cjshell/cjsh/issues) in cjsh.
- [Submit changes and regression tests](https://github.com/cjshell/cjsh/blob/master/CONTRIBUTING.md) in cjsh.
- Read [CJSH_COMMIT](CJSH_COMMIT) for the exact source commit of the mirrored directory.

Maintainers can [publish or retry a release](https://github.com/cjshell/isocline/actions/workflows/publish.yml) with a published stable cjsh tag.
The workflow checks the source tree, regenerates the header, and tests both formats on Linux and macOS.
It publishes the header, checksums, and license notices alongside the source archives.
It preserves existing tags and keeps newer development code on `main` when it publishes an older tag.

## Credits and license

Daan Leijen created [Isocline](https://github.com/daanx/isocline).
Caden Finley and contributors maintain this fork for The CJShell Project.
See the [MIT license](LICENSE) and [third-party notices](THIRD_PARTY_NOTICES).

---
template: home.html
title: Overview
hide:
  - toc
---

## Quick integration

=== "Single header"

    Download [`isocline.h`](https://github.com/cjshell/isocline/releases/latest/download/isocline.h) from the latest release. Define `ISOCLINE_IMPLEMENTATION` in one C11 file before any system headers.

    ```c
    #define ISOCLINE_IMPLEMENTATION
    #include "isocline.h"
    #include <stdio.h>

    int main(void) {
        ic_readline_result_t line = ic_readline_with_status("app", NULL, NULL);
        if (line.input != NULL) {
            if (line.disposition == IC_READLINE_DISPOSITION_SUBMIT) {
                puts(line.input);
            }
            ic_free(line.input);
        }
        return line.disposition == IC_READLINE_DISPOSITION_ERROR;
    }
    ```

    ```sh
    cc -std=c11 -pthread app.c -o app
    ```

=== "CMake FetchContent"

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

=== "find_package"

    ```cmake
    find_package(isocline REQUIRED CONFIG)
    target_link_libraries(my_app PRIVATE isocline::isocline)
    ```

=== "pkg-config"

    ```sh
    cc -std=c11 app.c $(pkg-config --cflags --libs isocline) -o app
    ```

See the [integration guide](how-to/integration.md) for shared libraries, C++ consumers, and build options.

## Start here

- [Integration](how-to/integration.md) — Use the single header, CMake, or `pkg-config` in C and C++ projects.
- [Quick start](how-to/quick-start.md) — Build a REPL with completions, syntax highlighting, and history.
- [Completions and hints](guides/completions.md) — Add fuzzy completion menus, inline hints, and deferred callbacks.
- [Highlighting and BBCode](guides/highlighting-and-bbcode.md) — Style user input, braces, and terminal output.
- [Multiline and history](guides/multiline-and-history.md) — Configure continuation lines, scrollbars, and metadata-backed history.
- [Key bindings and menus](guides/keybindings-and-menus.md) — Enable Vi mode, custom searchable menus, and the command palette.
- [C API reference](reference/api.md) — Browse every public function, struct, enum, and callback from `isocline.h`.

## Why Isocline?

Isocline gives C and C++ programs a modern terminal line editor without external runtime dependencies beyond POSIX threads.
This fork powers [CJ's Shell](https://github.com/cjshell/cjsh) and adds multiline viewports, scrollbars, Vi mode, custom searchable menus, a command palette, abbreviations, mouse support, and metadata-backed history.

| Capability | Details |
| --- | --- |
| Language and footprint | Pure C11 with C++ headers, zero third-party dependencies |
| Distributions | Single-file `isocline.h`, static library, and shared library |
| Editing | Multiline input, indentation, line numbers, word wrap, undo/redo, bracketed paste |
| Discovery | Fuzzy completion menus, inline hints, spell correction, command palette, `Ctrl+R` history search |
| Styling | Syntax highlighting callbacks, brace matching, BBCode markup, 24-bit RGB and ANSI fallback |
| Extensibility | Custom key bindings, Emacs/Vi profiles, runoff key handler, custom menus, async event callbacks |

## Release policy

Each stable release of `cjshell/isocline` matches the corresponding `cjshell/cjsh` release tag.
The `main` branch mirrors editor changes from [cjshell/cjsh](https://github.com/cjshell/cjsh) after the standalone tests pass.
The published API reference describes the latest stable release.

# Examples

The repository includes seven runnable example programs under `examples/`.
Each example compiles with strict warnings (`-Wall -Wextra -Wpedantic -Werror`) against `isocline::isocline`.

## Build the examples

```sh
cmake --preset release
cmake --build --preset release --parallel 2
```

Built executables appear under `build/release/examples/`.

## Included programs

| Executable | Source file | Demonstrates |
| --- | --- | --- |
| `isocline_example_basic` | `examples/basic.c` | Minimal REPL with `ic_readline_with_status()` and disposition handling |
| `isocline_example_completion_highlight` | `examples/completion_highlight.c` | Word completion, filename fallback, help descriptions, syntax highlighting, and brace matching |
| `isocline_example_multiline_repl` | `examples/multiline_repl.c` | Continuation callback, line numbers, scrollbars, inline right prompt, and status messages |
| `isocline_example_menus_and_palette` | `examples/menus_and_palette.c` | Custom searchable menu (`ic_show_menu_ex`), command palette entries, runoff key handler, abbreviations, and Vi toggle |
| `isocline_example_history_metadata` | `examples/history_metadata.c` | Persistent history, metadata records, directory scoping, visitor traversal, and sort order |
| `isocline_example_styling_bbcode` | `examples/styling_bbcode.c` | BBCode markup, custom styles, `ic_escape_bbcode()`, and low-level `ic_term_*` RGB output |
| `isocline_example_cpp_repl` | `examples/cpp_repl.cpp` | C++17 consumer with an RAII `ic_free` deleter linking `isocline::isocline` |

## Run an example

```sh
./build/release/examples/isocline_example_completion_highlight
./build/release/examples/isocline_example_menus_and_palette
./build/release/examples/isocline_example_styling_bbcode
```

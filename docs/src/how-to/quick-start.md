# Quick start

This walkthrough builds an interactive C11 REPL that reads structured input, remembers history, completes words, and highlights keywords.

## 1. Read lines with structured status

Prefer `ic_readline_with_status()` over `ic_readline()`.
It returns a structured `ic_readline_result_t` with the input text, disposition, cursor offset, and TTY state.

```c
#include <isocline.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    ic_set_history(NULL, 200);

    for (;;) {
        ic_readline_result_t line = ic_readline_with_status("repl", NULL, NULL);
        if (line.disposition == IC_READLINE_DISPOSITION_SUBMIT && line.input != NULL) {
            if (strcmp(line.input, "exit") == 0) {
                ic_free(line.input);
                return 0;
            }
            puts(line.input);
        }
        if (line.input != NULL) {
            ic_free(line.input);
        }
        if (line.disposition == IC_READLINE_DISPOSITION_EOF) {
            return 0;
        }
        if (line.disposition != IC_READLINE_DISPOSITION_SUBMIT &&
            line.disposition != IC_READLINE_DISPOSITION_INTERRUPT) {
            return 1;
        }
    }
}
```

Always release a non-NULL `line.input` with `ic_free()`.
When stdin is a pipe or dumb terminal, Isocline falls back to plain line reading and sets `line.tty_active` to `false`.

## 2. Add word completion

Register a default completer with `ic_set_default_completer()`.
Use `ic_complete_word()` so Isocline handles token boundaries automatically.

```c
static void complete_commands(ic_completion_env_t* env, const char* prefix) {
    const char* words[] = {"connect", "status", "query", "help", "exit", NULL};
    ic_add_completions(env, prefix, words);
}

static void completer(ic_completion_env_t* env, const char* prefix) {
    ic_complete_word(env, prefix, &complete_commands, &ic_char_is_idletter);
}
```

Attach the callback during startup:

```c
ic_set_default_completer(&completer, NULL);
```

## 3. Add syntax highlighting

Register a highlighter with `ic_set_default_highlighter()` and define styles with `ic_style_def()`.

```c
static void highlighter(ic_highlight_env_t* env, const char* input, void* arg) {
    (void)arg;
    const char* keywords[] = {"connect", "status", "query", "help", "exit", NULL};
    long len = (long)strlen(input);
    for (long pos = 0; pos < len;) {
        long match = ic_match_any_token(input, pos, &ic_char_is_idletter, keywords);
        if (match > 0) {
            ic_highlight(env, pos, match, "keyword");
            pos += match;
            continue;
        }
        long next = ic_next_char(input, pos);
        if (next <= pos) {
            break;
        }
        pos = next;
    }
}
```

Enable styling before the loop:

```c
ic_style_def("keyword", "bold ansi-cyan");
ic_set_default_highlighter(&highlighter, NULL);
```

## 4. Build and run

See the full runnable examples in [`examples/`](../reference/examples.md), including `examples/basic.c`, `examples/completion_highlight.c`, and `examples/cpp_repl.cpp`.

```sh
cmake --preset release
cmake --build --preset release --parallel 2
./build/release/examples/isocline_example_completion_highlight
```

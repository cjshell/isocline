# Completions and hints

Isocline provides word completion, quoted-token completion, filename completion, inline hints, passive auto-menus, spell correction, and deferred polling for slow completion providers.

## Word and quoted-word completers

Register a default completer with [`ic_set_default_completer()`](../reference/api.md#ic_set_default_completer) or pass a per-call completer to [`ic_readline_ex()`](../reference/api.md#ic_readline_ex).

Use [`ic_complete_word()`](../reference/api.md#ic_complete_word) or [`ic_complete_qword()`](../reference/api.md#ic_complete_qword) inside your callback so Isocline extracts the active token and handles quotes and escapes automatically.

```c
static void complete_subcommands(ic_completion_env_t* env, const char* prefix) {
    const char* items[] = {"build", "check", "install", "test", NULL};
    for (size_t i = 0; items[i] != NULL; ++i) {
        if (ic_starts_with(items[i], prefix)) {
            if (!ic_add_completion_ex(env, items[i], NULL, "subcommand")) {
                return;
            }
        }
    }
}

static void my_completer(ic_completion_env_t* env, const char* prefix) {
    ic_complete_word(env, prefix, &complete_subcommands, &ic_char_is_idletter);
}
```

Stop adding candidates as soon as [`ic_add_completion()`](../reference/api.md#ic_add_completion), [`ic_add_completion_ex()`](../reference/api.md#ic_add_completion_ex), or [`ic_stop_completing()`](../reference/api.md#ic_stop_completing) signals the candidate limit.

## Filename completion

Call [`ic_complete_filename()`](../reference/api.md#ic_complete_filename) directly from your top-level completer.
Do not wrap it inside `ic_complete_word()` or `ic_complete_qword()`, because it already parses quotes and escapes.

```c
static void path_completer(ic_completion_env_t* env, const char* prefix) {
    ic_complete_filename(env, prefix, '/', ".", ".c;.h;.cmake");
}
```

Pass `NULL` for `roots` to use `"."`, and `NULL` for `extensions` to match any file extension.

## Inline hints and passive auto-menu

- [`ic_enable_hint()`](../reference/api.md#ic_enable_hint) shows a single-match ghost suggestion inline. Adjust timing with [`ic_set_hint_delay()`](../reference/api.md#ic_set_hint_delay).
- [`ic_enable_completion_auto_menu()`](../reference/api.md#ic_enable_completion_auto_menu) shows a passive completion menu while typing without forcing acceptance on Enter.
- [`ic_enable_completion_preview()`](../reference/api.md#ic_enable_completion_preview) previews the highlighted candidate directly inside the buffer. Limit preview height with [`ic_set_completion_preview_lines()`](../reference/api.md#ic_set_completion_preview_lines).
- [`ic_enable_spell_correct()`](../reference/api.md#ic_enable_spell_correct) and [`ic_enable_spell_correct_on_enter()`](../reference/api.md#ic_enable_spell_correct_on_enter) suggest the nearest candidate when no prefix matches.

Check [`ic_completion_is_hint()`](../reference/api.md#ic_completion_is_hint) inside your completer. Skip slow disk scans or subprocesses while `ic_completion_is_hint(env)` returns `true`.

## Deferred completion polling

When explicit Tab completion needs background work, check [`ic_completion_can_defer()`](../reference/api.md#ic_completion_can_defer) and register a non-blocking poll callback with [`ic_set_completion_poll()`](../reference/api.md#ic_set_completion_poll).
The editor invokes the poll callback until it returns `true` or cancels the request with `cancel == true`. Always free the callback argument in both completion and cancellation paths.

## Primitive completions

For full control over byte replacement around the cursor, call [`ic_add_completion_prim()`](../reference/api.md#ic_add_completion_prim) or [`ic_add_completion_prim_with_source()`](../reference/api.md#ic_add_completion_prim_with_source) together with [`ic_completion_input()`](../reference/api.md#ic_completion_input).

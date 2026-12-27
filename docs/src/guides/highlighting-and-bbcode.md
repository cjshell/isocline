# Highlighting and BBCode

Isocline styles live editor input through a highlighter callback and renders formatted terminal output through BBCode markup.

## Syntax highlighting callback

Register a highlighter with [`ic_set_default_highlighter()`](../reference/api.md#ic_set_default_highlighter).
Inside the callback, mark byte ranges with [`ic_highlight()`](../reference/api.md#ic_highlight).

```c
static void highlight(ic_highlight_env_t* env, const char* input, void* arg) {
    (void)arg;
    if (ic_starts_with(input, "help")) {
        ic_highlight(env, 0, 4, "keyword");
    }
}
```

### Visible-range optimization and brace matching

- For large multiline buffers, call [`ic_highlight_is_visible()`](../reference/api.md#ic_highlight_is_visible) to skip styling tokens outside the active viewport.
- Enable delimiter matching with [`ic_enable_brace_matching()`](../reference/api.md#ic_enable_brace_matching) and automatic pair insertion with [`ic_enable_brace_insertion()`](../reference/api.md#ic_enable_brace_insertion).
- Call [`ic_highlight_brace_skip()`](../reference/api.md#ic_highlight_brace_skip) on delimiter characters inside string literals or comments so they do not trigger false brace mismatches.
- Configure highlighting inside completion and history menus with [`ic_set_menu_highlight_mode()`](../reference/api.md#ic_set_menu_highlight_mode).

## BBCode markup and styles

Use [`ic_print()`](../reference/api.md#ic_print), [`ic_println()`](../reference/api.md#ic_println), [`ic_printf()`](../reference/api.md#ic_printf), and [`ic_vprintf()`](../reference/api.md#ic_vprintf) to write styled text.
Unclosed tags close automatically at the end of each call.

```c
ic_style_def("accent", "bold #314fff");
ic_style_def("badge", "bold #ffffff on #314fff");
ic_println("[badge] NOTE [/] Styled with [accent]BBCode[/].");
```

Supported tag attributes include:

- Foreground colors: `#RRGGBB`, `#RGB`, standard HTML color names (`red`, `teal`), or ANSI palette names (`ansi-red`, `ansi-cyan`, `ansi-default`)
- Background colors: `on <color>` or `bgcolor=<color>`
- Decorations: `bold` (`b`), `italic` (`i`), `underline` (`u`), `reverse` (`r`), plus `=on` or `=off` overrides
- Reusable named styles registered with [`ic_style_def()`](../reference/api.md#ic_style_def)

Isocline downsamples 24-bit RGB colors automatically when the terminal reports fewer color bits.

## Escaping untrusted text

Never pass arbitrary user or file text straight into `ic_print()` or `ic_printf()`.
Escape it first with [`ic_escape_bbcode()`](../reference/api.md#ic_escape_bbcode), which escapes `[` and `\` and replaces control bytes with spaces.

```c
char* safe = ic_escape_bbcode(untrusted_text);
if (safe != NULL) {
    ic_printf("[ansi-green]%s[/]\n", safe);
    ic_free(safe);
}
```

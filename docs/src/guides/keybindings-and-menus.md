# Key bindings and menus

Isocline supports customizable Emacs and Vi key profiles, modal Vi editing, runoff key handlers, searchable custom menus, a built-in command palette, and abbreviations.

## Key profiles and custom bindings

Switch profiles with [`ic_set_key_binding_profile()`](../reference/api.md#ic_set_key_binding_profile) (`"emacs"` or `"vim"`).
List all available profiles with [`ic_list_key_binding_profiles()`](../reference/api.md#ic_list_key_binding_profiles).

Bind keys either by code or by human-readable spec strings:

```c
ic_bind_key(IC_KEY_F3, IC_KEY_ACTION_RUNOFF);
ic_bind_key_named("alt+x", "command_palette");
```

Inspect or clear bindings with [`ic_get_key_binding()`](../reference/api.md#ic_get_key_binding), [`ic_list_key_bindings()`](../reference/api.md#ic_list_key_bindings), [`ic_clear_key_binding()`](../reference/api.md#ic_clear_key_binding), and [`ic_reset_key_bindings()`](../reference/api.md#ic_reset_key_bindings).
See [Key codes and actions](../reference/keycodes.md) for the complete list of constants.

## Modal Vi mode

Enable opt-in modal Vi editing with [`ic_enable_vi_mode()`](../reference/api.md#ic_enable_vi_mode).
Query the active Insert or Normal submode during a callback with [`ic_get_vi_mode()`](../reference/api.md#ic_get_vi_mode).

## Runoff keys and custom searchable menus

Bind any custom key to `IC_KEY_ACTION_RUNOFF` and register a handler with [`ic_set_unhandled_key_handler()`](../reference/api.md#ic_set_unhandled_key_handler).
Inside the handler, you can inspect and update the active editor buffer using [`ic_get_buffer()`](../reference/api.md#ic_get_buffer), [`ic_set_buffer()`](../reference/api.md#ic_set_buffer), [`ic_get_cursor_pos()`](../reference/api.md#ic_get_cursor_pos), [`ic_set_cursor_pos()`](../reference/api.md#ic_set_cursor_pos), [`ic_execute_key_action()`](../reference/api.md#ic_execute_key_action), and [`ic_request_submit()`](../reference/api.md#ic_request_submit).

Display a fuzzy-searchable modal selection menu with [`ic_show_menu_ex()`](../reference/api.md#ic_show_menu_ex):

```c
static bool on_runoff(ic_keycode_t key, void* arg) {
    (void)arg;
    if (key != IC_KEY_F3) {
        return false;
    }
    const ic_menu_item_t items[] = {
        {"status", "Inspect state", "info"},
        {"reset", "Reset session", "clear"},
    };
    size_t index = 0;
    ic_menu_accept_t accept = IC_MENU_ACCEPT_NONE;
    if (ic_show_menu_ex("action: ", items, 2, &index, &accept)) {
        ic_set_buffer(items[index].label);
        if (accept == IC_MENU_ACCEPT_SUBMIT) {
            ic_request_submit();
        }
    }
    return true;
}
```

## Command palette and abbreviations

- Register application-specific command palette items with [`ic_set_command_palette_entries()`](../reference/api.md#ic_set_command_palette_entries) and handle selections with [`ic_set_command_palette_entry_handler()`](../reference/api.md#ic_set_command_palette_entry_handler).
- Register fish-style abbreviations with [`ic_add_abbreviation()`](../reference/api.md#ic_add_abbreviation). They expand when followed by space, newline, or line submission.
- Configure mouse capture behavior with [`ic_set_mouse_clicking_mode()`](../reference/api.md#ic_set_mouse_clicking_mode) (`IC_MOUSE_CLICKING_DISABLED`, `IC_MOUSE_CLICKING_SIMPLE`, `IC_MOUSE_CLICKING_SMART`, or `IC_MOUSE_CLICKING_MENU_ONLY`).

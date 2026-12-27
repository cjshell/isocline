# Multiline and history

Isocline manages multiline buffers, continuation checks, line numbers, viewports, scrollbars, and file-backed history with metadata.

## Multiline editing

Isocline enables multiline editing by default. Configure it with these APIs:

- [`ic_set_check_for_continuation_or_return_callback()`](../reference/api.md#ic_set_check_for_continuation_or_return_callback) decides whether pressing Enter submits the buffer or inserts a newline.
- [`ic_set_prompt_marker()`](../reference/api.md#ic_set_prompt_marker) sets the primary and continuation prompt markers.
- [`ic_enable_multiline_indent()`](../reference/api.md#ic_enable_multiline_indent) aligns continuation lines automatically.
- [`ic_enable_line_numbers()`](../reference/api.md#ic_enable_line_numbers) and [`ic_enable_relative_line_numbers()`](../reference/api.md#ic_enable_relative_line_numbers) display a gutter next to multiline rows.
- [`ic_set_multiline_max_line_count()`](../reference/api.md#ic_set_multiline_max_line_count), [`ic_set_multiline_bottom_line_count()`](../reference/api.md#ic_set_multiline_bottom_line_count), and [`ic_enable_scrollbars()`](../reference/api.md#ic_enable_scrollbars) bound the viewport height and add a scrollbar when input overflows.
- [`ic_enable_word_wrap()`](../reference/api.md#ic_enable_word_wrap) and [`ic_set_line_wrap_marker()`](../reference/api.md#ic_set_line_wrap_marker) control soft wrapping.

### Inline right prompts and status lines

Pass `inline_right_text` to [`ic_readline_with_status()`](../reference/api.md#ic_readline_with_status) to render right-aligned text on the prompt row.
Call [`ic_enable_inline_right_prompt_cursor_follow()`](../reference/api.md#ic_enable_inline_right_prompt_cursor_follow) to track the active cursor row in multiline mode.

Use [`ic_set_status_message_callback()`](../reference/api.md#ic_set_status_message_callback) to display live diagnostics beneath the input buffer.
For expensive status computations, configure [`ic_set_status_message_debounce()`](../reference/api.md#ic_set_status_message_debounce) and [`ic_schedule_status_message_refresh()`](../reference/api.md#ic_schedule_status_message_refresh).

## Persistent and shared history

Call [`ic_set_history()`](../reference/api.md#ic_set_history) with a file path and maximum entry count.
Pass a file path when using `Ctrl+R` fuzzy history search, directory scoping, or [`ic_history_visit_entries()`](../reference/api.md#ic_history_visit_entries).
Pass `NULL` to disable history persistence.
When multiple processes share one history file, use [`ic_set_shared_history()`](../reference/api.md#ic_set_shared_history) so concurrent writers coordinate under file locking.

```c
ic_set_history_file_limit(2000);
ic_set_shared_history("/tmp/myapp_history", 500);
```

### Metadata, directory scoping, and traversal

Disable automatic submission recording with [`ic_enable_history_auto_add()`](../reference/api.md#ic_enable_history_auto_add) if you want to record commands after execution with exit codes or working directories.

```c
const ic_history_metadata_t metadata[] = {
    {"cwd", "/workspace/app"},
    {"code", "0"},
    {"timestamp", "0"},
    {"frequency", "0"},
};
ic_history_add_with_metadata("make test", metadata, 4);
```

- Traverse cached history entries without re-reading the file using [`ic_history_visit_entries()`](../reference/api.md#ic_history_visit_entries).
- Scope interactive recall to a directory tree with [`ic_set_history_directory()`](../reference/api.md#ic_set_history_directory), [`ic_enable_history_directory()`](../reference/api.md#ic_enable_history_directory), [`ic_enable_history_directory_subdirs()`](../reference/api.md#ic_enable_history_directory_subdirs), and [`ic_enable_history_directory_parents()`](../reference/api.md#ic_enable_history_directory_parents).
- Control `Ctrl+R` fuzzy search ordering with [`ic_set_history_search_sort()`](../reference/api.md#ic_set_history_search_sort) and case sensitivity with [`ic_enable_history_fuzzy_case_sensitive()`](../reference/api.md#ic_enable_history_fuzzy_case_sensitive).
- Decode persisted lines directly with [`ic_history_decode_entry()`](../reference/api.md#ic_history_decode_entry).

/*
  editline_prompt.c

  This file is part of isocline

  MIT License

  Copyright (c) 2026 Caden Finley
  Copyright (c) 2021 Daan Leijen
  Largely modified for CJ's Shell

  Permission is hereby granted, free of charge, to any person obtaining a copy
  of this software and associated documentation files (the "Software"), to deal
  in the Software without restriction, including without limitation the rights
  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
  copies of the Software, and to permit persons to whom the Software is
  furnished to do so, subject to the following conditions:

  The above copyright notice and this permission notice shall be included in all
  copies or substantial portions of the Software.

  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
  SOFTWARE.
*/

/* Prompt, line number, and extra block rendering.
   This file is included in editline.c. */

static bool edit_prompt_above_input(ic_env_t* env, const editor_t* eb) {
    return !edit_prefix_fits(env, eb->termw, edit_primary_prompt_width(env, eb));
}

static void edit_append_primary_prompt(ic_env_t* env, const editor_t* eb, stringbuf_t* text) {
    bbcode_append(env->bbcode, eb->prompt_text, text, NULL);
    bbcode_append(env->bbcode, env->prompt_marker, text, NULL);
}

// A double-width character can leave a cell empty when an inline prompt reflows.
static ssize_t edit_prompt_reflow_padding(ic_env_t* env, const editor_t* eb, ssize_t promptw,
                                          ssize_t columns) {
    if (promptw <= columns || eb->replace_prompt_line_with_number) {
        return 0;
    }
    stringbuf_t* text = sbuf_new(env->mem);
    if (text == NULL) {
        return 0;
    }
    edit_append_primary_prompt(env, eb, text);
    rowcol_t end = {0};
    (void)sbuf_get_rc_at_pos(text, columns, 0, 0, 0, sbuf_len(text), &end);
    sbuf_free(text);
    const ssize_t padding = end.row * columns + end.col - promptw;
    return (padding > 0 ? padding : 0);
}

// Measure the text that the terminal wraps, including explicit prompt lines and the marker.
static ssize_t edit_prompt_prefix_rows(ic_env_t* env, const editor_t* eb, bool above_input) {
    if (eb->prompt_prefix_text == NULL && !above_input) {
        return 0;
    }
    stringbuf_t* text = sbuf_new(env->mem);
    if (text == NULL) {
        return 0;
    }
    bbcode_append(env->bbcode, eb->prompt_prefix_text, text, NULL);
    if (above_input) {
        edit_append_primary_prompt(env, eb, text);
        (void)sbuf_append(text, "\n");
    }
    // The final newline starts the first input row.
    const ssize_t rows = sbuf_for_each_row(text, eb->termw, 0, 0, 0, NULL, NULL, NULL) - 1;
    sbuf_free(text);
    return rows;
}

static void edit_print_primary_prompt(ic_env_t* env, const editor_t* eb) {
    bbcode_style_open(env->bbcode, "ic-prompt");
    bbcode_print(env->bbcode, eb->prompt_text);
    bbcode_print(env->bbcode, env->prompt_marker);
    bbcode_style_close(env->bbcode);
}

static void redraw_prompt_prefix_lines(ic_env_t* env, editor_t* eb) {
    const bool above_input = edit_prompt_above_input(env, eb);
    eb->prompt_prefix_lines = edit_prompt_prefix_rows(env, eb, above_input);
    if (eb->prompt_prefix_text == NULL && !above_input) {
        return;
    }
    term_start_of_line(env->term);
    ic_term_mark_prompt_start(env, false);
    bbcode_print(env->bbcode, eb->prompt_prefix_text);
    if (above_input) {
        edit_print_primary_prompt(env, eb);
        term_writeln(env->term, "");
    }
    ic_term_mark_input_start(env);
}

// Keep the reflowed prefix in place. Its first rows may already be in scrollback.
static void edit_reflow_prompt(ic_env_t* env, editor_t* eb, bool was_above_input,
                               ssize_t prompt_cells, ssize_t cursor_row) {
    const bool above_input = edit_prompt_above_input(env, eb);
    eb->prompt_prefix_lines = edit_prompt_prefix_rows(env, eb, above_input);
    if (!was_above_input && !above_input && eb->prompt_prefix_text == NULL) {
        return;
    }

    if (eb->view_first_row > 0) {
        cursor_row = edit_view_cursor_row(eb);
    }
    eb->cur_row = eb->view_first_row;
    term_start_of_line(env->term);
    if (was_above_input || !above_input) {
        // A prompt that now fits inline occupies one row at the new width.
        term_up(env->term, cursor_row + (was_above_input && !above_input ? 1 : 0));
        return;
    }

    if (eb->view_first_row > 0 || eb->replace_prompt_line_with_number || prompt_cells == 0) {
        // The previous viewport did not contain the primary prompt.
        term_up(env->term, cursor_row);
        term_clear_line(env->term);
        ic_term_mark_prompt_start(env, false);
        edit_print_primary_prompt(env, eb);
    } else {
        // Remove only the input that followed the last character of the inline prompt.
        const ssize_t last = prompt_cells - 1;
        const ssize_t used = last % eb->termw + 1;
        const ssize_t rows_below = cursor_row - last / eb->termw;
        if (rows_below > 0) {
            term_up(env->term, rows_below - 1);
            if (used == eb->termw) {
                // The terminal already moved the input to its own row.
                ic_term_mark_input_start(env);
                return;
            }
            // Clear any input left at the top if the prompt scrolled beyond the screen.
            term_clear_line(env->term);
            term_up(env->term, 1);
        }
        if (used < eb->termw) {
            term_right(env->term, used);
            term_clear_to_end_of_line(env->term);
        }
    }
    term_writeln(env->term, "");
    ic_term_mark_input_start(env);
}

static void edit_set_prompt(ic_env_t* env, editor_t* eb, const char* prompt) {
    const char* newline = strrchr(prompt, '\n');
    mem_free(env->mem, eb->prompt_prefix_text);
    mem_free(env->mem, (void*)eb->prompt_text);
    eb->prompt_prefix_text =
        (newline == NULL ? NULL : mem_strndup(env->mem, prompt, newline - prompt + 1));
    eb->prompt_text = mem_strdup(env->mem, newline == NULL ? prompt : newline + 1);
    eb->prompt_begins_with_newline = (prompt[0] == '\n');
    redraw_prompt_prefix_lines(env, eb);
    eb->replace_prompt_line_with_number = prompt_line_should_use_line_numbers(env, eb);
}

static void format_line_number_prompt(char* buffer, size_t buffer_size, ssize_t row,
                                      ssize_t cursor_row, bool relative) {
    if (buffer == NULL || buffer_size == 0) {
        return;
    }
    ssize_t number = row + 1;
    if (relative && cursor_row >= 0 && row != cursor_row) {
        number = (row > cursor_row ? row - cursor_row : cursor_row - row);
    }
    (void)snprintf(buffer, buffer_size, "%zd| ", number);
}

static void edit_write_prompt(ic_env_t* env, editor_t* eb, ssize_t row, ssize_t startw,
                              ssize_t cursor_row, ssize_t logical_line, ssize_t cursor_logical_line,
                              bool is_continuation_row) {
    const bool primary = (row == 0 && !eb->replace_prompt_line_with_number);
    if (primary && startw == 0 && edit_prompt_above_input(env, eb)) {
        return;
    }
    ic_term_mark_prompt_start(env, row > 0 || is_continuation_row);
    if (primary) {
        edit_print_primary_prompt(env, eb);
    } else if (line_numbers_enabled(env)) {
        char number[32];
        format_line_number_prompt(number, sizeof(number), logical_line, cursor_logical_line,
                                  env->relative_line_numbers);
        const ssize_t width = ic_strlen(number);
        if (is_continuation_row || width > startw) {
            term_write_repeat(env->term, " ", startw);
        } else {
            const bool highlight = (cursor_row >= 0 && env->highlight_current_line_number &&
                                    logical_line == cursor_logical_line);
            bbcode_style_open(env->bbcode, highlight ? "ic-linenumber-current" : "ic-linenumbers");
            term_write_repeat(env->term, " ", startw - width);
            bbcode_print(env->bbcode, number);
            bbcode_style_close(env->bbcode);
        }
    } else {
        const ssize_t width = bbcode_column_width(env->bbcode, env->cprompt_marker);
        bbcode_style_open(env->bbcode, "ic-prompt");
        if (width <= startw) {
            term_write_repeat(env->term, " ", startw - width);
            bbcode_print(env->bbcode, env->cprompt_marker);
        } else {
            term_write_repeat(env->term, " ", startw);
        }
        bbcode_style_close(env->bbcode);
    }
    ic_term_mark_input_start(env);
}

static void edit_write_initial_prompt(ic_env_t* env, editor_t* eb) {
    ssize_t promptw, cpromptw;
    edit_get_prompt_width(env, eb, false, &promptw, &cpromptw);
    edit_write_prompt(env, eb, 0, promptw, 0, 0, 0, false);
}

static ssize_t edit_decode_codepoint(const char* text, ssize_t len, ssize_t offset,
                                     unicode_t* code_out) {
    if (text == NULL || len <= 0 || offset >= len) {
        return 0;
    }
    ssize_t char_len = 0;
    unicode_t code = unicode_from_qutf8((const uint8_t*)text + offset, len - offset, &char_len);
    if (char_len <= 0 || offset + char_len > len) {
        char_len = 1;
        code = (uint8_t)text[offset];
    }
    if (code_out != NULL) {
        *code_out = code;
    }
    return char_len;
}

static void edit_write_row_text(ic_env_t* env, const char* text, ssize_t len, const attr_t* attrs,
                                bool in_extra) {
    if (env == NULL || text == NULL || len <= 0) {
        return;
    }

    // Step by whole characters: UTF-8 text also contains bytes 0x80..0x9f.
    ssize_t extra_columns = 0;
    for (ssize_t i = 0; i < len;) {
        ssize_t width = 0;
        const ssize_t unit = str_caret_unit(text + i, &width);
        extra_columns += (unit > 0 ? width - unit : 0);
        const ssize_t step = (unit > 0 ? unit : str_next_ofs(text, len, i, NULL));
        i += (step > 0 ? step : 1);
    }
    if (extra_columns > 0) {
        // Write each control character as its glyph, with the character's attribute.
        const ssize_t shown_len = len + extra_columns;
        // One more byte for a terminator: the terminal writer may read it.
        char* shown = mem_malloc_tp_n(env->mem, char, shown_len + 1);
        attr_t* shown_attrs = (attrs == NULL ? NULL : mem_malloc_tp_n(env->mem, attr_t, shown_len));
        const bool allocated = (shown != NULL && (attrs == NULL || shown_attrs != NULL));
        ssize_t n = 0;
        for (ssize_t i = 0; i < len;) {
            char glyph[8];
            const ssize_t glyph_len = str_caret_glyph(text + i, glyph);
            ssize_t step =
                (glyph_len > 0 ? str_caret_unit(text + i, NULL) : str_next_ofs(text, len, i, NULL));
            step = (step > 0 ? step : 1);
            const char* out = (glyph_len > 0 ? glyph : text + i);
            const ssize_t out_len = (glyph_len > 0 ? glyph_len : step);
            if (!allocated) {
                // Keep the columns that the cursor model expects even without memory.
                for (ssize_t k = 0; glyph_len > 0 && k < glyph_len; k++) {
                    term_write_n(env->term, "?", 1);
                }
                if (glyph_len == 0) {
                    term_write_n(env->term, out, out_len);
                }
            } else {
                for (ssize_t k = 0; k < out_len; k++) {
                    if (shown_attrs != NULL) {
                        shown_attrs[n] = attrs[i];
                    }
                    shown[n++] = out[k];
                }
            }
            i += step;
        }
        if (allocated) {
            shown[n] = '\0';
            edit_write_row_text(env, shown, n, shown_attrs, in_extra);
        }
        mem_free(env->mem, shown_attrs);
        mem_free(env->mem, shown);
        return;
    }

    if (!env->show_whitespace_characters || in_extra) {
        if (attrs == NULL) {
            term_write_n(env->term, text, len);
        } else {
            term_write_formatted_n(env->term, text, attrs, len);
        }
        return;
    }

    const char* marker = ic_env_get_whitespace_marker(env);
    ssize_t marker_len = ic_strlen(marker);
    if (marker_len <= 0) {
        marker = " ";
        marker_len = 1;
    }

    const attr_t whitespace_attr = bbcode_style(env->bbcode, "ic-whitespace-char");
    const bool has_whitespace_style = !attr_is_none(whitespace_attr);
    const attr_t hint_attr = bbcode_style(env->bbcode, "ic-hint");

    if (attrs == NULL) {
        attr_t default_attr = attr_none();
        bool whitespace_active = false;
        if (has_whitespace_style) {
            term_start_raw(env->term);
            default_attr = term_get_attr(env->term);
        }
        ssize_t offset = 0;
        while (offset < len) {
            unicode_t code = 0;
            ssize_t char_len = edit_decode_codepoint(text, len, offset, &code);
            if (char_len <= 0) {
                break;
            }

            if (code == ' ') {
                if (has_whitespace_style && !whitespace_active) {
                    term_set_attr(env->term, attr_update_with(default_attr, whitespace_attr));
                    whitespace_active = true;
                }
                term_write_n(env->term, marker, marker_len);
            } else {
                if (has_whitespace_style && whitespace_active) {
                    term_set_attr(env->term, default_attr);
                    whitespace_active = false;
                }
                term_write_n(env->term, text + offset, char_len);
            }
            offset += char_len;
        }
        if (has_whitespace_style) {
            term_set_attr(env->term, default_attr);
        }
        return;
    }

    term_start_raw(env->term);
    attr_t default_attr = term_get_attr(env->term);
    attr_t current_attr = attr_none();
    bool whitespace_active = false;
    attr_t whitespace_base_attr = attr_none();
    ssize_t offset = 0;
    while (offset < len) {
        unicode_t code = 0;
        ssize_t char_len = edit_decode_codepoint(text, len, offset, &code);
        if (char_len <= 0) {
            break;
        }

        attr_t attr = attrs[offset];
        attr_t base_attr = attr_update_with(default_attr, attr);
        if (!attr_is_eq(current_attr, attr)) {
            term_set_attr(env->term, base_attr);
            current_attr = attr;
            whitespace_active = false;
        }

        bool is_hint = attr_is_eq(attr, hint_attr);

        if (code == ' ' && !is_hint) {
            if (has_whitespace_style &&
                (!whitespace_active || !attr_is_eq(whitespace_base_attr, base_attr))) {
                term_set_attr(env->term, attr_update_with(base_attr, whitespace_attr));
                whitespace_active = true;
                whitespace_base_attr = base_attr;
            }

            term_write_n(env->term, marker, marker_len);
        } else {
            if (has_whitespace_style && whitespace_active) {
                term_set_attr(env->term, base_attr);
                whitespace_active = false;
            }
            term_write_n(env->term, text + offset, char_len);
        }
        offset += char_len;
    }
    term_set_attr(env->term, default_attr);
}

static stringbuf_t* edit_append_extra_block(ic_env_t* env, editor_t* eb, stringbuf_t* extra,
                                            stringbuf_t* block, attrbuf_t* attrs, ssize_t* pos) {
    if (sbuf_len(block) <= 0) {
        return extra;
    }

    if (extra == NULL) {
        extra = sbuf_new(eb->mem);
        if (extra == NULL) {
            return NULL;
        }
    }

    if (sbuf_len(extra) > 0 && !sbuf_ends_with_newline(extra)) {
        bbcode_append(env->bbcode, "\n", extra, attrs);
    }

    if (pos != NULL && *pos < 0) {
        *pos = sbuf_len(extra);
    }
    // menus and status lines show history and other outside text: never pass its
    // C0, DEL, or UTF-8 C1 controls to the terminal.
    char* text = mem_strdup(eb->mem, sbuf_string(block));
    if (text == NULL) {
        return extra;
    }
    for (unsigned char* p = (unsigned char*)text; *p != 0; p++) {
        if (p[0] == 0xC2 && p[1] >= 0x80 && p[1] <= 0x9F) {
            p[0] = ' ';
            p[1] = ' ';
            p++;
        } else if ((*p < 0x20 && *p != '\n') || *p == 0x7F) {
            *p = ' ';
        }
    }
    bbcode_append(env->bbcode, text, extra, attrs);
    mem_free(eb->mem, text);
    return extra;
}

static stringbuf_t* edit_render_extra(ic_env_t* env, editor_t* eb, attrbuf_t* attrs,
                                      ssize_t* menu_status_pos) {
    stringbuf_t* extra = NULL;
    const bool menu_active = (sbuf_len(eb->extra) > 0);
    if (!menu_active) {
        extra = edit_append_extra_block(env, eb, extra, eb->mouse_status, attrs, NULL);
        extra = edit_append_extra_block(env, eb, extra, eb->status_shortcuts, attrs, NULL);
        extra = edit_append_extra_block(env, eb, extra, eb->status, attrs, NULL);
    }
    extra = edit_append_extra_block(env, eb, extra, eb->hint_help, attrs, NULL);
    extra = edit_append_extra_block(env, eb, extra, eb->extra, attrs, NULL);
    if (menu_active && env->status_line_under_menu) {
        extra = edit_append_extra_block(env, eb, extra, eb->mouse_status, attrs, menu_status_pos);
        extra = edit_append_extra_block(env, eb, extra, eb->status, attrs, menu_status_pos);
    }
    return extra;
}

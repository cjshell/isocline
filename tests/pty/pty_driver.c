/*
  pty_driver.c

  Interactive pseudoterminal driver used by tests/pty/test_pty_interactive.py.
  Compiled against both isocline::isocline and the isolated single-header.
  MIT License -- see LICENSE.
*/

#include "isocline.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void demo_word_completer(ic_completion_env_t* env, const char* prefix) {
    const char* words[] = {"alpha", "alpine", "beta", "gamma", NULL};
    for (size_t i = 0; words[i] != NULL; ++i) {
        if (ic_starts_with(words[i], prefix)) {
            if (!ic_add_completion_ex(env, words[i], NULL, "candidate")) {
                return;
            }
        }
    }
}

static void demo_completer(ic_completion_env_t* env, const char* prefix) {
    ic_complete_word(env, prefix, &demo_word_completer, &ic_char_is_idletter);
}

static void demo_highlighter(ic_highlight_env_t* env, const char* input, void* arg) {
    (void)arg;
    if (ic_starts_with(input, "alpha")) {
        ic_highlight(env, 0, 5, "bold ansi-green");
    }
}

static bool continuation_check(const char* input, void* arg) {
    (void)arg;
    int depth = 0;
    for (const char* p = input; *p != '\0'; ++p) {
        if (*p == '{') {
            depth++;
        } else if (*p == '}') {
            depth--;
        }
    }
    return depth <= 0;
}

static bool menu_runoff_handler(ic_keycode_t key, void* arg) {
    (void)arg;
    if (key != IC_KEY_F3) {
        return false;
    }
    const ic_menu_item_t items[] = {
        {"item-one", "First menu item", "first"},
        {"item-two", "Second menu item", "second"},
    };
    size_t selected = 0;
    ic_menu_accept_t accept = IC_MENU_ACCEPT_NONE;
    if (ic_show_menu_ex("pick: ", items, 2, &selected, &accept) && selected < 2) {
        ic_set_buffer(items[selected].label);
        ic_set_cursor_pos(strlen(items[selected].label));
        if (accept == IC_MENU_ACCEPT_SUBMIT) {
            ic_request_submit();
        }
    }
    return true;
}

static void print_escaped(const char* text) {
    if (text == NULL) {
        fputs("<NULL>", stdout);
        return;
    }
    for (const unsigned char* p = (const unsigned char*)text; *p != '\0'; ++p) {
        if (*p == '\\') {
            fputs("\\\\", stdout);
        } else if (*p == '\n') {
            fputs("\\n", stdout);
        } else if (*p == '\r') {
            fputs("\\r", stdout);
        } else {
            putchar(*p);
        }
    }
}

static void emit_result(const ic_readline_result_t* res) {
    printf("[IC_RESULT_BEGIN]disp=%s;tty=%d;cursor=%zu;input=",
           ic_readline_disposition_name(res->disposition), res->tty_active ? 1 : 0,
           res->cursor_pos);
    print_escaped(res->input);
    fputs("[IC_RESULT_END]\n", stdout);
    fflush(stdout);
}

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <scenario>\n", argv[0]);
        return 2;
    }
    const char* scenario = argv[1];

    ic_set_history(NULL, 50);
    ic_enable_beep(false);
    ic_set_tty_esc_delay(40, 10);

    ic_readline_result_t result;
    memset(&result, 0, sizeof(result));

    if (strcmp(scenario, "basic_edit") == 0) {
        result = ic_readline_with_status("pty", NULL, NULL);
    } else if (strcmp(scenario, "ctrl_c") == 0) {
        result = ic_readline_with_status("pty", NULL, NULL);
    } else if (strcmp(scenario, "ctrl_d") == 0) {
        result = ic_readline_with_status("pty", NULL, NULL);
    } else if (strcmp(scenario, "completion") == 0) {
        ic_set_default_completer(&demo_completer, NULL);
        ic_set_default_highlighter(&demo_highlighter, NULL);
        result = ic_readline_with_status("pty", NULL, NULL);
    } else if (strcmp(scenario, "multiline_callback") == 0) {
        ic_enable_multiline(true);
        ic_enable_multiline_indent(false);
        ic_enable_brace_insertion(false);
        ic_set_check_for_continuation_or_return_callback(&continuation_check, NULL);
        result = ic_readline_with_status("pty", NULL, NULL);
    } else if (strcmp(scenario, "history_search") == 0) {
        if (argc < 3) {
            fprintf(stderr, "history_search requires a history file path\n");
            return 2;
        }
        ic_set_history(argv[2], 50);
        ic_history_add("git status");
        ic_history_add("cmake --build build");
        ic_history_add("ctest --output-on-failure");
        result = ic_readline_with_status("pty", NULL, NULL);
    } else if (strcmp(scenario, "abbreviation") == 0) {
        ic_add_abbreviation("gc", "git commit");
        result = ic_readline_with_status("pty", NULL, NULL);
    } else if (strcmp(scenario, "vi_mode") == 0) {
        ic_enable_vi_mode(true);
        result = ic_readline_with_status("pty", NULL, NULL);
    } else if (strcmp(scenario, "custom_menu") == 0) {
        ic_bind_key(IC_KEY_F3, IC_KEY_ACTION_RUNOFF);
        ic_set_unhandled_key_handler(&menu_runoff_handler, NULL);
        result = ic_readline_with_status("pty", NULL, NULL);
    } else if (strcmp(scenario, "bracketed_paste") == 0) {
        ic_enable_multiline(true);
        result = ic_readline_with_status("pty", NULL, NULL);
    } else if (strcmp(scenario, "initial_cursor") == 0) {
        result = ic_readline_with_status_at_cursor("pty", NULL, "abcdef", 3);
    } else {
        fprintf(stderr, "Unknown scenario: %s\n", scenario);
        return 2;
    }

    emit_result(&result);
    if (result.input != NULL) {
        ic_free(result.input);
    }
    return 0;
}

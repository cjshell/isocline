/*
  test_api_contract.c

  Comprehensive public C11 API contract suite executed against both the built
  isocline::isocline library and an isolated copy of the standalone isocline.h.
  MIT License -- see LICENSE.
*/

#include "isocline.h"
#include "isocline.h" /* Repeated includes must remain valid. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition)                                                          \
    do {                                                                          \
        if (!(condition)) {                                                       \
            fprintf(stderr, "line %d: CHECK failed: %s\n", __LINE__, #condition); \
            return 1;                                                             \
        }                                                                         \
    } while (0)

typedef struct history_collect_s {
    size_t count;
    char first_command[128];
    char first_cwd[128];
} history_collect_t;

static bool collect_history_entry(const ic_history_record_view_t* record, void* arg) {
    history_collect_t* state = (history_collect_t*)arg;
    if (state->count == 0) {
        if (record->command != NULL) {
            snprintf(state->first_command, sizeof(state->first_command), "%s", record->command);
        }
        if (record->cwd != NULL) {
            snprintf(state->first_cwd, sizeof(state->first_cwd), "%s", record->cwd);
        }
    }
    state->count++;
    return true;
}

static bool dummy_palette_handler(const ic_command_palette_entry_t* entry, void* arg) {
    (void)entry;
    (void)arg;
    return true;
}

static int test_helpers_and_character_classes(void) {
    CHECK(IC_VERSION >= 104);
    CHECK(ic_next_char("\xC3\xA9x", 0) == 2);
    CHECK(ic_next_char("\xC3\xA9x", 2) == 3);
    CHECK(ic_next_char("\xC3\xA9x", 3) == -1);
    CHECK(ic_prev_char("\xC3\xA9x", 3) == 2);
    CHECK(ic_prev_char("\xC3\xA9x", 2) == 0);
    CHECK(ic_prev_char("\xC3\xA9x", 0) == -1);

    CHECK(ic_starts_with("isocline", "iso"));
    CHECK(!ic_starts_with("isocline", "ISO"));
    CHECK(ic_istarts_with("isocline", "ISO"));
    CHECK(!ic_istarts_with("iso", "isocline"));

    CHECK(ic_char_is_white(" ", 1));
    CHECK(!ic_char_is_white("a", 1));
    CHECK(ic_char_is_nonwhite("a", 1));
    CHECK(ic_char_is_separator("(", 1));
    CHECK(ic_char_is_nonseparator("x", 1));
    CHECK(ic_char_is_letter("Z", 1));
    CHECK(ic_char_is_digit("7", 1));
    CHECK(!ic_char_is_digit("x", 1));
    CHECK(ic_char_is_hexdigit("f", 1));
    CHECK(!ic_char_is_hexdigit("g", 1));
    CHECK(ic_char_is_idletter("_", 1));
    CHECK(ic_char_is_filename_letter("a", 1));
    CHECK(!ic_char_is_filename_letter(" ", 1));

    CHECK(ic_is_token("hello world", 0, &ic_char_is_letter) == 5);
    CHECK(ic_match_token("function", 0, &ic_char_is_letter, "fun") == 0);
    CHECK(ic_match_token("fun x", 0, &ic_char_is_letter, "fun") == 3);

    const char* tokens[] = {"fun", "func", NULL};
    CHECK(ic_match_any_token("function", 0, &ic_char_is_letter, tokens) == 0);
    CHECK(ic_match_any_token("func x", 0, &ic_char_is_letter, tokens) == 4);
    return 0;
}

static int test_keybindings_and_profiles(void) {
    ic_keycode_t key = 0;
    ic_key_action_t action = IC_KEY_ACTION_NONE;

    CHECK(ic_parse_key_spec("ctrl+a", &key));
    CHECK(ic_bind_key(key, IC_KEY_ACTION_UNDO));
    CHECK(ic_get_key_binding(key, &action) && action == IC_KEY_ACTION_UNDO);

    char formatted[64];
    CHECK(ic_format_key_spec(key, formatted, sizeof(formatted)));
    CHECK(strlen(formatted) > 0);

    CHECK(ic_bind_key_named("ctrl+o", "runoff"));
    ic_keycode_t runoff_key = 0;
    CHECK(ic_parse_key_spec("ctrl+o", &runoff_key));
    CHECK(ic_get_key_binding(runoff_key, &action) && action == IC_KEY_ACTION_RUNOFF);

    CHECK(ic_key_action_from_name("undo") == IC_KEY_ACTION_UNDO);
    CHECK(strcmp(ic_key_action_name(IC_KEY_ACTION_UNDO), "undo") == 0);

    ic_key_binding_entry_t entries[64];
    size_t count = ic_list_key_bindings(entries, 64);
    CHECK(count > 0);

    CHECK(ic_clear_key_binding(runoff_key));
    CHECK(!ic_get_key_binding(runoff_key, &action));

    ic_key_binding_profile_info_t profiles[8];
    size_t profile_count = ic_list_key_binding_profiles(profiles, 8);
    CHECK(profile_count >= 2);
    CHECK(ic_set_key_binding_profile("vim"));
    CHECK(strcmp(ic_get_key_binding_profile(), "vim") == 0);
    CHECK(ic_set_key_binding_profile("emacs"));
    CHECK(strcmp(ic_get_key_binding_profile(), "emacs") == 0);
    CHECK(ic_key_binding_profile_default_specs(IC_KEY_ACTION_HISTORY_SEARCH) != NULL);

    ic_reset_key_bindings();
    return 0;
}

static int test_command_palette_and_abbreviations(void) {
    const ic_command_palette_entry_t entries[] = {
        {"snippet-a", "Snippet A", "Insert snippet A", "alpha first"},
        {"snippet-b", "Snippet B", "Insert snippet B", "beta second"},
    };
    CHECK(ic_set_command_palette_entries(entries, 2));
    CHECK(ic_list_command_palette_entries(NULL, 0) == 2);

    ic_command_palette_entry_t out[4];
    size_t listed = ic_list_command_palette_entries(out, 4);
    CHECK(listed == 2);
    CHECK(strcmp(out[0].id, "snippet-a") == 0);
    CHECK(strcmp(out[1].id, "snippet-b") == 0);

    ic_set_command_palette_entry_handler(&dummy_palette_handler, NULL);
    ic_set_command_palette_entry_handler(NULL, NULL);
    ic_clear_command_palette_entries();
    CHECK(ic_list_command_palette_entries(NULL, 0) == 0);

    CHECK(ic_add_abbreviation("gc", "git commit"));
    CHECK(ic_add_abbreviation("gs", "git status"));
    CHECK(ic_remove_abbreviation("gc"));
    CHECK(!ic_remove_abbreviation("gc"));
    ic_clear_abbreviations();
    return 0;
}

static int test_options_and_inactive_guards(void) {
    CHECK(strcmp(ic_readline_disposition_name(IC_READLINE_DISPOSITION_SUBMIT), "submit") == 0);
    CHECK(strcmp(ic_readline_disposition_name(IC_READLINE_DISPOSITION_INTERRUPT), "interrupt") ==
          0);
    CHECK(strcmp(ic_readline_disposition_name(IC_READLINE_DISPOSITION_EOF), "eof") == 0);
    CHECK(strcmp(ic_readline_disposition_name(IC_READLINE_DISPOSITION_STOP), "stop") == 0);
    CHECK(strcmp(ic_readline_disposition_name(IC_READLINE_DISPOSITION_IDLE), "idle") == 0);
    CHECK(strcmp(ic_readline_disposition_name(IC_READLINE_DISPOSITION_ERROR), "error") == 0);

    ic_set_prompt_marker("$ ", ".. ");
    CHECK(strcmp(ic_get_prompt_marker(), "$ ") == 0);
    CHECK(strcmp(ic_get_continuation_prompt_marker(), ".. ") == 0);
    ic_set_prompt_marker(NULL, NULL);

    ic_set_history_search_prompt("find: ");
    CHECK(strcmp(ic_get_history_search_prompt(), "find: ") == 0);
    ic_set_history_search_prompt(NULL);

    ic_set_command_palette_prompt("cmd: ");
    CHECK(strcmp(ic_get_command_palette_prompt(), "cmd: ") == 0);
    ic_set_command_palette_prompt(NULL);

    (void)ic_enable_multiline(true);
    CHECK(ic_multiline_is_enabled());
    (void)ic_enable_multiline_indent(false);
    CHECK(!ic_multiline_indent_is_enabled());
    (void)ic_enable_multiline_indent(true);

    (void)ic_set_multiline_start_line_count(2);
    CHECK(ic_get_multiline_start_line_count() == 2);
    (void)ic_set_multiline_start_line_count(1);

    (void)ic_set_multiline_max_line_count(12);
    CHECK(ic_get_multiline_max_line_count() == 12);
    (void)ic_set_multiline_bottom_line_count(4);
    CHECK(ic_get_multiline_bottom_line_count() == 4);

    (void)ic_set_completion_menu_max_line_count(8);
    CHECK(ic_get_completion_menu_max_line_count() == 8);
    (void)ic_set_history_menu_max_line_count(9);
    CHECK(ic_get_history_menu_max_line_count() == 9);
    (void)ic_set_command_palette_max_line_count(10);
    CHECK(ic_get_command_palette_max_line_count() == 10);
    (void)ic_set_custom_menu_max_line_count(11);
    CHECK(ic_get_custom_menu_max_line_count() == 11);

    (void)ic_enable_scrollbars(false);
    CHECK(!ic_scrollbars_are_enabled());
    (void)ic_enable_scrollbars(true);

    (void)ic_enable_line_numbers(true);
    CHECK(ic_line_numbers_are_enabled());
    (void)ic_enable_relative_line_numbers(true);
    CHECK(ic_line_numbers_are_relative());
    (void)ic_enable_relative_line_numbers(false);

    (void)ic_enable_word_wrap(true);
    CHECK(ic_word_wrap_is_enabled());
    CHECK(ic_set_line_wrap_marker(">"));
    CHECK(strcmp(ic_get_line_wrap_marker(), ">") == 0);
    CHECK(ic_set_line_wrap_marker(NULL));

    (void)ic_enable_visible_whitespace(true);
    CHECK(ic_visible_whitespace_is_enabled());
    ic_set_whitespace_marker(".");
    CHECK(strcmp(ic_get_whitespace_marker(), ".") == 0);
    ic_set_whitespace_marker(NULL);
    (void)ic_enable_visible_whitespace(false);

    (void)ic_set_mouse_clicking_mode(IC_MOUSE_CLICKING_MENU_ONLY);
    CHECK(ic_get_mouse_clicking_mode() == IC_MOUSE_CLICKING_MENU_ONLY);
    (void)ic_set_mouse_clicking_mode(IC_MOUSE_CLICKING_SMART);

    (void)ic_set_status_hint_mode(IC_STATUS_HINT_TRANSIENT);
    CHECK(ic_get_status_hint_mode() == IC_STATUS_HINT_TRANSIENT);
    (void)ic_set_status_hint_mode(IC_STATUS_HINT_NORMAL);

    (void)ic_enable_status_line_under_menu(true);
    CHECK(ic_status_line_under_menu_is_enabled());
    (void)ic_enable_status_line_under_menu(false);

    (void)ic_enable_menu_controls(false);
    CHECK(!ic_menu_controls_are_enabled());
    (void)ic_enable_menu_controls(true);

    (void)ic_enable_hint(false);
    CHECK(!ic_hint_is_enabled());
    (void)ic_enable_hint(true);
    (void)ic_set_hint_delay(25);
    CHECK(ic_get_hint_delay() == 25);
    (void)ic_set_hint_delay(0);

    (void)ic_enable_completion_auto_menu(true);
    CHECK(ic_completion_auto_menu_is_enabled());
    (void)ic_enable_completion_auto_menu(false);

    (void)ic_enable_completion_preview(true);
    CHECK(ic_completion_preview_is_enabled());
    (void)ic_set_completion_preview_lines(4);
    CHECK(ic_get_completion_preview_lines() == 4);

    (void)ic_set_menu_highlight_mode(IC_MENU_HIGHLIGHT_SINGLE);
    CHECK(ic_get_menu_highlight_mode() == IC_MENU_HIGHLIGHT_SINGLE);
    (void)ic_set_menu_highlight_mode(IC_MENU_HIGHLIGHT_NONE);

    (void)ic_enable_vi_mode(true);
    CHECK(ic_vi_mode_is_enabled());
    CHECK(ic_get_vi_mode() == IC_VI_MODE_INSERT);
    (void)ic_enable_vi_mode(false);

    (void)ic_enable_typeahead(true);
    CHECK(ic_typeahead_is_enabled());
    ic_typeahead_clear();
    CHECK(ic_enable_typeahead(false));
    CHECK(!ic_typeahead_is_enabled());

    /* Guard checks when no readline loop is active. */
    CHECK(ic_get_buffer() == NULL);
    CHECK(!ic_set_buffer("inactive"));
    size_t pos = 99;
    CHECK(!ic_get_cursor_pos(&pos));
    CHECK(!ic_set_cursor_pos(0));
    CHECK(!ic_request_submit());
    CHECK(!ic_queue_notification("inactive"));
    const ic_menu_item_t item = {"label", "desc", "kw"};
    size_t selected = 0;
    ic_menu_accept_t accept = IC_MENU_ACCEPT_SUBMIT;
    CHECK(!ic_show_menu_ex("pick: ", &item, 1, &selected, &accept));
    CHECK(accept == IC_MENU_ACCEPT_NONE);

    void* block = ic_malloc(32);
    CHECK(block != NULL);
    ic_free(block);
    const char* dup = ic_strdup("hello");
    CHECK(dup != NULL && strcmp(dup, "hello") == 0);
    ic_free((void*)dup);
    return 0;
}

static int test_history_persistence_and_metadata(const char* work_dir) {
    char history_path[512];
    int written = snprintf(history_path, sizeof(history_path), "%s/api_history.txt", work_dir);
    CHECK(written > 0 && (size_t)written < sizeof(history_path));

    (void)remove(history_path);

    ic_set_history_file_limit(40);
    ic_set_history(history_path, 20);
    CHECK(ic_history_get_filename() != NULL);
    CHECK(strcmp(ic_history_get_filename(), history_path) == 0);

    const ic_history_metadata_t meta[] = {
        {"cwd", "/srv/project"},
        {"code", "0"},
        {"timestamp", "0"},
        {"frequency", "0"},
    };
    ic_history_add_with_metadata("make check", meta, 4);
    ic_history_add("echo second");
    CHECK(ic_history_file_limit(history_path) == 40);

    history_collect_t collected;
    memset(&collected, 0, sizeof(collected));
    CHECK(ic_history_visit_entries(&collect_history_entry, &collected, true));
    CHECK(collected.count >= 2);
    CHECK(strcmp(collected.first_command, "echo second") == 0);

    memset(&collected, 0, sizeof(collected));
    CHECK(ic_history_visit_entries(&collect_history_entry, &collected, false));
    CHECK(strcmp(collected.first_command, "make check") == 0);
    CHECK(strcmp(collected.first_cwd, "/srv/project") == 0);

    CHECK(ic_set_history_directory("/srv/project"));
    (void)ic_enable_history_directory(true);
    CHECK(ic_history_directory_is_enabled());
    CHECK(ic_history_matches_directory("/srv/project"));
    CHECK(!ic_history_matches_directory("/srv/project/sub"));
    (void)ic_enable_history_directory_subdirs(true);
    CHECK(ic_history_matches_directory("/srv/project/sub"));
    (void)ic_enable_history_directory_parents(true);
    CHECK(ic_history_matches_directory("/srv"));
    (void)ic_enable_history_directory(false);

    CHECK(ic_set_history_search_sort(IC_HISTORY_SEARCH_SORT_METADATA_DESC, "frequency"));
    const char* sort_key = NULL;
    CHECK(ic_get_history_search_sort(&sort_key) == IC_HISTORY_SEARCH_SORT_METADATA_DESC);
    CHECK(sort_key != NULL && strcmp(sort_key, "frequency") == 0);
    CHECK(ic_set_history_search_sort(IC_HISTORY_SEARCH_SORT_RECENT, NULL));

    char decoded[64];
    size_t decoded_len = 0;
    CHECK(ic_history_decode_entry("a\\nb", 4, decoded, sizeof(decoded), &decoded_len));
    CHECK(decoded_len == 3 && strcmp(decoded, "a\nb") == 0);
    CHECK(!ic_history_decode_entry("abc", 3, decoded, 3, &decoded_len));

    CHECK(ic_history_remove_at(history_path, 0, 1));
    CHECK(ic_history_clear_file(history_path));
    ic_history_clear();
    ic_set_history(NULL, 10);
    (void)remove(history_path);
    return 0;
}

static int test_noninteractive_readline(void) {
    ic_readline_result_t result = ic_readline_with_status(NULL, NULL, NULL);
    CHECK(result.disposition == IC_READLINE_DISPOSITION_SUBMIT);
    CHECK(result.input != NULL && strcmp(result.input, "first line") == 0);
    CHECK(result.cursor_pos == strlen(result.input));
    CHECK(!result.tty_active);
    ic_free(result.input);

    result = ic_readline_with_status(NULL, NULL, NULL);
    CHECK(result.disposition == IC_READLINE_DISPOSITION_SUBMIT);
    CHECK(result.input != NULL && strcmp(result.input, "second line") == 0);
    ic_free(result.input);

    result = ic_readline_with_status(NULL, NULL, NULL);
    CHECK(result.disposition == IC_READLINE_DISPOSITION_EOF);
    CHECK(result.input != NULL && strcmp(result.input, IC_READLINE_TOKEN_CTRL_D) == 0);
    ic_free(result.input);
    return 0;
}

int main(int argc, char** argv) {
    CHECK(argc == 3);
    /* Redirect stdin before the first ic_* call initializes the TTY state. */
    CHECK(freopen(argv[1], "r", stdin) != NULL);

    if (test_helpers_and_character_classes() != 0) {
        return 1;
    }
    if (test_keybindings_and_profiles() != 0) {
        return 1;
    }
    if (test_command_palette_and_abbreviations() != 0) {
        return 1;
    }
    if (test_options_and_inactive_guards() != 0) {
        return 1;
    }
    if (test_history_persistence_and_metadata(argv[2]) != 0) {
        return 1;
    }
    if (test_noninteractive_readline() != 0) {
        return 1;
    }
    return 0;
}

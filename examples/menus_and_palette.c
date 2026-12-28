/*
  menus_and_palette.c

  Custom searchable menus, command palette actions, runoff keybindings,
  abbreviations, and Vi/Emacs profile switching with Isocline.
  MIT License -- see LICENSE.
*/

#include <isocline.h>

#include <stdio.h>
#include <string.h>

static bool handle_runoff_key(ic_keycode_t key, void* arg) {
    (void)arg;
    if (key != IC_KEY_F3) {
        return false;
    }

    const ic_menu_item_t snippets[] = {
        {"SELECT * FROM users LIMIT 10;", "Inspect sample rows", "sql query select"},
        {"EXPLAIN ANALYZE ", "Measure query plan cost", "sql profile explain"},
        {"SHOW TABLES;", "List tables in the active schema", "sql schema tables"},
    };

    size_t selected = 0;
    ic_menu_accept_t accept = IC_MENU_ACCEPT_NONE;
    if (ic_show_menu_ex("snippet: ", snippets, 3, &selected, &accept) && selected < 3) {
        ic_set_buffer(snippets[selected].label);
        ic_set_cursor_pos(strlen(snippets[selected].label));
        if (accept == IC_MENU_ACCEPT_SUBMIT) {
            ic_request_submit();
        }
    }
    return true;
}

static bool handle_palette_entry(const ic_command_palette_entry_t* entry, void* arg) {
    (void)arg;
    if (strcmp(entry->id, "toggle-vi") == 0) {
        bool enabled = ic_vi_mode_is_enabled();
        ic_enable_vi_mode(!enabled);
        ic_set_key_binding_profile(enabled ? "emacs" : "vim");
        ic_queue_notification(enabled ? "Switched to Emacs mode." : "Switched to Vi mode.");
        return true;
    }
    if (strcmp(entry->id, "insert-exit") == 0) {
        ic_set_buffer("exit");
        ic_request_submit();
        return true;
    }
    return false;
}

int main(void) {
    const ic_command_palette_entry_t entries[] = {
        {"toggle-vi", "Toggle Vi editing mode", "Switch between Emacs and Vi bindings",
         "vi vim emacs mode"},
        {"insert-exit", "Quit session", "Submit the exit command immediately", "quit close"},
    };

    ic_set_history(NULL, 100);
    ic_add_abbreviation("sel", "SELECT * FROM");
    ic_bind_key(IC_KEY_F3, IC_KEY_ACTION_RUNOFF);
    ic_set_unhandled_key_handler(&handle_runoff_key, NULL);
    ic_set_command_palette_entries(entries, 2);
    ic_set_command_palette_entry_handler(&handle_palette_entry, NULL);

    ic_println("Press [bold]F3[/] for the snippet menu, [bold]Alt+P[/] for the command palette.");
    ic_println("Type [bold]sel[/] + Space to expand an abbreviation, or [bold]exit[/] to quit.");

    for (;;) {
        ic_readline_result_t line = ic_readline_with_status("menu", NULL, NULL);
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

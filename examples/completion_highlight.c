/*
  completion_highlight.c

  Custom word completion, display/help metadata, syntax highlighting, and brace
  matching with the Isocline C11 library.
  MIT License -- see LICENSE.
*/

#include <isocline.h>

#include <stdio.h>
#include <string.h>

typedef struct command_spec_s {
    const char* name;
    const char* help;
} command_spec_t;

static const command_spec_t kCommands[] = {
    {"connect", "Open a connection to a remote host"},
    {"status", "Show current session state"},
    {"query", "Run a query expression"},
    {"help", "Show available commands"},
    {"exit", "Leave the interactive session"},
    {NULL, NULL},
};

static void complete_words(ic_completion_env_t* env, const char* prefix) {
    for (size_t i = 0; kCommands[i].name != NULL; ++i) {
        if (ic_istarts_with(kCommands[i].name, prefix)) {
            if (!ic_add_completion_ex(env, kCommands[i].name, NULL, kCommands[i].help)) {
                return;
            }
        }
    }
}

static void completer(ic_completion_env_t* env, const char* prefix) {
    ic_complete_word(env, prefix, &complete_words, &ic_char_is_idletter);
    if (!ic_has_completions(env)) {
        ic_complete_filename(env, prefix, '/', ".", NULL);
    }
}

static void highlighter(ic_highlight_env_t* env, const char* input, void* arg) {
    (void)arg;
    const char* keywords[] = {"connect", "status", "query", "help", "exit", NULL};
    long len = (long)strlen(input);
    long pos = 0;

    while (pos < len) {
        long tok_len = ic_match_any_token(input, pos, &ic_char_is_idletter, keywords);
        if (tok_len > 0) {
            ic_highlight(env, pos, tok_len, "keyword");
            pos += tok_len;
            continue;
        }
        if (ic_char_is_digit(input + pos, 1)) {
            long num_len = ic_is_token(input, pos, &ic_char_is_digit);
            if (num_len > 0) {
                ic_highlight(env, pos, num_len, "number");
                pos += num_len;
                continue;
            }
        }
        long next = ic_next_char(input, pos);
        if (next <= pos) {
            break;
        }
        pos = next;
    }
}

int main(void) {
    ic_style_def("keyword", "bold ansi-cyan");
    ic_style_def("number", "ansi-yellow");
    ic_set_history(NULL, 200);
    ic_enable_brace_matching(true);
    ic_enable_brace_insertion(true);
    ic_enable_completion_preview(true);
    ic_enable_spell_correct(true);
    ic_set_default_completer(&completer, NULL);
    ic_set_default_highlighter(&highlighter, NULL);

    ic_println("Press Tab for completions. Type [keyword]help[/] or [keyword]exit[/].");

    for (;;) {
        ic_readline_result_t line = ic_readline_with_status("sql", NULL, NULL);
        if (line.disposition == IC_READLINE_DISPOSITION_SUBMIT && line.input != NULL) {
            if (strcmp(line.input, "exit") == 0) {
                ic_free(line.input);
                return 0;
            }
            if (strcmp(line.input, "help") == 0) {
                ic_println("Commands: connect, status, query, help, exit");
            } else {
                puts(line.input);
            }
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

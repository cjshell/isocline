/* ----------------------------------------------------------------------------
  Copyright (c) 2021, Daan Leijen
  This is free software; you can redistribute it and/or modify it
  under the terms of the MIT License. A copy of the license can be
  found in the "LICENSE" file at the root of this distribution.

  Example use of the Isocline API.
-----------------------------------------------------------------------------*/
#include <stdio.h>
#include <string.h>
#include "isocline.h"

static void complete(ic_completion_env_t* env, const char* prefix) {
    const char* words[] = {"help", "hello", "exit", NULL};
    for (size_t i = 0; words[i] != NULL; ++i) {
        if (ic_starts_with(words[i], prefix) && !ic_add_completion_ex(env, words[i], NULL, NULL)) {
            break;
        }
    }
}

static void highlight(ic_highlight_env_t* env, const char* input, void* arg) {
    (void)arg;
    if (ic_starts_with(input, "help")) {
        ic_highlight(env, 0, 4, "bold");
    }
}

int main(void) {
    ic_set_history(NULL, 100);
    ic_set_default_completer(complete, NULL);
    ic_set_default_highlighter(highlight, NULL);
    ic_println("Press Tab for completions. Type [bold]exit[/] to quit.");
    for (;;) {
        ic_readline_result_t line = ic_readline_with_status("demo> ", NULL, NULL);
        if (line.disposition == IC_READLINE_DISPOSITION_SUBMIT && line.input != NULL) {
            if (strcmp(line.input, "exit") == 0) {
                ic_free(line.input);
                return 0;
            }
            ic_history_add(line.input);
            puts(line.input);
        }
        if (line.input != NULL) {
            ic_free(line.input);
        }
        if (line.disposition != IC_READLINE_DISPOSITION_SUBMIT &&
            line.disposition != IC_READLINE_DISPOSITION_INTERRUPT) {
            return line.disposition == IC_READLINE_DISPOSITION_EOF ? 0 : 1;
        }
    }
}

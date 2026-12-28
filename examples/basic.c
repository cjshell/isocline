/*
  basic.c

  Minimal interactive REPL using the Isocline C11 library.
  MIT License -- see LICENSE.
*/

#include <isocline.h>

#include <stdio.h>
#include <string.h>

int main(void) {
    ic_set_history(NULL, 100);
    ic_println("Type [bold]exit[/] or press Ctrl+D to quit.");

    for (;;) {
        ic_readline_result_t line = ic_readline_with_status("basic", NULL, NULL);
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

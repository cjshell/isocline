/*
  multiline_repl.c

  Multiline continuation check, line numbers, scrollbars, inline right prompt,
  and dynamic status messages with Isocline.
  MIT License -- see LICENSE.
*/

#include <isocline.h>

#include <stdio.h>
#include <string.h>

static int count_open_braces(const char* input) {
    int depth = 0;
    for (const char* p = input; *p != '\0'; ++p) {
        if (*p == '{' || *p == '(') {
            depth++;
        } else if (*p == '}' || *p == ')') {
            depth--;
        }
    }
    return depth;
}

static bool should_submit(const char* input, void* arg) {
    (void)arg;
    size_t len = strlen(input);
    if (len > 0 && input[len - 1] == '\\') {
        return false;
    }
    return count_open_braces(input) <= 0;
}

static const char* status_message(const char* input, void* arg) {
    (void)arg;
    int depth = count_open_braces(input);
    if (depth > 0) {
        return "Unclosed delimiter: press Enter to add a continuation line.";
    }
    if (depth < 0) {
        return "Warning: extra closing delimiter.";
    }
    return NULL;
}

int main(void) {
    ic_set_history(NULL, 200);
    ic_set_prompt_marker("> ", ".. ");
    ic_enable_multiline(true);
    ic_enable_multiline_indent(true);
    ic_enable_line_numbers(true);
    ic_enable_line_numbers_with_continuation_prompt(true);
    ic_enable_scrollbars(true);
    ic_set_multiline_max_line_count(10);
    ic_set_check_for_continuation_or_return_callback(&should_submit, NULL);
    ic_set_status_message_callback(&status_message, NULL);

    ic_println("Open a [bold]{[/] or [bold]([/] block and press Enter to write multiple lines.");
    ic_println("Type [bold]exit[/] to quit.");

    for (;;) {
        ic_readline_result_t line =
            ic_readline_with_status("expr", "[ansi-gray]multiline[/]", NULL);
        if (line.disposition == IC_READLINE_DISPOSITION_SUBMIT && line.input != NULL) {
            if (strcmp(line.input, "exit") == 0) {
                ic_free(line.input);
                return 0;
            }
            printf("submitted (%zu bytes):\n%s\n", strlen(line.input), line.input);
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

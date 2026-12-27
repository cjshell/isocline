/*
  test_colors.c

  Verify BBCode style definitions, color rendering, and color depth reporting.
  MIT License -- see LICENSE.
*/

#include <isocline.h>

#include <stdio.h>
#include <string.h>

int main(void) {
    ic_style_def("em", "underline ansi-olive");
    ic_println("[em]emphasis[/em] [bold]bold [i]italic[/i][/bold]");
    ic_println("[ansi-red]red[/] [#00ff00]green[/] [blue on white]blue[/]");

    char* escaped = ic_escape_bbcode("[bold]a\\b\n");
    if (escaped == NULL) {
        fprintf(stderr, "ic_escape_bbcode returned NULL\n");
        return 1;
    }
    if (strcmp(escaped, "\\[bold]a\\\\b ") != 0) {
        fprintf(stderr, "unexpected escaped text: %s\n", escaped);
        ic_free(escaped);
        return 1;
    }
    ic_free(escaped);

    ic_term_flush();
    return ic_term_get_color_bits() < 0 ? 1 : 0;
}

/*
  styling_bbcode.c

  BBCode formatting, custom styles, ANSI and 24-bit RGB terminal output, and
  safe BBCode escaping.
  MIT License -- see LICENSE.
*/

#include <isocline.h>

#include <stdio.h>

int main(void) {
    ic_style_def("heading", "bold underline ansi-cyan");
    ic_style_def("badge", "bold #ffffff on #314fff");
    ic_style_def("warn", "bold ansi-yellow");

    ic_println("[heading]Isocline BBCode & Terminal Output[/]");
    ic_println("[badge] INFO [/] 24-bit RGB and ANSI fallback work automatically.");
    ic_println("[warn]Warning:[/] Escape untrusted text before printing with BBCode.");

    char* escaped = ic_escape_bbcode("[literal] with \\backslash");
    if (escaped != NULL) {
        ic_printf("Escaped text: [ansi-green]%s[/]\n", escaped);
        ic_free(escaped);
    }

    ic_term_init();
    ic_term_color_rgb(true, 0x314fffU);
    ic_term_bold(true);
    ic_term_writeln("Low-level ic_term_* output with 24-bit RGB.");
    ic_term_reset();
    ic_term_flush();
    ic_term_done();

    printf("Detected color depth: %d bits\n", ic_term_get_color_bits());
    return ic_term_get_color_bits() < 0 ? 1 : 0;
}

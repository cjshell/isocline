/* ----------------------------------------------------------------------------
  Copyright (c) 2021, Daan Leijen
  This is free software; you can redistribute it and/or modify it
  under the terms of the MIT License. A copy of the license can be
  found in the "LICENSE" file at the root of this distribution.

  Example that shows the color palette of the terminal
-----------------------------------------------------------------------------*/
#include <isocline.h>

int main(void) {
    ic_style_def("em", "underline ansi-olive");
    ic_println("[em]emphasis[/em] [bold]bold [i]italic[/i][/bold]");
    ic_println("[ansi-red]red[/] [#00ff00]green[/] [blue on white]blue[/]");
    ic_term_flush();
    return ic_term_get_color_bits() < 0;
}

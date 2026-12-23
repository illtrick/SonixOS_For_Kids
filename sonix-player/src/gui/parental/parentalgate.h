#ifndef PARENTALGATE_H
#define PARENTALGATE_H

#include <stdbool.h>

#include "src/gui/shell/gui.h"

// The code page, and everything a parent goes through on it: the code, its
// first change, the recovery code, and Settings > Parental controls itself.
//
// They are all views of one screen. The page history can therefore only ever
// hold that screen, and leaving it -- or the panel going dark, or the player or
// the control centre covering it -- puts it back to an empty code pad: there
// is no way "back" to what was behind the code.

void parental_gate_init(gui_config_t *cfg);

// Runs `open` at once with controls off. With them on it asks for the code,
// headed `title_key`, and runs `open` after a right one, back on the page it
// was called from.
void parental_gate(const char *title_key, void (*open)(void));

// Settings > Parental controls. Once there is a code it is asked for with
// controls off too, since the page changes the rules.
void parental_gate_controls(void);

// "Change code" on that page: choosing a code, without asking for the old one.
void parental_gate_change_code(void);

// The switch on that page, before there is a code: choosing one, which turns
// controls on. Backing out leaves them off.
void parental_gate_turn_on(void);

// For a page that `open` above leads to, and the pages under it: `screen`
// cannot be come back to once it has been left for a page that is not one of
// these, or covered, or the panel has gone dark. A screen reached without a
// code while controls are on steps back to the page before it.
void parental_gate_protect(lv_obj_t *screen);

// The panel is going dark: everything above locks. Called from the hook power.c
// runs at both ends of it, so that the wake never opens on an unlocked page.
void parental_gate_screen_dark(void);

#endif /* PARENTALGATE_H */

#ifndef PARENTALNOTICE_H
#define PARENTALNOTICE_H

#include "src/gui/shell/gui.h"

// The first-start page that says controls are on and shows the default code:
// the only place that code is ever written.
void parentalnotice_init(gui_config_t *cfg);

// Shows it if it has not been read yet, and does nothing otherwise. Called
// where the first-start steps end, and at startup on a player that has none of
// them left to do (one updated from plain Sonix Player).
void parentalnotice_show(void);

#endif /* PARENTALNOTICE_H */

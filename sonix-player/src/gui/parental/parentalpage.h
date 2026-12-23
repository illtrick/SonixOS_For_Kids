#ifndef PARENTALPAGE_H
#define PARENTALPAGE_H

#include "lvgl/lvgl.h"

// The rows of Settings > Parental controls. Not a screen of its own: they are
// one of the views of the code page (parentalgate.c), which shows them only
// after a right code.

// Builds them into a settingsrow_page() container.
void parentalpage_build(lv_obj_t *container);

// Brings the switches, the slider and the words up to date, from the top.
void parentalpage_show(void);

// The page is going away: saves a volume whose slider was never let go.
void parentalpage_leave(void);

#endif /* PARENTALPAGE_H */

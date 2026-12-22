#ifndef PARENTALHOOKS_H
#define PARENTALHOOKS_H

#include <stdbool.h>

#include "lvgl/lvgl.h"

// What the parental controls do to the rest of the interface. The rules are in
// system/parental/parental.h; this is who acts on them when they change, and
// which pages belong to which of them.

// After every page has been made. Registers the listener that takes tiles,
// buttons and rows away, brings them back, and stops what is in use.
void parentalhooks_init(void);

// Whether `screen` may be shown. True for every page no switch covers.
bool parentalhooks_screen_allowed(lv_obj_t *screen);

#endif /* PARENTALHOOKS_H */

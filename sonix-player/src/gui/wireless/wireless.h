#ifndef WIRELESS_H
#define WIRELESS_H

#include "src/gui/shell/gui.h"

#include "lvgl/lvgl.h"

// The Wireless section: the same tiled page the main menu and Music use. Wi-Fi,
// Bluetooth, AirPlay, Wi-Fi transfer, DLNA and SonixLink each open their own
// page.

extern lv_obj_t *wireless_screen;

void wireless_init(gui_config_t *cfg);

// False when the parental controls have taken every tile: then the main menu
// has no tile for this page either.
bool wireless_has_tiles(void);

// Puts the tiles up again after a change of the parental controls.
void wireless_refresh(void);

#endif /* WIRELESS_H */

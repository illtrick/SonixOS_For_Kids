#include "wireless.h"

#include "lvgl/lvgl.h"

#include "src/gui/wireless/airplay.h"
#include "src/gui/bluetooth/btsettings.h"
#include "src/gui/wireless/dlna.h"
#include "src/gui/shell/gridpage.h"
#include "src/gui/wireless/sonixlink.h"
#include "src/gui/shell/icons.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/wireless/wifisettings.h"
#include "src/gui/wireless/wifitransfer.h"
#include "src/system/parental/parental.h"

lv_obj_t *wireless_screen;

static gui_config_t *config;
static lv_obj_t *grid;

#define WIRELESS_MAX 6

// The tiles there are right now: the parental controls take some away, and the
// rest close up. SonixLink stays, because it runs over Bluetooth too.
static int wireless_entries(grid_entry_t *out) {
	int n = 0;
	bool wifi = parental_allowed(PARENTAL_WIFI);
	bool bluetooth = parental_allowed(PARENTAL_BLUETOOTH);
	if (wifi) {
		out[n++] = (grid_entry_t){"wi_fi", &icon_menu_wifi_settings, &wifisettings_screen, NULL};
	}
	if (bluetooth) {
		out[n++] = (grid_entry_t){"bluetooth", &icon_menu_bluetooth, &btsettings_screen, NULL};
	}
	if (wifi) {
		out[n++] = (grid_entry_t){"airplay", &icon_menu_airplay, &airplay_screen, NULL};
		out[n++] = (grid_entry_t){"transfer", &icon_menu_wifi_transfer, &wifitransfer_screen, NULL};
	}
	if (wifi || bluetooth) {
		out[n++] = (grid_entry_t){"sonixlink", &icon_menu_sonixlink, &sonixlink_screen, NULL};
	}
	if (wifi) {
		out[n++] = (grid_entry_t){"dlna", &icon_menu_dlna, &dlna_screen, NULL};
	}
	return n;
}

bool wireless_has_tiles(void) { return parental_allowed(PARENTAL_WIFI) || parental_allowed(PARENTAL_BLUETOOTH); }

void wireless_refresh(void) {
	grid_entry_t entries[WIRELESS_MAX];
	gridpage_set_entries(grid, config, entries, wireless_entries(entries), 2, 3, true);
}

void wireless_init(gui_config_t *cfg) {
	config = cfg;
	grid_entry_t entries[WIRELESS_MAX];

	// Two columns and three rows' worth of tile, like the Music section, so a
	// tile here is exactly the size of a tile there. Six entries fill the grid
	// exactly.
	grid = gridpage_build(wireless_screen, cfg, entries, wireless_entries(entries), 2, 3, true);

	settingsrow_title(wireless_screen, cfg, "wireless");
}

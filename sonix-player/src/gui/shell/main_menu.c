#include "main_menu.h"

#include <stdint.h>

#include "src/gui/bluetooth/btsettings.h"
#include "src/gui/library/audiobooks.h"
#include "src/gui/shell/gridpage.h"
#include "src/gui/shell/gui.h"
#include "src/gui/shell/icons.h"
#include "src/gui/shell/morepage.h"
#include "src/gui/library/music.h"
#include "src/gui/settings/settings.h"
#include "src/gui/streaming/streaming.h"
#include "src/gui/wireless/wireless.h"
#include "src/gui/shell/switcher.h"
#include "src/system/core/features.h"
#include "src/system/parental/parental.h"

#include "lvgl/lvgl.h"

lv_obj_t *main_menu_screen;

static gui_config_t *config;
static lv_obj_t *grid;

// The main menu has exactly six places.
#define MENU_MAX 6

// The tiles there are right now: the parental controls take some away, and the
// rest close up.
static int menu_entries(grid_entry_t *out) {
	int n = 0;
	// Music and Audiobooks both open with the card out or at a computer, and
	// say so on their own page.
	out[n++] = (grid_entry_t){"music", &icon_menu_music, &music_screen, NULL};
#if NET_FEATURES
	out[n++] = (grid_entry_t){"streaming", &icon_menu_streaming, &streaming_screen, NULL};
	out[n++] = (grid_entry_t){"wireless", &icon_menu_wireless, &wireless_screen, NULL};
#endif
	if (parental_allowed(PARENTAL_AUDIOBOOKS)) {
		out[n++] = (grid_entry_t){"audiobooks", &icon_menu_audiobooks, &audiobooks_screen, NULL};
	}
#if !NET_FEATURES
	// All that is left of Wireless, so there is no page in between.
	if (parental_allowed(PARENTAL_BLUETOOTH)) {
		out[n++] = (grid_entry_t){"bluetooth", &icon_menu_bluetooth, &btsettings_screen, NULL};
	}
#endif
	// The door to the More page, which holds the DAC and anything else
	// that does not fit. The main menu has exactly six tiles, and one of
	// them has to be able to keep growing.
	if (morepage_has_tiles()) {
		out[n++] = (grid_entry_t){"more", &icon_menu_more, &morepage_screen, NULL};
	}
	out[n++] = (grid_entry_t){"settings", &icon_menu_settings, &settings_screen, NULL};
	return n;
}

void main_menu_refresh(void) {
	grid_entry_t entries[MENU_MAX];
	gridpage_set_entries(grid, config, entries, menu_entries(entries), 2, 3, false);
}

void main_menu_init(gui_config_t *cfg) {
	config = cfg;
	grid_entry_t entries[MENU_MAX];
	grid = gridpage_build(main_menu_screen, cfg, entries, menu_entries(entries), 2, 3, false);
}

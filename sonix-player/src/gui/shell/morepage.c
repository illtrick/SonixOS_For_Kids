#include "morepage.h"

#include "lvgl/lvgl.h"

#include "src/gui/audio/dacpage.h"
#include "src/gui/audio/metronomepage.h"
#include "src/gui/ebook/ebookpage.h"
#include "src/gui/flappybird/flappybird.h"
#include "src/gui/library/filespage.h"
#include "src/gui/gearboy/gearboypage.h"
#include "src/gui/shell/gridpage.h"
#include "src/gui/shell/icons.h"
#include "src/gui/shell/settingsrow.h"
#include "src/system/parental/parental.h"

lv_obj_t *morepage_screen;

static gui_config_t *config;
static lv_obj_t *grid;

#define MORE_MAX 6

// The tiles there are right now: the parental controls take some away, and the
// rest close up.
static int more_entries(grid_entry_t *out) {
	int n = 0;
	if (parental_allowed(PARENTAL_DAC)) {
		out[n++] = (grid_entry_t){"dac", &icon_menu_dac, &dacpage_screen, NULL};
	}
#if GB_CORE
	// The Game Boy emulator. Present only when the binary was built with
	// GB=1 (see the Makefile).
	if (parental_allowed(PARENTAL_GAMES)) {
		out[n++] = (grid_entry_t){"gearboy", &icon_menu_gearboy, &gearboypage_screen, NULL};
	}
#endif
	// An action rather than a screen: the shelf reads the Ebook folder again
	// every time it is opened, so a book copied onto the card turns up
	// without a restart.
	if (parental_allowed(PARENTAL_BOOKS)) {
		out[n++] = (grid_entry_t){"books", &icon_menu_books, NULL, ebookpage_open};
	}
	// An action for the same reason the shelf is one: the listing is read
	// when the page is entered, so a card that changed under the player
	// shows what is on it now.
	if (parental_allowed(PARENTAL_FILES)) {
		out[n++] = (grid_entry_t){"file_explorer", &icon_menu_file_explorer, NULL, filespage_open};
	}
	// An action: the artwork is read from the resource tree on the way in.
	if (parental_allowed(PARENTAL_GAMES)) {
		out[n++] = (grid_entry_t){"flappy_bird", &icon_menu_flappy_bird, NULL, flappybird_open};
	}
	if (parental_allowed(PARENTAL_METRONOME)) {
		out[n++] = (grid_entry_t){"metronome", &icon_menu_metronome, &metronomepage_screen, NULL};
	}
	return n;
}

bool morepage_has_tiles(void) {
	grid_entry_t entries[MORE_MAX];
	return more_entries(entries) > 0;
}

void morepage_refresh(void) {
	grid_entry_t entries[MORE_MAX];
	gridpage_set_entries(grid, config, entries, more_entries(entries), 2, 3, true);
}

void morepage_init(gui_config_t *cfg) {
	config = cfg;
	grid_entry_t entries[MORE_MAX];

	// Two columns by three rows, like the Music and Wireless pages, so a tile
	// here is exactly the size of a tile there. The grid is laid out as full
	// even with fewer entries, so the only tile sits where it would with six --
	// top left -- instead of floating in the middle of a page of its own.
	grid = gridpage_build(morepage_screen, cfg, entries, more_entries(entries), 2, 3, true);

	settingsrow_title(morepage_screen, cfg, "more");
}

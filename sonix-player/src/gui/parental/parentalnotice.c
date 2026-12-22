#include "parentalnotice.h"

#include "src/gui/nowplaying/player.h"
#include "src/gui/parental/parentalicons.h"
#include "src/gui/parental/parentalsheet.h"
#include "src/gui/shell/main_menu.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/gui/shell/topbar.h"
#include "src/system/device/power.h"
#include "src/system/parental/parental.h"

static lv_obj_t *panel;
static parentalsheet_t sheet;

static void done_cb(lv_event_t *e) {
	(void)e;
	parental_notice_done();
	lv_obj_set_hidden(panel, true);
	power_hold_screen_on(false);
	power_notify_activity();

	// "Show Now Playing at startup" may have put the player under the page.
	if (player_sheet_is_open()) {
		player_sheet_close(false);
	}
	switch_screen(main_menu_screen);
}

static void raise(void *unused) {
	(void)unused;
	if (lv_obj_is_hidden(panel)) {
		return;
	}
	lv_obj_move_foreground(panel);
	topbar_set_hidden(false);
	topbar_bring_to_front();
}

void parentalnotice_init(gui_config_t *cfg) {
	panel = lv_obj_create(lv_layer_top());
	lv_obj_set_size(panel, cfg->screen_width, cfg->screen_height);
	lv_obj_align(panel, LV_ALIGN_TOP_LEFT, 0, 0);
	lv_obj_add_style(panel, &theme_style_screen, 0);
	lv_obj_set_style_border_width(panel, 0, 0);
	lv_obj_set_style_radius(panel, 0, 0);
	lv_obj_set_scrollable(panel, false);
	lv_obj_set_hidden(panel, true);
	parentalsheet_build(&sheet, panel, &icon_parental_lock_large, done_cb);
	lv_obj_set_style_pad_top(panel, cfg->top_bar_height, 0);
}

void parentalnotice_show(void) {
	if (!panel || !parental_notice_needed()) {
		return;
	}
	parentalsheet_words(&sheet, "parental_notice_title", "parental_notice_text", "parental_notice_code",
						"parental_notice_note", "parental_got_it");
	lv_label_set_text(sheet.code, PARENTAL_DEFAULT_CODE);
	lv_obj_set_style_text_letter_space(sheet.code, 10, 0);

	lv_obj_set_hidden(panel, false);
	raise(NULL);
	// And once more on the next pass: at startup the player can still be opened
	// over the menu after this.
	lv_async_call(raise, NULL);

	// As on the other first-start pages: it is read at the reader's pace.
	power_hold_screen_on(true);
}

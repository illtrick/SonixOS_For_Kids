#include "parentalpage.h"

#include <stdint.h>

#include "src/gui/fonts/fonts.h"
#include "src/gui/parental/parentalgate.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/shell/theme.h"
#include "src/system/core/lang.h"
#include "src/system/parental/parental.h"

#define SLIDER_CARD_H 164

static const struct {
	const char *name;
	const char *note;
} ROWS[PARENTAL_FEATURE_COUNT] = {
	// clang-format off
	[PARENTAL_GAMES] = {"parental_games", "parental_games_note"},
	[PARENTAL_FILES] = {"file_explorer", "parental_files_note"},
	[PARENTAL_AUDIOBOOKS] = {"audiobooks", "parental_audiobooks_note"},
	[PARENTAL_BOOKS] = {"books", "parental_books_note"},
	[PARENTAL_BLUETOOTH] = {"bluetooth", "parental_bluetooth_note"},
	[PARENTAL_DAC] = {"dac", "parental_dac_note"},
	[PARENTAL_METRONOME] = {"metronome", "parental_metronome_note"},
	[PARENTAL_SOUND_EFFECTS] = {"parental_sound_effects", "parental_sound_effects_note"},
	[PARENTAL_LINEOUT_GAIN] = {"parental_lineout_gain", "parental_lineout_gain_note"},
	[PARENTAL_WIFI] = {"wi_fi", "parental_wifi_note"},
	[PARENTAL_STREAMING] = {"streaming", "parental_streaming_note"},
	// clang-format on
};

typedef struct {
	lv_obj_t *card;
	lv_obj_t *name;
	lv_obj_t *note;
	lv_obj_t *toggle;
} switch_row_t;

static lv_obj_t *page;
static switch_row_t active_row;
static switch_row_t feature_rows[PARENTAL_FEATURE_COUNT];
static lv_obj_t *used_heading;
static lv_obj_t *volume_heading;
static lv_obj_t *volume_card;
static lv_obj_t *volume_name;
static lv_obj_t *volume_value;
static lv_obj_t *volume_slider;
static lv_obj_t *volume_note;
static lv_obj_t *code_heading;
static lv_obj_t *change_row;
static lv_obj_t *off_note;
static bool volume_unsaved;

static void set_checked(lv_obj_t *toggle, bool on) {
	if (on) {
		lv_obj_add_state(toggle, LV_STATE_CHECKED);
	} else {
		lv_obj_remove_state(toggle, LV_STATE_CHECKED);
	}
}

static lv_obj_t *add_note(lv_obj_t *parent, const lv_font_t *font) {
	lv_obj_t *note = lv_label_create(parent);
	lv_label_set_text(note, "");
	lv_label_set_long_mode(note, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(note, lv_pct(100));
	lv_obj_add_style(note, &theme_style_text_dim, 0);
	lv_obj_set_style_text_font(note, font, 0);
	return note;
}

// A toggle row with a second line under the name. Name and note are a column
// the card grows around, as on the screenshot row in settings.c: either takes
// two lines in a long language.
static void build_switch_row(switch_row_t *row, lv_obj_t *parent, const char *name, lv_event_cb_t cb) {
	row->card = settingsrow_toggle(parent, name, &row->toggle, cb);
	row->name = lv_obj_get_child(row->card, 0);
	row->note = add_note(row->card, &font_ui_18);
	lv_obj_set_style_pad_right(row->note, lv_obj_get_style_pad_right(row->name, LV_PART_MAIN), 0);

	int32_t height = lv_obj_get_style_height(row->card, LV_PART_MAIN);
	lv_obj_set_height(row->card, LV_SIZE_CONTENT);
	lv_obj_set_style_min_height(row->card, height, 0);
	lv_obj_set_flex_flow(row->card, LV_FLEX_FLOW_COLUMN);
	lv_obj_set_flex_align(row->card, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
	lv_obj_set_style_pad_row(row->card, 2, 0);
	lv_obj_set_ignore_layout(row->toggle, true);
}

// With controls off only the switch and the note under it are there.
static void show_rows(void) {
	bool on = parental_active();
	lv_label_set_text(active_row.note, tr(on ? "parental_state_on" : "parental_state_off"));

	lv_obj_t *const only_on[] = {used_heading, volume_heading, volume_card, code_heading, change_row};
	for (size_t i = 0; i < sizeof(only_on) / sizeof(only_on[0]); i++) {
		lv_obj_set_hidden(only_on[i], !on);
	}
	for (int i = 0; i < PARENTAL_FEATURE_COUNT; i++) {
		lv_obj_set_hidden(feature_rows[i].card, !on);
	}
	lv_obj_set_hidden(off_note, on);
	lv_obj_invalidate(lv_obj_get_parent(active_row.card)); // or the old scrollbar stays painted
}

static void active_toggled_cb(lv_event_t *e) {
	(void)e;
	bool on = lv_obj_has_state(active_row.toggle, LV_STATE_CHECKED);
	if (on && !parental_code_is_set()) {
		parental_gate_turn_on(); // and the switch is put right when the page is shown again
		return;
	}
	parental_set_active(on);
	show_rows();
}

static void feature_toggled_cb(lv_event_t *e) {
	lv_obj_t *toggle = lv_event_get_target(e);
	for (int i = 0; i < PARENTAL_FEATURE_COUNT; i++) {
		if (feature_rows[i].toggle == toggle) {
			parental_set_choice((parental_feature_t)i, lv_obj_has_state(toggle, LV_STATE_CHECKED));
			return;
		}
	}
}

static int slider_percent(void) { return PARENTAL_VOLUME_MIN + (int)lv_slider_get_value(volume_slider); }

static void volume_changed_cb(lv_event_t *e) {
	(void)e;
	int percent = slider_percent();
	if (percent == parental_volume_choice()) {
		return;
	}
	parental_set_volume(percent, false);
	volume_unsaved = true;
	lv_label_set_text_fmt(volume_value, "%d%%", percent);
}

static void volume_released_cb(lv_event_t *e) {
	(void)e;
	parentalpage_leave();
}

void parentalpage_leave(void) {
	if (volume_unsaved) {
		volume_unsaved = false;
		parental_set_volume(slider_percent(), true);
	}
}

static void change_code_cb(lv_event_t *e) {
	(void)e;
	parental_gate_change_code();
}

void parentalpage_build(lv_obj_t *container) {
	page = container;

	build_switch_row(&active_row, container, "parental_controls", active_toggled_cb);
	off_note = add_note(container, &font_ui_20);
	lv_obj_set_style_pad_hor(off_note, 6, 0);
	lv_obj_set_style_pad_ver(off_note, 4, 0);

	used_heading = settingsrow_heading(container, "parental_can_be_used");
	for (int i = 0; i < PARENTAL_FEATURE_COUNT; i++) {
		build_switch_row(&feature_rows[i], container, ROWS[i].name, feature_toggled_cb);
	}

	volume_heading = settingsrow_heading(container, "musicsettings_volume_limit");
	volume_card = settingsrow_slider(container, "parental_loudest", 100 - PARENTAL_VOLUME_MIN + 1, &volume_value, &volume_slider, volume_changed_cb);
	volume_name = lv_obj_get_child(volume_card, 0);
	lv_obj_set_height(volume_card, SLIDER_CARD_H);
	lv_obj_align(volume_slider, LV_ALIGN_BOTTOM_MID, 0, -44);
	lv_obj_set_ext_click_area(volume_slider, 20);
	lv_obj_add_event_cb(volume_slider, volume_released_cb, LV_EVENT_RELEASED, NULL);
	lv_obj_add_event_cb(volume_slider, volume_released_cb, LV_EVENT_PRESS_LOST, NULL);
	volume_note = add_note(volume_card, &font_ui_18);
	lv_obj_align(volume_note, LV_ALIGN_BOTTOM_LEFT, 0, 0);

	code_heading = settingsrow_heading(container, "parental_section_code");
	change_row = settingsrow_add(container, "parental_change_code", NULL, change_code_cb, NULL);
}

void parentalpage_show(void) {
	set_checked(active_row.toggle, parental_active());
	lv_label_set_text(active_row.name, tr("parental_controls"));
	for (int i = 0; i < PARENTAL_FEATURE_COUNT; i++) {
		set_checked(feature_rows[i].toggle, parental_choice((parental_feature_t)i));
		lv_label_set_text(feature_rows[i].name, tr(ROWS[i].name));
		lv_label_set_text(feature_rows[i].note, tr(ROWS[i].note));
	}
	lv_label_set_text(used_heading, tr("parental_can_be_used"));
	lv_label_set_text(volume_heading, tr("musicsettings_volume_limit"));
	lv_label_set_text(volume_name, tr("parental_loudest"));
	lv_label_set_text(volume_note, tr("parental_volume_note"));
	lv_slider_set_value(volume_slider, parental_volume_choice() - PARENTAL_VOLUME_MIN, LV_ANIM_OFF);
	lv_label_set_text_fmt(volume_value, "%d%%", parental_volume_choice());
	lv_label_set_text(code_heading, tr("parental_section_code"));
	lv_label_set_text(settingsrow_name_label(change_row), tr("parental_change_code"));
	lv_label_set_text(off_note, tr(parental_code_is_set() ? "parental_off_note" : "parental_first_note"));
	show_rows();
	lv_obj_scroll_to_y(page, 0, LV_ANIM_OFF);
}

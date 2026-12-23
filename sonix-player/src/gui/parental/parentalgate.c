#include "parentalgate.h"

#include <stdio.h>
#include <string.h>

#include "src/gui/fonts/fonts.h"
#include "src/gui/nowplaying/player.h"
#include "src/gui/parental/parentalpage.h"
#include "src/gui/parental/parentalsheet.h"
#include "src/gui/settings/settings.h"
#include "src/gui/shell/confirm.h"
#include "src/gui/shell/icons.h"
#include "src/gui/shell/quickpanel.h"
#include "src/gui/shell/settingsrow.h"
#include "src/gui/shell/switcher.h"
#include "src/gui/shell/theme.h"
#include "src/gui/shell/toast.h"
#include "src/system/core/config.h"
#include "src/system/core/lang.h"
#include "src/system/device/power.h"
#include "src/system/parental/parental.h"

#define PAD_COLS 3
#define PAD_ROWS 4
#define KEY_W 112
#define KEY_H 100
#define KEY_GAP_X 24
#define KEY_GAP_Y 12
#define PAD_BOTTOM 24
// What the prompt, the dots and the message need above the keys.
#define PAD_HEAD_H 190
#define DOT_SIZE 22

#define KEY_FORGOT 10 // bottom left: "Forgot?" or "Lost it?"
#define KEY_DELETE 11 // bottom right

// The last dot fills before the code is looked at.
#define CHECK_DELAY_MS 200
#define WATCH_MS 200

// The recovery code is on screen while it is being written down, so the panel
// stays on -- for this long, and not for a player left on a table.
#define RECOVERY_HOLD_MS (5 * 60 * 1000)

// An open page nobody has touched for this long locks by itself, for a player
// whose screen is set never to go off.
#define IDLE_LOCK_MS (2 * 60 * 1000)

// Set while a recovery code has been made and nobody has said they wrote it
// down. See finish_code().
#define SECTION "parental"
#define KEY_UNREAD "recovery_unread"

typedef enum {
	VIEW_PAD,
	VIEW_RECOVERY, // the new recovery code, shown once
	VIEW_LOST,	   // "Lost both codes"
	VIEW_CONTROLS, // the page itself
	VIEW_COUNT,
} view_t;

typedef enum {
	MODE_ASK,	  // the parent code
	MODE_RECOVER, // the recovery code
	MODE_NEW,	  // a new code
	MODE_CONFIRM, // the same again
} pad_mode_t;

static lv_obj_t *gate_screen;
static gui_config_t *config;

static lv_obj_t *title_label;
static lv_obj_t *views[VIEW_COUNT];
static view_t view;

static lv_obj_t *prompt_label;
static lv_obj_t *dots_row;
static lv_obj_t *dots[PARENTAL_RECOVERY_LEN];
static lv_obj_t *message_label;
static lv_obj_t *keys_box;
static lv_obj_t *forgot_key;
static lv_obj_t *forgot_label;

static parentalsheet_t recovery_sheet;
static lv_obj_t *lost_body;
static lv_obj_t *lost_labels[6];
static lv_obj_t *lost_back_label;

static lv_timer_t *check_timer; // runs once, CHECK_DELAY_MS after the last digit
static lv_timer_t *watch_timer; // runs while a page of ours is on screen

static pad_mode_t mode;
static char entry[PARENTAL_RECOVERY_LEN + 1];
static char chosen[PARENTAL_CODE_LEN + 1]; // the new code, until it is typed again
static char message[160];
static bool message_is_error;
static bool waiting; // the pad is showing a wait

// What the code is being asked for. `target_open` NULL is the Parental controls
// page.
static const char *target_title;
static void (*target_open)(void);
static lv_obj_t *target_origin;
static bool changing;	   // choosing a code from the open controls page
static bool turning_on;	   // that code is the first one, and turns the controls on
static bool recovery_held; // power_hold_screen_on() is ours
static uint32_t recovery_since;

// Pages behind the gate that are screens of their own.
#define PROTECTED_MAX 4
static lv_obj_t *protected_screens[PROTECTED_MAX];
static int protected_count;
static bool pass;		   // the right code was given for them, and nothing has locked since
static bool action_opened; // the last open() put something up over an ordinary page

static void show_view(view_t which);
static void paint_pad(void);

static int entry_length(void) { return mode == MODE_RECOVER ? PARENTAL_RECOVERY_LEN : PARENTAL_CODE_LEN; }

static void forget_entry(void) {
	memset(entry, 0, sizeof(entry));
	lv_timer_pause(check_timer);
}

static void set_mode(pad_mode_t next, const char *text, bool error) {
	mode = next;
	forget_entry();
	if (next != MODE_CONFIRM) {
		memset(chosen, 0, sizeof(chosen));
	}
	snprintf(message, sizeof(message), "%s", text ? text : "");
	message_is_error = error;
	show_view(VIEW_PAD);
}

// Choosing a code, with the line that says what it is for.
static void start_new_code(void) { set_mode(MODE_NEW, tr("parental_choose_note"), false); }

// ---------------------------------------------------------------------------
// Locking
// ---------------------------------------------------------------------------

static bool is_protected(const lv_obj_t *screen) {
	for (int i = 0; i < protected_count; i++) {
		if (protected_screens[i] == screen) {
			return true;
		}
	}
	return false;
}

static void release_recovery_hold(void) {
	if (recovery_held) {
		recovery_held = false;
		power_hold_screen_on(false);
	}
}

// Back to an empty pad asking for the code, whatever was on the screen. What
// it is asked for stays, so that a parent who comes back carries on. Before
// there is a code there is nothing to ask for, and nothing to protect: then it
// is the page itself, with its one switch.
static void lock_gate(void) {
	parentalpage_leave();
	release_recovery_hold();
	lv_label_set_text(recovery_sheet.code, "");
	changing = false;
	turning_on = false;
	set_mode(MODE_ASK, NULL, false);
	if (!parental_code_is_set()) {
		show_view(VIEW_CONTROLS);
	}
}

// Nothing of a barred page is drawn, not even in the picture the swipe back
// takes of the page underneath.
static void show_protected(lv_obj_t *screen, bool shown) { lv_obj_set_style_opa(screen, shown ? LV_OPA_COVER : LV_OPA_TRANSP, 0); }

// `covered`: the player or the control centre is over the page. No page can be
// loaded under them, so the step back waits for watch_cb() to see them gone.
static void lock_everything(bool is_covered) {
	lv_obj_t *active = lv_screen_active();
	if (active == gate_screen) {
		lock_gate();
	} else if (is_protected(active) && parental_active()) {
		pass = false;
		show_protected(active, false);
		if (!is_covered) {
			switch_screen_return_to(settings_screen);
		}
	}
}

void parental_gate_screen_dark(void) {
	if (power_screen_is_on() || !gate_screen) {
		return; // the other end: the panel is lighting up
	}
	if (action_opened && confirm_is_open()) {
		// The factory reset questions, which are behind the code as well.
		confirm_close();
	}
	action_opened = false;
	lock_everything(player_sheet_is_open() || quickpanel_is_open());
}

static bool covered(void) {
	// The recovery code stays under the control centre: it is shown once, and
	// nothing under there can be reached that is not on screen already.
	return player_sheet_is_open() || (quickpanel_is_open() && !(lv_screen_active() == gate_screen && view == VIEW_RECOVERY));
}

static void step_back(void *unused) {
	(void)unused;
	if (is_protected(lv_screen_active()) && parental_active() && !pass) {
		back_btn_cb(NULL);
	}
}

static void watch_cb(lv_timer_t *timer) {
	(void)timer;
	bool on_gate = lv_screen_active() == gate_screen;
	if (action_opened) {
		// The question put up behind the code, on an ordinary page: gone when it
		// is answered, or when nobody has answered it for a while.
		if (confirm_is_open() && lv_display_get_inactive_time(NULL) > IDLE_LOCK_MS) {
			confirm_close();
		}
		if (!confirm_is_open()) {
			action_opened = false;
			if (!on_gate && !is_protected(lv_screen_active())) {
				lv_timer_pause(watch_timer);
				return;
			}
		}
	}
	if (covered()) {
		// Once: the pad, locked and empty, has nothing more to lose.
		if (on_gate ? parental_code_is_set() && (view != VIEW_PAD || mode != MODE_ASK || entry[0]) : pass) {
			lock_everything(true);
		}
		return;
	}
	if (on_gate ? view == VIEW_CONTROLS && parental_code_is_set() : pass) {
		if (lv_display_get_inactive_time(NULL) > IDLE_LOCK_MS) {
			lock_everything(false);
			return;
		}
	}
	if (!on_gate) {
		step_back(NULL);
		return;
	}
	if (recovery_held && lv_tick_elaps(recovery_since) > RECOVERY_HOLD_MS) {
		release_recovery_hold();
	}
	if (view == VIEW_PAD && (waiting || parental_lock_seconds() > 0)) {
		paint_pad(); // the countdown
	}
}

static void watched_loaded_cb(lv_event_t *e) {
	(void)e;
	lv_timer_resume(watch_timer);
}

static void protected_loaded_cb(lv_event_t *e) {
	lv_obj_t *screen = lv_event_get_target(e);
	bool barred = parental_active() && !pass;
	// Reached by going back to it. The page before it is where that leads, one
	// pass later: LVGL is still in the middle of loading this one.
	show_protected(screen, !barred);
	if (barred) {
		lv_async_call(step_back, NULL);
	}
}

static void unloaded_cb(lv_event_t *e) {
	lv_obj_t *left = lv_event_get_target(e);
	lv_obj_t *active = lv_screen_active();
	if (left == gate_screen) {
		lock_gate();
	} else if (!is_protected(active)) {
		pass = false;
		for (int i = 0; i < protected_count && parental_active(); i++) {
			show_protected(protected_screens[i], false);
		}
	}
	if (active != gate_screen && !is_protected(active) && !action_opened) {
		lv_timer_pause(watch_timer);
	}
}

void parental_gate_protect(lv_obj_t *screen) {
	if (protected_count >= PROTECTED_MAX) {
		fprintf(stderr, "parental: no room for another protected page\n");
		return;
	}
	protected_screens[protected_count++] = screen;
	lv_obj_add_event_cb(screen, watched_loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);
	lv_obj_add_event_cb(screen, protected_loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);
	lv_obj_add_event_cb(screen, unloaded_cb, LV_EVENT_SCREEN_UNLOADED, NULL);
}

// ---------------------------------------------------------------------------
// The way through
// ---------------------------------------------------------------------------

static void let_in(void) {
	if (!target_open) {
		changing = false;
		forget_entry();
		show_view(VIEW_CONTROLS);
		return;
	}

	void (*open)(void) = target_open;
	// The pad comes out of the history first, so that going back from what
	// opens leads to the page it was asked for on.
	switch_screen_return_to(target_origin);
	pass = true;
	open();
	if (!is_protected(lv_screen_active())) {
		pass = false;
		action_opened = true;
		lv_timer_resume(watch_timer);
	}
}

// Stores a code and shows its recovery code. The code counts from here on,
// written down or not. If the page is lost before the button is pressed -- the
// panel dark, the battery out -- nobody has a recovery code that works, so the
// next right code makes another and shows that.
static void finish_code(const char *code) {
	char recovery[PARENTAL_RECOVERY_LEN + 1];
	config_set_int(SECTION, KEY_UNREAD, 1); // parental_set_code() saves it
	if (!parental_set_code(code, recovery)) {
		config_set_int(SECTION, KEY_UNREAD, 0);
		set_mode(MODE_NEW, tr("parental_code_not_saved"), true);
		return;
	}
	if (turning_on) {
		turning_on = false;
		parental_set_active(true);
	}
	parentalsheet_words(&recovery_sheet, "parental_write_down", "parental_recovery_text", "parental_recovery_note", "parental_written_down");
	lv_label_set_text_fmt(recovery_sheet.code, "%.4s %.4s", recovery, recovery + 4);
	memset(recovery, 0, sizeof(recovery));
	forget_entry();
	memset(chosen, 0, sizeof(chosen));

	recovery_held = true;
	recovery_since = lv_tick_get();
	power_hold_screen_on(true);
	show_view(VIEW_RECOVERY);
}

static void written_down_cb(lv_event_t *e) {
	(void)e;
	config_set_int(SECTION, KEY_UNREAD, 0);
	config_save();
	lv_label_set_text(recovery_sheet.code, "");
	release_recovery_hold();
	power_notify_activity();
	bool to_controls = target_open == NULL;
	let_in();
	if (to_controls) {
		toast_success("parental_code_saved");
	}
}

static void show_wrong(void) {
	char text[sizeof(message)];
	int left = parental_tries_left();
	if (left == 1) {
		snprintf(text, sizeof(text), "%s", tr("parental_wrong_code_last"));
	} else {
		snprintf(text, sizeof(text), tr("parental_wrong_code"), left);
	}
	set_mode(mode, text, true);
}

static void check_entry(void) {
	char code[sizeof(entry)];
	memcpy(code, entry, sizeof(code));

	switch (mode) {
	case MODE_ASK:
	case MODE_RECOVER: {
		bool recovering = mode == MODE_RECOVER;
		parental_code_result_t result = recovering ? parental_check_recovery(code) : parental_check_code(code);
		if (result == PARENTAL_CODE_WRONG) {
			show_wrong();
		} else if (result == PARENTAL_CODE_LOCKED) {
			set_mode(mode, NULL, false);
		} else if (recovering) {
			start_new_code();
		} else if (config_get_int(SECTION, KEY_UNREAD, 0)) {
			finish_code(code); // the same code, a recovery code that will be read
		} else {
			let_in();
		}
		break;
	}
	case MODE_NEW:
		if (parental_code_acceptable(code)) {
			set_mode(MODE_CONFIRM, NULL, false);
			memcpy(chosen, code, sizeof(chosen));
			chosen[PARENTAL_CODE_LEN] = '\0';
		} else {
			set_mode(MODE_NEW, NULL, false);
		}
		break;
	case MODE_CONFIRM:
		if (strcmp(code, chosen) == 0) {
			finish_code(code);
		} else {
			set_mode(MODE_NEW, tr("parental_mismatch"), true);
		}
		break;
	}
	memset(code, 0, sizeof(code));
}

static void check_timer_cb(lv_timer_t *timer) {
	lv_timer_pause(timer);
	if ((int)strlen(entry) == entry_length()) {
		check_entry();
	}
}

void parental_gate(const char *title_key, void (*open)(void)) {
	if (!open) {
		return;
	}
	if (!parental_active()) {
		open();
		return;
	}
	target_title = title_key;
	target_open = open;
	target_origin = lv_screen_active();
	lock_gate();
	switch_screen(gate_screen);
}

void parental_gate_controls(void) {
	target_title = "parental_controls";
	target_open = NULL;
	target_origin = lv_screen_active();
	lock_gate();
	switch_screen(gate_screen);
}

void parental_gate_change_code(void) {
	if (lv_screen_active() != gate_screen || view != VIEW_CONTROLS) {
		return;
	}
	changing = true;
	start_new_code();
}

void parental_gate_turn_on(void) {
	parental_gate_change_code();
	turning_on = changing;
}

// ---------------------------------------------------------------------------
// The pad
// ---------------------------------------------------------------------------

// A red that reads on the page in either theme.
static lv_color_t error_color(void) { return theme()->dark ? lv_color_hex(0xff8a80) : lv_color_hex(0xc01c28); }

static void paint_pad(void) {
	int seconds = parental_lock_seconds();
	bool asking = mode == MODE_ASK || mode == MODE_RECOVER;
	bool was_waiting = waiting;
	waiting = asking && seconds > 0;

	if (waiting) {
		// The wrong try that began the wait has said all it had to.
		message[0] = '\0';
		char clock[16];
		snprintf(clock, sizeof(clock), "%d:%02d", seconds / 60, seconds % 60);
		lv_label_set_text_fmt(message_label, tr("parental_try_again_in"), clock);
	} else {
		lv_label_set_text(message_label, message);
	}
	if (waiting != was_waiting || !waiting) {
		static const char *const PROMPTS[] = {
			[MODE_ASK] = "parental_enter_code",
			[MODE_RECOVER] = "parental_enter_recovery",
			[MODE_NEW] = "parental_choose_code",
			[MODE_CONFIRM] = "parental_enter_again",
		};
		lv_label_set_text(prompt_label, tr(waiting ? "parental_too_many" : PROMPTS[mode]));
	}
	lv_obj_set_style_opa(keys_box, waiting ? LV_OPA_30 : LV_OPA_COVER, 0);

	bool error = message_is_error && message[0];
	lv_obj_set_style_text_color(message_label, waiting || error ? error_color() : theme()->text_secondary, 0);

	int length = entry_length();
	int typed = (int)strlen(entry);
	lv_obj_set_style_pad_column(dots_row, length > PARENTAL_CODE_LEN ? 16 : 26, 0);
	for (int i = 0; i < PARENTAL_RECOVERY_LEN; i++) {
		lv_obj_set_hidden(dots[i], i >= length);
		lv_obj_set_style_border_color(dots[i], error ? error_color() : theme()->text_secondary, 0);
		lv_obj_set_style_bg_color(dots[i], theme()->text_primary, 0);
		lv_obj_set_style_bg_opa(dots[i], i < typed ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
	}

	lv_obj_set_hidden(forgot_key, !asking);
	const char *help = tr(mode == MODE_RECOVER ? "parental_lost_it" : "parental_forgot");
	lv_point_t size;
	lv_text_get_size(&size, help, &font_ui_22, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
	lv_obj_set_style_text_font(forgot_label, size.x > KEY_W ? &font_ui_18 : &font_ui_22, 0);
	lv_label_set_text(forgot_label, help);
}

static void refresh_theme(void) {
	paint_pad();
	lv_obj_set_style_image_recolor(recovery_sheet.glyph, theme()->accent, 0);
}

static void forgot(void) {
	if (mode == MODE_RECOVER) {
		forget_entry();
		show_view(VIEW_LOST);
	} else {
		set_mode(MODE_RECOVER, NULL, false);
	}
}

static void key_cb(lv_event_t *e) {
	if (player_sheet_drag_active() || switcher_back_drag_active()) {
		return; // a swipe that started on the key
	}
	int key = (int)(intptr_t)lv_event_get_user_data(e);
	if (view != VIEW_PAD || waiting) {
		return;
	}
	if (key == KEY_FORGOT) {
		forgot();
		return;
	}

	int typed = (int)strlen(entry);
	if (typed >= entry_length()) {
		return; // being looked at
	}
	if (key == KEY_DELETE) {
		if (typed > 0) {
			entry[typed - 1] = '\0';
		}
	} else {
		entry[typed++] = (char)('0' + key);
		entry[typed] = '\0';
		if (message_is_error) {
			message[0] = '\0';
		}
		if (typed == entry_length()) {
			lv_timer_reset(check_timer);
			lv_timer_resume(check_timer);
		}
	}
	paint_pad();
}

// ---------------------------------------------------------------------------
// The views
// ---------------------------------------------------------------------------

static void set_title(const char *key) {
	lv_label_set_text(title_label, tr(key));
	settingsrow_title_corner_slots(title_label, config, 0);

	// "Auf Werkseinstellungen zuruecksetzen" is longer than the smallest size a
	// heading steps down to by itself.
	static lv_font_t *const SMALLER[] = {&font_ui_22, &font_ui_20};
	int width = lv_obj_get_style_width(title_label, LV_PART_MAIN);
	for (size_t i = 0; i < sizeof(SMALLER) / sizeof(SMALLER[0]); i++) {
		lv_point_t size;
		lv_text_get_size(&size, tr(key), lv_obj_get_style_text_font(title_label, LV_PART_MAIN), 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
		if (size.x <= width) {
			break;
		}
		lv_obj_set_style_text_font(title_label, SMALLER[i], 0);
	}
	int height = lv_font_get_line_height(lv_obj_get_style_text_font(title_label, LV_PART_MAIN));
	lv_obj_set_height(title_label, height);
	// Centred on the chevron beside it, whatever the size came to.
	lv_obj_set_y(title_label, config->top_bar_height + config->padding + (56 - height) / 2 + 2);
}

static void show_lost(void) {
	static const char *const TEXTS[] = {"parental_lost_text", "parental_lost_step_1", "parental_lost_step_2", "parental_lost_step_3", "parental_lost_step_4", "parental_lost_note"};
	for (size_t i = 0; i < sizeof(TEXTS) / sizeof(TEXTS[0]); i++) {
		lv_label_set_text(lost_labels[i], tr(TEXTS[i]));
	}
	lv_label_set_text(lost_back_label, tr("parental_back"));
	lv_obj_scroll_to_y(lost_body, 0, LV_ANIM_OFF);
}

static void show_view(view_t which) {
	view = which;
	for (int i = 0; i < VIEW_COUNT; i++) {
		lv_obj_set_hidden(views[i], i != (int)which);
	}

	// The recovery code is left by its button and nothing else.
	lv_obj_set_hidden(title_label, which == VIEW_RECOVERY);
	back_btn_hide_on_screen(gate_screen, which == VIEW_RECOVERY);

	switch (which) {
	case VIEW_PAD:
		set_title(mode == MODE_RECOVER ? "parental_forgot_title" : mode == MODE_NEW || mode == MODE_CONFIRM ? "parental_new_code" : target_title ? target_title : "parental_controls");
		waiting = false;
		paint_pad();
		break;
	case VIEW_LOST:
		set_title("parental_lost_title");
		show_lost();
		break;
	case VIEW_CONTROLS:
		set_title("parental_controls");
		parentalpage_show();
		break;
	default:
		break;
	}
}

static bool back_stays(void) { return view == VIEW_RECOVERY || view == VIEW_LOST || (view == VIEW_PAD && (mode == MODE_RECOVER || changing)); }

static bool back_guard(void) {
	if (!back_stays()) {
		return false; // leaves, which locks
	}
	if (view == VIEW_RECOVERY) {
		return true;
	}
	if (changing) {
		changing = false;
		turning_on = false;
		forget_entry();
		memset(chosen, 0, sizeof(chosen));
		show_view(VIEW_CONTROLS);
	} else {
		set_mode(MODE_ASK, NULL, false);
	}
	return true;
}

static void lost_back_cb(lv_event_t *e) {
	(void)e;
	set_mode(MODE_ASK, NULL, false);
}

static lv_obj_t *add_text(lv_obj_t *parent, const lv_font_t *font, lv_style_t *style, lv_text_align_t align) {
	lv_obj_t *label = lv_label_create(parent);
	lv_label_set_text(label, "");
	lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
	lv_obj_set_width(label, lv_pct(100));
	lv_obj_add_style(label, style, 0);
	lv_obj_set_style_text_font(label, font, 0);
	lv_obj_set_style_text_align(label, align, 0);
	return label;
}

static lv_obj_t *add_box(lv_obj_t *parent) {
	lv_obj_t *box = lv_obj_create(parent);
	lv_obj_set_style_bg_opa(box, LV_OPA_TRANSP, 0);
	lv_obj_set_style_border_width(box, 0, 0);
	lv_obj_set_style_radius(box, 0, 0);
	lv_obj_set_style_pad_all(box, 0, 0);
	lv_obj_set_scrollable(box, false);
	return box;
}

static lv_obj_t *add_view(view_t which, int top) {
	lv_obj_t *box = add_box(gate_screen);
	lv_obj_set_size(box, lv_pct(100), (int32_t)config->screen_height - top);
	lv_obj_align(box, LV_ALIGN_TOP_LEFT, 0, top);
	views[which] = box;
	return box;
}

static lv_obj_t *add_key(int key, int col, int row, int height) {
	bool digit = key <= 9;
	lv_obj_t *btn = lv_btn_create(keys_box);
	lv_obj_set_size(btn, KEY_W, height);
	lv_obj_set_pos(btn, col * (KEY_W + KEY_GAP_X), row * (height + KEY_GAP_Y));
	lv_obj_add_style(btn, &theme_style_card, 0);
	if (!digit) {
		lv_obj_set_style_bg_opa(btn, LV_OPA_TRANSP, 0);
	}
	lv_obj_add_style(btn, &theme_style_card_pressed, LV_STATE_PRESSED);
	lv_obj_set_style_radius(btn, LV_RADIUS_CIRCLE, 0);
	lv_obj_set_style_border_width(btn, 0, 0);
	lv_obj_set_style_shadow_width(btn, 0, 0);
	lv_obj_set_style_pad_all(btn, 0, 0);
	lv_obj_set_event_bubble(btn, true); // the swipe back can start on a key
	lv_obj_add_event_cb(btn, key_cb, LV_EVENT_CLICKED, (void *)(intptr_t)key);
	return btn;
}

static void build_pad(int top) {
	lv_obj_t *box = add_view(VIEW_PAD, top);
	switcher_attach_back_gesture(box);

	int height = (int)config->screen_height - top;
	int key_h = (height - PAD_HEAD_H - PAD_BOTTOM - (PAD_ROWS - 1) * KEY_GAP_Y) / PAD_ROWS;
	if (key_h > KEY_H) {
		key_h = KEY_H;
	}

	lv_obj_t *head = add_box(box);
	lv_obj_set_size(head, (int32_t)config->screen_width - 60, LV_SIZE_CONTENT);
	lv_obj_align(head, LV_ALIGN_TOP_MID, 0, 4);
	lv_obj_set_clickable(head, false);
	lv_obj_set_flex_flow(head, LV_FLEX_FLOW_COLUMN);
	prompt_label = add_text(head, &font_ui_24, &theme_style_text, LV_TEXT_ALIGN_CENTER);

	dots_row = add_box(head);
	lv_obj_set_size(dots_row, lv_pct(100), LV_SIZE_CONTENT);
	lv_obj_set_style_pad_top(dots_row, 24, 0);
	lv_obj_set_style_pad_bottom(dots_row, 14, 0);
	lv_obj_set_clickable(dots_row, false);
	lv_obj_set_flex_flow(dots_row, LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(dots_row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
	for (int i = 0; i < PARENTAL_RECOVERY_LEN; i++) {
		dots[i] = add_box(dots_row);
		lv_obj_set_size(dots[i], DOT_SIZE, DOT_SIZE);
		lv_obj_set_style_radius(dots[i], LV_RADIUS_CIRCLE, 0);
		lv_obj_set_style_border_width(dots[i], 2, 0);
		lv_obj_set_clickable(dots[i], false);
	}
	message_label = add_text(head, &font_ui_20, &theme_style_text_dim, LV_TEXT_ALIGN_CENTER);

	keys_box = add_box(box);
	lv_obj_set_size(keys_box, PAD_COLS * KEY_W + (PAD_COLS - 1) * KEY_GAP_X, PAD_ROWS * key_h + (PAD_ROWS - 1) * KEY_GAP_Y);
	lv_obj_align(keys_box, LV_ALIGN_BOTTOM_MID, 0, -PAD_BOTTOM);
	lv_obj_set_event_bubble(keys_box, true);

	for (int digit = 0; digit <= 9; digit++) {
		int col = digit ? (digit - 1) % 3 : 1;
		int row = digit ? (digit - 1) / 3 : 3;
		lv_obj_t *label = lv_label_create(add_key(digit, col, row, key_h));
		lv_label_set_text_fmt(label, "%d", digit);
		lv_obj_add_style(label, &theme_style_text, 0);
		lv_obj_set_style_text_font(label, &font_ui_32, 0);
		lv_obj_center(label);
	}

	forgot_key = add_key(KEY_FORGOT, 0, 3, key_h);
	forgot_label = add_text(forgot_key, &font_ui_22, &theme_style_text, LV_TEXT_ALIGN_CENTER);
	lv_label_set_long_mode(forgot_label, LV_LABEL_LONG_CLIP); // one line: "Vergessen?" must not lose its mark
	lv_obj_center(forgot_label);

	lv_obj_t *arrow = lv_image_create(add_key(KEY_DELETE, 2, 3, key_h));
	lv_image_set_src(arrow, &icon_delete);
	lv_obj_add_style(arrow, &theme_style_icon, 0);
	lv_obj_center(arrow);
}

static void build_lost(int top) {
	lv_obj_t *box = add_view(VIEW_LOST, top);
	lv_obj_set_style_pad_hor(box, 21, 0);
	lv_obj_set_style_pad_bottom(box, PAD_BOTTOM, 0);
	lv_obj_set_style_pad_row(box, 18, 0);
	lv_obj_set_flex_flow(box, LV_FLEX_FLOW_COLUMN);
	switcher_attach_back_gesture(box);

	lost_body = add_box(box);
	lv_obj_set_width(lost_body, lv_pct(100));
	lv_obj_set_flex_grow(lost_body, 1);
	lv_obj_set_style_pad_top(lost_body, 4, 0);
	lv_obj_set_style_pad_row(lost_body, 18, 0);
	lv_obj_set_scrollable(lost_body, true);
	lv_obj_set_scroll_dir(lost_body, LV_DIR_VER);
	lv_obj_set_flex_flow(lost_body, LV_FLEX_FLOW_COLUMN);
	switcher_attach_back_gesture(lost_body);

	lost_labels[0] = add_text(lost_body, &font_ui_22, &theme_style_text, LV_TEXT_ALIGN_LEFT);

	lv_obj_t *card = lv_obj_create(lost_body);
	lv_obj_set_size(card, lv_pct(100), LV_SIZE_CONTENT);
	lv_obj_add_style(card, &theme_style_card, 0);
	lv_obj_set_style_radius(card, 12, 0);
	lv_obj_set_style_border_width(card, 0, 0);
	lv_obj_set_style_shadow_width(card, 0, 0);
	lv_obj_set_style_pad_all(card, 20, 0);
	lv_obj_set_style_pad_row(card, 14, 0);
	lv_obj_set_scrollable(card, false);
	lv_obj_set_event_bubble(card, true);
	lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
	for (int i = 1; i <= 4; i++) {
		lost_labels[i] = add_text(card, &font_ui_22, &theme_style_text, LV_TEXT_ALIGN_LEFT);
	}
	lost_labels[5] = add_text(lost_body, &font_ui_22, &theme_style_text_dim, LV_TEXT_ALIGN_LEFT);

	parentalsheet_button(box, false, lost_back_cb, &lost_back_label);
}

void parental_gate_init(gui_config_t *cfg) {
	config = cfg;
	check_timer = lv_timer_create(check_timer_cb, CHECK_DELAY_MS, NULL);
	lv_timer_pause(check_timer);
	watch_timer = lv_timer_create(watch_cb, WATCH_MS, NULL);
	lv_timer_pause(watch_timer);

	gate_screen = lv_obj_create(NULL);
	views[VIEW_CONTROLS] = settingsrow_page(gate_screen, cfg, "parental_controls");
	title_label = settingsrow_page_title(gate_screen);
	parentalpage_build(views[VIEW_CONTROLS]);

	int top = settingsrow_content_top(cfg);
	build_pad(top);
	build_lost(top);
	// Under the status bar, where the others keep their heading, and without
	// the swipe back.
	parentalsheet_build(&recovery_sheet, add_view(VIEW_RECOVERY, cfg->top_bar_height), &icon_parental_pencil_large, written_down_cb);

	switcher_set_back_guard(gate_screen, back_guard);
	switcher_set_back_guard_peek(gate_screen, back_stays);
	lv_obj_add_event_cb(gate_screen, watched_loaded_cb, LV_EVENT_SCREEN_LOADED, NULL);
	lv_obj_add_event_cb(gate_screen, unloaded_cb, LV_EVENT_SCREEN_UNLOADED, NULL);
	theme_register_refresh(refresh_theme);

	set_mode(MODE_ASK, NULL, false);
}

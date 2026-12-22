#ifndef PARENTAL_H
#define PARENTAL_H

#include <stdbool.h>

// Parental controls: what the child may use, and the code that decides it.
//
// This is the rules and nothing else -- no LVGL, no pages. The pages are in
// src/gui/parental, and every way into a feature asks parental_allowed().
//
// Everything lives in the [parental] section of the settings file. A file
// without that section (a new player, one that has been reset, one updated
// from plain Sonix Player) means controls on, the safe preset and the default
// code, so losing the file never leaves the player open.

typedef enum {
	PARENTAL_GAMES,		   // Gearboy and Flappy Bird
	PARENTAL_FILES,		   // the file manager
	PARENTAL_AUDIOBOOKS,
	PARENTAL_BOOKS,		   // the e-book reader
	PARENTAL_BLUETOOTH,
	PARENTAL_DAC,		   // the player as a computer's sound card
	PARENTAL_METRONOME,
	PARENTAL_SOUND_EFFECTS, // equaliser, parametric equaliser and MSEB
	PARENTAL_LINEOUT_GAIN, // both can get round the volume limit
	PARENTAL_FEATURE_COUNT,
	// For a tile or a button that no switch covers.
	PARENTAL_ALWAYS = PARENTAL_FEATURE_COUNT,
} parental_feature_t;

#define PARENTAL_DEFAULT_CODE "0000"
#define PARENTAL_CODE_LEN 4
#define PARENTAL_RECOVERY_LEN 8
#define PARENTAL_TRIES 5
#define PARENTAL_VOLUME_MIN 10
#define PARENTAL_VOLUME_DEFAULT 80

// After config_init(), before anything asks. Asked earlier, the answers are
// the safe preset's.
void parental_init(void);

// --- the rules. parental_allowed(), parental_active() and
// parental_volume_ceiling() may be called from any thread. ---

// May this be used right now? True for everything while controls are off, and
// always true for PARENTAL_ALWAYS.
bool parental_allowed(parental_feature_t feature);
bool parental_active(void);

// The highest level headphones and USB may be set to: 100 with controls off.
int parental_volume_ceiling(void);

// --- the parent's choices, as the switches show them. GUI thread only, like
// everything below. The setters save, then call the listeners. ---

bool parental_choice(parental_feature_t feature);
void parental_set_choice(parental_feature_t feature, bool on);
void parental_set_active(bool on);
int parental_volume_choice(void);
// `save` false while a slider is still moving, true when it is let go.
void parental_set_volume(int percent, bool save);

// Called after any of the above changes, for whatever has to appear, disappear
// or stop. Up to PARENTAL_LISTENERS_MAX of them; never unregistered.
#define PARENTAL_LISTENERS_MAX 12
void parental_on_change(void (*listener)(void));

// --- the code ---

typedef enum {
	PARENTAL_CODE_OK,
	PARENTAL_CODE_WRONG,  // see parental_tries_left()
	PARENTAL_CODE_LOCKED, // see parental_lock_seconds(); the try was not looked at
} parental_code_result_t;

// Still the one the player ships with? Then a right answer must lead to
// choosing a new one, and nowhere else.
bool parental_code_is_default(void);

parental_code_result_t parental_check_code(const char *code);
parental_code_result_t parental_check_recovery(const char *code);

// Tries left before the next wait: 1 once the first wait has been served,
// because from then on every wrong try brings a longer one.
int parental_tries_left(void);

// Seconds left to wait, 0 when a code can be tried. Counted on a clock nobody
// can set, and a restart begins the wait again rather than ending it.
int parental_lock_seconds(void);

// Is this a code a parent may choose: four digits, and not the default?
bool parental_code_acceptable(const char *code);

// Stores a new code and makes a new recovery code, written to `recovery` as
// eight digits. This is the only time it exists in the clear. False, with
// nothing changed, if the code is not acceptable or no random numbers can be
// had.
bool parental_set_code(const char *code, char recovery[PARENTAL_RECOVERY_LEN + 1]);

// --- the first-start page that shows the default code ---

bool parental_notice_needed(void);
void parental_notice_done(void);

#endif /* PARENTAL_H */

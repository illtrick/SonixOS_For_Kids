#include "parental.h"

#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "src/system/core/config.h"
#include "src/system/core/sha256.h"

#define SECTION "parental"

// A four-digit code has ten thousand values, so no amount of stretching hides
// it from someone holding the settings file. This only keeps it from being
// read at a glance, and costs a few milliseconds.
#define HASH_ROUNDS 2000
#define SALT_HEX_LEN 32

static const struct {
	const char *key;
	bool safe; // the safe preset
} FEATURES[PARENTAL_FEATURE_COUNT] = {
	[PARENTAL_GAMES] = {"games", false},
	[PARENTAL_FILES] = {"files", false},
	[PARENTAL_AUDIOBOOKS] = {"audiobooks", true},
	[PARENTAL_BOOKS] = {"books", true},
	[PARENTAL_BLUETOOTH] = {"bluetooth", true},
	[PARENTAL_DAC] = {"dac", true},
	[PARENTAL_METRONOME] = {"metronome", true},
	[PARENTAL_SOUND_EFFECTS] = {"sound_effects", true},
	[PARENTAL_LINEOUT_GAIN] = {"lineout_gain", false},
};

// How long each wait is, in seconds. The last one repeats.
static const int WAITS[] = {60, 120, 300, 900, 3600};
#define WAIT_COUNT ((int)(sizeof(WAITS) / sizeof(WAITS[0])))

// Read from the audio and key threads, so atomics rather than config_get():
// the config table has no lock. Bit n of `choices` is feature n.
static atomic_bool active = true;
static atomic_uint choices;
static atomic_int volume = PARENTAL_VOLUME_DEFAULT;
static atomic_bool loaded;

static void (*listeners[PARENTAL_LISTENERS_MAX])(void);
static int listener_count;

static int fails; // wrong tries in a row
static int64_t lock_until; // on now_seconds()'s clock; 0 for none

static int64_t now_seconds(void) {
	struct timespec ts;
#ifdef CLOCK_BOOTTIME
	// Counts through suspend, so a player asleep in a pocket serves its wait.
	if (clock_gettime(CLOCK_BOOTTIME, &ts) == 0) {
		return ts.tv_sec;
	}
#endif
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec;
}

static unsigned safe_preset(void) {
	unsigned bits = 0;
	for (int i = 0; i < PARENTAL_FEATURE_COUNT; i++) {
		if (FEATURES[i].safe) {
			bits |= 1u << i;
		}
	}
	return bits;
}

static int clamp_volume(int percent) {
	return percent < PARENTAL_VOLUME_MIN ? PARENTAL_VOLUME_MIN : (percent > 100 ? 100 : percent);
}

static int wait_for(int wrong) {
	if (wrong < PARENTAL_TRIES) {
		return 0;
	}
	int step = wrong - PARENTAL_TRIES;
	return WAITS[step < WAIT_COUNT ? step : WAIT_COUNT - 1];
}

void parental_init(void) {
	unsigned bits = 0;
	for (int i = 0; i < PARENTAL_FEATURE_COUNT; i++) {
		if (config_get_int(SECTION, FEATURES[i].key, FEATURES[i].safe ? 1 : 0) != 0) {
			bits |= 1u << i;
		}
	}
	atomic_store(&choices, bits);
	atomic_store(&active, config_get_int(SECTION, "active", 1) != 0);
	atomic_store(&volume, clamp_volume((int)config_get_int(SECTION, "volume", PARENTAL_VOLUME_DEFAULT)));

	fails = (int)config_get_int(SECTION, "fails", 0);
	if (fails < 0) {
		fails = 0;
	}
	// A wait that was running when the player was switched off starts over.
	lock_until = config_get_int(SECTION, "waiting", 0) ? now_seconds() + wait_for(fails) : 0;

	atomic_store(&loaded, true);
}

// ---------------------------------------------------------------------------
// The rules
// ---------------------------------------------------------------------------

bool parental_active(void) { return atomic_load(&active); }

bool parental_allowed(parental_feature_t feature) {
	if ((int)feature < 0 || feature >= PARENTAL_FEATURE_COUNT) {
		return true;
	}
	unsigned bits = atomic_load(&loaded) ? atomic_load(&choices) : safe_preset();
	return !parental_active() || (bits & (1u << feature)) != 0;
}

int parental_volume_ceiling(void) { return parental_active() ? atomic_load(&volume) : 100; }

// ---------------------------------------------------------------------------
// The choices
// ---------------------------------------------------------------------------

static void changed(void) {
	for (int i = 0; i < listener_count; i++) {
		listeners[i]();
	}
}

void parental_on_change(void (*listener)(void)) {
	if (!listener) {
		return;
	}
	if (listener_count >= PARENTAL_LISTENERS_MAX) {
		fprintf(stderr, "parental: no room for another listener\n");
		return;
	}
	listeners[listener_count++] = listener;
}

bool parental_choice(parental_feature_t feature) {
	if ((int)feature < 0 || feature >= PARENTAL_FEATURE_COUNT) {
		return true;
	}
	return (atomic_load(&choices) & (1u << feature)) != 0;
}

void parental_set_choice(parental_feature_t feature, bool on) {
	if ((int)feature < 0 || feature >= PARENTAL_FEATURE_COUNT) {
		return;
	}
	if (on) {
		atomic_fetch_or(&choices, 1u << feature);
	} else {
		atomic_fetch_and(&choices, ~(1u << feature));
	}
	config_set_int(SECTION, FEATURES[feature].key, on ? 1 : 0);
	config_save();
	changed();
}

void parental_set_active(bool on) {
	atomic_store(&active, on);
	config_set_int(SECTION, "active", on ? 1 : 0);
	config_save();
	changed();
}

int parental_volume_choice(void) { return atomic_load(&volume); }

void parental_set_volume(int percent, bool save) {
	percent = clamp_volume(percent);
	atomic_store(&volume, percent);
	config_set_int(SECTION, "volume", percent);
	if (save) {
		config_save();
	}
	changed();
}

// ---------------------------------------------------------------------------
// The code
// ---------------------------------------------------------------------------

static bool random_bytes(unsigned char *out, size_t len) {
	FILE *f = fopen("/dev/urandom", "rb");
	if (!f) {
		return false;
	}
	bool ok = fread(out, 1, len, f) == len;
	fclose(f);
	return ok;
}

static bool digits_only(const char *text, size_t len) {
	if (!text || strlen(text) != len) {
		return false;
	}
	for (size_t i = 0; i < len; i++) {
		if (text[i] < '0' || text[i] > '9') {
			return false;
		}
	}
	return true;
}

static void hash_code(const char *salt, const char *code, char out[SHA256_HEX_LEN]) {
	sha256_ctx c;
	sha256_init(&c);
	sha256_update(&c, salt, strlen(salt));
	sha256_update(&c, code, strlen(code));
	sha256_final_hex(&c, out);
	for (int i = 0; i < HASH_ROUNDS; i++) {
		char previous[SHA256_HEX_LEN];
		memcpy(previous, out, sizeof(previous));
		sha256_init(&c);
		sha256_update(&c, previous, SHA256_HEX_LEN - 1);
		sha256_update(&c, salt, strlen(salt));
		sha256_final_hex(&c, out);
	}
}

// A code is stored as "salt:hash".
static bool stored_matches(const char *key, const char *code) {
	const char *stored = config_get(SECTION, key, "");
	if (strlen(stored) != SALT_HEX_LEN + 1 + SHA256_HEX_LEN - 1 || stored[SALT_HEX_LEN] != ':') {
		return false;
	}
	char salt[SALT_HEX_LEN + 1];
	memcpy(salt, stored, SALT_HEX_LEN);
	salt[SALT_HEX_LEN] = '\0';

	char hash[SHA256_HEX_LEN];
	hash_code(salt, code, hash);
	return strcmp(hash, stored + SALT_HEX_LEN + 1) == 0;
}

static void store_code(const char *key, const unsigned char salt_bytes[SALT_HEX_LEN / 2], const char *code) {
	char value[SALT_HEX_LEN + 1 + SHA256_HEX_LEN];
	for (int i = 0; i < SALT_HEX_LEN / 2; i++) {
		snprintf(value + 2 * i, 3, "%02x", salt_bytes[i]);
	}
	char hash[SHA256_HEX_LEN];
	hash_code(value, code, hash);
	value[SALT_HEX_LEN] = ':';
	memcpy(value + SALT_HEX_LEN + 1, hash, SHA256_HEX_LEN);
	config_set(SECTION, key, value);
}

bool parental_code_is_default(void) { return config_get(SECTION, "code", "")[0] == '\0'; }

int parental_lock_seconds(void) {
	if (!lock_until) {
		return 0;
	}
	int64_t left = lock_until - now_seconds();
	if (left > 0) {
		return (int)left;
	}
	lock_until = 0;
	config_set_int(SECTION, "waiting", 0);
	config_save();
	return 0;
}

int parental_tries_left(void) {
	int left = PARENTAL_TRIES - fails;
	return left > 0 ? left : 1;
}

static void set_fails(int count) {
	int wait = wait_for(count);
	fails = count;
	lock_until = wait ? now_seconds() + wait : 0;
	config_set_int(SECTION, "fails", fails);
	config_set_int(SECTION, "waiting", wait ? 1 : 0);
	// Saved on every wrong try, or pulling the power would buy five more.
	config_save();
}

static parental_code_result_t judge(bool right) {
	if (right) {
		if (fails) {
			set_fails(0);
		}
		return PARENTAL_CODE_OK;
	}
	// Past the last step the wait no longer grows, so neither does the count.
	int most = PARENTAL_TRIES + WAIT_COUNT;
	set_fails(fails < most ? fails + 1 : most);
	return PARENTAL_CODE_WRONG;
}

parental_code_result_t parental_check_code(const char *code) {
	if (parental_lock_seconds() > 0) {
		return PARENTAL_CODE_LOCKED;
	}
	if (parental_code_is_default()) {
		return judge(code && strcmp(code, PARENTAL_DEFAULT_CODE) == 0);
	}
	return judge(digits_only(code, PARENTAL_CODE_LEN) && stored_matches("code", code));
}

parental_code_result_t parental_check_recovery(const char *code) {
	if (parental_lock_seconds() > 0) {
		return PARENTAL_CODE_LOCKED;
	}
	return judge(digits_only(code, PARENTAL_RECOVERY_LEN) && stored_matches("recovery", code));
}

bool parental_code_acceptable(const char *code) {
	return digits_only(code, PARENTAL_CODE_LEN) && strcmp(code, PARENTAL_DEFAULT_CODE) != 0;
}

bool parental_set_code(const char *code, char recovery[PARENTAL_RECOVERY_LEN + 1]) {
	if (!parental_code_acceptable(code)) {
		return false;
	}

	unsigned char salts[2][SALT_HEX_LEN / 2];
	if (!random_bytes(salts[0], sizeof(salts))) {
		fprintf(stderr, "parental: no random numbers, the code is unchanged\n");
		return false;
	}
	char digits[PARENTAL_RECOVERY_LEN + 1];
	for (int i = 0; i < PARENTAL_RECOVERY_LEN;) {
		unsigned char b;
		if (!random_bytes(&b, 1)) {
			return false;
		}
		// 250 is the last multiple of ten a byte holds; the rest are thrown
		// back so that every digit is as likely as the next.
		if (b < 250) {
			digits[i++] = (char)('0' + b % 10);
		}
	}
	digits[PARENTAL_RECOVERY_LEN] = '\0';

	char old_code[128], old_recovery[128];
	snprintf(old_code, sizeof(old_code), "%s", config_get(SECTION, "code", ""));
	snprintf(old_recovery, sizeof(old_recovery), "%s", config_get(SECTION, "recovery", ""));

	store_code("code", salts[0], code);
	store_code("recovery", salts[1], digits);
	set_fails(0);
	// A full table drops what it is given and a full disk does not save it. A
	// parent told that the code is changed has to have a code that works.
	if (!stored_matches("code", code) || !stored_matches("recovery", digits) || !config_save()) {
		fprintf(stderr, "parental: the code could not be stored, it is unchanged\n");
		config_set(SECTION, "code", old_code);
		config_set(SECTION, "recovery", old_recovery);
		config_save();
		return false;
	}
	memcpy(recovery, digits, sizeof(digits));
	return true;
}

// ---------------------------------------------------------------------------
// The first-start page
// ---------------------------------------------------------------------------

// Not once a code has been chosen: there is no default left to show.
bool parental_notice_needed(void) {
	return parental_code_is_default() && config_get_int(SECTION, "notice_seen", 0) == 0;
}

void parental_notice_done(void) {
	config_set_int(SECTION, "notice_seen", 1);
	config_save();
}

// The parental rules, on their own. From sonix-player/:
//   make test-parental
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "src/system/core/config.h"
#include "src/system/parental/parental.h"

static int failed;
#define CHECK(x) ((x) ? (void)0 : (void)(failed++, printf("FAILED line %d: %s\n", __LINE__, #x)))

// The clock the waits are counted on, ours to move.
static time_t fake_now = 1000;
int clock_gettime(clockid_t id, struct timespec *ts) {
	(void)id;
	ts->tv_sec = fake_now;
	ts->tv_nsec = 0;
	return 0;
}

static int calls;
static void listener(void) { calls++; }

int main(void) {
	char path[] = "/tmp/parental_testXXXXXX";
	close(mkstemp(path));
	config_init(path);

	// A player nobody has set up: everything is allowed, before and after the
	// file is read, and there is no turning it on without a code.
	CHECK(parental_allowed(PARENTAL_GAMES) && parental_volume_ceiling() == 100);
	parental_init();
	CHECK(!parental_active() && !parental_code_is_set());
	for (int i = 0; i < PARENTAL_FEATURE_COUNT; i++) {
		CHECK(parental_allowed((parental_feature_t)i));
	}
	CHECK(parental_volume_ceiling() == 100);
	parental_set_active(true);
	CHECK(!parental_active());

	// The first code.
	char recovery[9] = "", second[9] = "";
	CHECK(parental_check_code("0000") == PARENTAL_CODE_WRONG && parental_check_recovery("00000000") == PARENTAL_CODE_WRONG);
	CHECK(!parental_set_code("12a4", recovery) && !parental_set_code("12345", recovery) && !parental_set_code("", recovery));
	CHECK(!parental_code_is_set());
	CHECK(parental_set_code("2580", recovery));
	CHECK(strlen(recovery) == 8 && parental_code_is_set() && !parental_active());
	parental_set_active(true);
	CHECK(parental_active());

	// What is allowed until a parent chooses.
	CHECK(!parental_allowed(PARENTAL_GAMES) && !parental_allowed(PARENTAL_FILES) && !parental_allowed(PARENTAL_LINEOUT_GAIN));
	CHECK(parental_allowed(PARENTAL_WIFI) && !parental_allowed(PARENTAL_STREAMING));
	CHECK(parental_allowed(PARENTAL_BLUETOOTH) && parental_allowed(PARENTAL_DAC) && parental_allowed(PARENTAL_ALWAYS));
	CHECK(parental_volume_ceiling() == 80);

	parental_on_change(listener);
	parental_set_choice(PARENTAL_GAMES, true);
	CHECK(calls == 1 && parental_allowed(PARENTAL_GAMES));
	parental_set_choice(PARENTAL_BOOKS, false);
	parental_set_volume(5, true);
	CHECK(parental_volume_ceiling() == PARENTAL_VOLUME_MIN);
	parental_set_volume(60, true);

	// Off: everything back, the choices kept.
	parental_set_active(false);
	CHECK(parental_allowed(PARENTAL_BOOKS) && parental_volume_ceiling() == 100);
	CHECK(!parental_choice(PARENTAL_BOOKS));
	parental_set_active(true);
	CHECK(!parental_allowed(PARENTAL_BOOKS) && parental_volume_ceiling() == 60);

	// The code.
	CHECK(parental_check_code("0000") == PARENTAL_CODE_WRONG);
	CHECK(parental_check_code("2580") == PARENTAL_CODE_OK);
	CHECK(parental_check_code("") == PARENTAL_CODE_WRONG && parental_check_code(NULL) == PARENTAL_CODE_WRONG);
	CHECK(parental_check_code("2580") == PARENTAL_CODE_OK);

	// Neither code is in the file as itself.
	char text[8192] = "";
	FILE *f = fopen(path, "r");
	text[fread(text, 1, sizeof(text) - 1, f)] = '\0';
	fclose(f);
	CHECK(!strstr(text, "= 2580") && !strstr(text, "=2580") && !strstr(text, recovery));

	// Five wrong tries, then waits that grow. The two kinds count together.
	for (int i = 0; i < 4; i++) {
		CHECK(parental_tries_left() == 5 - i);
		CHECK((i % 2 ? parental_check_code("1111") : parental_check_recovery("99999999x")) == PARENTAL_CODE_WRONG);
		CHECK(parental_lock_seconds() == 0);
	}
	CHECK(parental_check_code("1111") == PARENTAL_CODE_WRONG);
	CHECK(parental_lock_seconds() == 60);
	CHECK(parental_check_code("2580") == PARENTAL_CODE_LOCKED && parental_check_recovery(recovery) == PARENTAL_CODE_LOCKED);

	// A restart part-way through does not shorten it.
	fake_now += 50;
	CHECK(parental_lock_seconds() == 10);
	config_init(path);
	fake_now = 5; // the clock starts again with the player
	parental_init();
	CHECK(parental_active() && parental_lock_seconds() == 60);
	CHECK(parental_allowed(PARENTAL_GAMES) && !parental_allowed(PARENTAL_BOOKS) && parental_volume_ceiling() == 60);
	fake_now += 61;
	CHECK(parental_lock_seconds() == 0 && parental_tries_left() == 1);
	static const int GROWS[] = {120, 300, 900, 3600, 3600, 3600};
	for (int i = 0; i < 6; i++) {
		CHECK(parental_check_code("1111") == PARENTAL_CODE_WRONG);
		CHECK(parental_lock_seconds() == GROWS[i]);
		fake_now += GROWS[i];
	}

	// The recovery code gets in, and stops working once a new code is set.
	CHECK(parental_check_recovery(recovery) == PARENTAL_CODE_OK && parental_tries_left() == 5);
	CHECK(parental_set_code("1357", second));
	CHECK(strcmp(recovery, second) != 0);
	CHECK(parental_check_recovery(recovery) == PARENTAL_CODE_WRONG && parental_check_code("2580") == PARENTAL_CODE_WRONG);
	CHECK(parental_check_code("1357") == PARENTAL_CODE_OK && parental_check_recovery(second) == PARENTAL_CODE_OK);

	unlink(path);
	printf(failed ? "%d checks failed\n" : "parental: all checks passed\n", failed);
	return failed != 0;
}

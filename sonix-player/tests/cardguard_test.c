// Links on the card that lead off it. Built with the same --wrap flags as the
// player: make test-cardguard
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "src/system/parental/cardguard.h"
#include "src/system/parental/parental.h"

static bool on = true;
bool parental_active(void) { return on; }

static int bad;
#define CHECK(what)                                                                                                    \
	do {                                                                                                               \
		if (!(what)) {                                                                                                 \
			printf("line %d: %s\n", __LINE__, #what);                                                                  \
			bad++;                                                                                                     \
		}                                                                                                              \
	} while (0)

static bool can_open(const char *path, const char *mode) {
	FILE *f = fopen(path, mode);
	if (f) {
		fclose(f);
	}
	return f != NULL;
}

int main(void) {
	char dir[] = "/tmp/cardguard_testXXXXXX";
	CHECK(mkdtemp(dir) && chdir(dir) == 0);
	mkdir("own", 0755), mkdir("card", 0755), mkdir("card/music", 0755);
	CHECK(can_open("own/config", "w"));
	char root[200];
	snprintf(root, sizeof(root), "%s/card", dir);
	cardguard_add_root(root);
	cardguard_add_root("card/"); // a relative name for it, as the simulator has

	CHECK(symlink("../own/config", "card/file.ini") == 0);
	CHECK(symlink("../own/new", "card/new.ini") == 0);
	CHECK(symlink("../own", "card/folder") == 0);
	CHECK(symlink("music", "card/inside") == 0);

	char path[300];
#define ON_CARD(name) (snprintf(path, sizeof(path), "%s/%s", root, name), path)
	CHECK(!can_open(ON_CARD("file.ini"), "w") && errno == EACCES);
	CHECK(!can_open(ON_CARD("file.ini"), "r"));
	CHECK(!can_open("card/file.ini", "a"));
	CHECK(!can_open(ON_CARD("new.ini"), "w"));
	CHECK(open(ON_CARD("new.ini"), O_WRONLY | O_CREAT, 0644) < 0);
	CHECK(!can_open(ON_CARD("folder/x"), "w"));
	CHECK(!can_open(ON_CARD("music/../folder/x"), "w"));
	CHECK(!can_open(ON_CARD("../own/config"), "r"));
	CHECK(unlink(ON_CARD("folder/config")) != 0);
	CHECK(remove(ON_CARD("folder/config")) != 0);
	CHECK(rename("own/config", ON_CARD("folder/moved")) != 0);
	CHECK(rename(ON_CARD("folder/config"), "own/moved") != 0);
	CHECK(mkdir(ON_CARD("folder/sub"), 0755) != 0);
	CHECK(access("own/config", F_OK) == 0 && access("own/new", F_OK) != 0);

	// Everything that stays on the card, and everything that was never on it.
	CHECK(can_open(ON_CARD("music/a.mp3"), "w"));
	CHECK(can_open(ON_CARD("inside/a.mp3"), "r"));
	CHECK(can_open(ON_CARD("inside/b.mp3"), "w"));
	int fd = open(ON_CARD("music/c"), O_WRONLY | O_CREAT, 0640);
	struct stat st;
	CHECK(fd >= 0 && fstat(fd, &st) == 0 && (st.st_mode & 0777) == 0640);
	close(fd);
	CHECK(rename(ON_CARD("music/a.mp3"), "card/music/d.mp3") == 0);
	CHECK(mkdir(ON_CARD("music/sub"), 0755) == 0 && rmdir(ON_CARD("music/sub")) == 0);
	CHECK(!can_open(ON_CARD("nothing"), "r") && errno == ENOENT);
	CHECK(can_open("own/config", "w"));
	snprintf(path, sizeof(path), "%s/card2", dir);
	CHECK(can_open(path, "w"));
	CHECK(unlink(ON_CARD("file.ini")) == 0); // the link itself may go

	on = false;
	CHECK(can_open(ON_CARD("folder/config"), "r"));

	puts(bad ? "cardguard: FAILED" : "cardguard: all checks passed");
	return bad != 0;
}

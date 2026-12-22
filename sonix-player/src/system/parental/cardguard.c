// Must match the real prototypes whatever _FILE_OFFSET_BITS makes of them.
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include "src/system/parental/cardguard.h"

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "src/system/parental/parental.h"

#define ROOTS_MAX 6

// Set up before the threads start and only read afterwards.
static char roots[ROOTS_MAX][PATH_MAX] = {"/mnt/sd_0", "/data/mnt/sd_0", "/usr/data/mnt/sd_0"};
static int root_count = 3;

void cardguard_add_root(const char *path) {
	if (!path || !path[0] || strcmp(path, "/") == 0 || root_count >= ROOTS_MAX || strlen(path) >= PATH_MAX) {
		return;
	}
	for (int i = 0; i < root_count; i++) {
		if (strcmp(roots[i], path) == 0) {
			return;
		}
	}
	strcpy(roots[root_count], path);
	size_t length = strlen(path);
	while (length > 1 && roots[root_count][length - 1] == '/') {
		roots[root_count][--length] = '\0';
	}
	root_count++;
}

static bool is_under(const char *path, const char *folder) {
	size_t length = strlen(folder);
	return strncmp(path, folder, length) == 0 && (path[length] == '/' || path[length] == '\0');
}

// `follows`: the call goes through a link in the last place too, as opening
// does and deleting or renaming does not.
static bool leaves_card(const char *path, bool follows) {
	if (!path || !parental_active()) {
		return false;
	}
	const char *root = NULL;
	for (int i = 0; i < root_count && !root; i++) {
		if (is_under(path, roots[i])) {
			root = roots[i];
		}
	}
	if (!root || strcmp(path, root) == 0) {
		return false;
	}

	int saved = errno;
	char card[PATH_MAX], real[PATH_MAX], folder[PATH_MAX];
	bool leaves = false;
	if (!realpath(root, card) || strlen(path) >= sizeof(folder)) {
		goto done; // no card: the call itself has nothing to find
	}
	if (follows && realpath(path, real)) {
		leaves = !is_under(real, card);
		goto done;
	}

	strcpy(folder, path);
	size_t length = strlen(folder);
	while (length > 1 && folder[length - 1] == '/') {
		folder[--length] = '\0';
	}
	struct stat st;
	if (follows && lstat(folder, &st) == 0 && S_ISLNK(st.st_mode)) {
		leaves = true; // to something that is not there, and would be created
		goto done;
	}
	*strrchr(folder, '/') = '\0';
	if (realpath(folder, real)) {
		leaves = !is_under(real, card);
	}
done:
	errno = saved;
	if (leaves) {
		fprintf(stderr, "cardguard: '%s' leads off the card, refused\n", path);
		errno = EACCES;
	}
	return leaves;
}

#define GUARD_FOPEN(name)                                                                                              \
	FILE *__real_##name(const char *path, const char *mode);                                                           \
	FILE *__wrap_##name(const char *path, const char *mode);                                                           \
	FILE *__wrap_##name(const char *path, const char *mode) {                                                          \
		return leaves_card(path, true) ? NULL : __real_##name(path, mode);                                             \
	}

#define GUARD_OPEN(name)                                                                                               \
	int __real_##name(const char *path, int flags, ...);                                                               \
	int __wrap_##name(const char *path, int flags, ...);                                                               \
	int __wrap_##name(const char *path, int flags, ...) {                                                              \
		mode_t mode = 0;                                                                                               \
		if (flags & (O_CREAT | __O_TMPFILE)) {                                                                         \
			va_list args;                                                                                              \
			va_start(args, flags);                                                                                     \
			mode = (mode_t)va_arg(args, int);                                                                          \
			va_end(args);                                                                                              \
		}                                                                                                              \
		return leaves_card(path, true) ? -1 : __real_##name(path, flags, mode);                                        \
	}

#define GUARD_REMOVE(name)                                                                                             \
	int __real_##name(const char *path);                                                                               \
	int __wrap_##name(const char *path);                                                                               \
	int __wrap_##name(const char *path) { return leaves_card(path, false) ? -1 : __real_##name(path); }

GUARD_FOPEN(fopen)
GUARD_FOPEN(fopen64)
GUARD_OPEN(open)
GUARD_OPEN(open64)
GUARD_REMOVE(unlink)
GUARD_REMOVE(remove)
GUARD_REMOVE(rmdir)

int __real_rename(const char *from, const char *to);
int __wrap_rename(const char *from, const char *to);
int __wrap_rename(const char *from, const char *to) {
	return leaves_card(from, false) || leaves_card(to, false) ? -1 : __real_rename(from, to);
}

int __real_mkdir(const char *path, mode_t mode);
int __wrap_mkdir(const char *path, mode_t mode);
int __wrap_mkdir(const char *path, mode_t mode) {
	return leaves_card(path, false) ? -1 : __real_mkdir(path, mode);
}

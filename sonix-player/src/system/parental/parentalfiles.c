#include "parentalfiles.h"

#include <string.h>
#include <strings.h>

#include "src/system/library/audiobookdb.h"
#include "src/system/parental/parental.h"
#include "src/system/playback/playlist.h"

bool parental_is_audiobook_path(const char *path) {
	const char *root = playlist_card_root();
	if (!path || !root || !root[0]) {
		return false;
	}
	size_t len = strlen(root);
	if (strncmp(path, root, len) != 0) {
		return false;
	}
	path += len;
	while (*path == '/') {
		path++;
	}
	// The card is exFAT or FAT32, where the case of a name does not matter.
	size_t folder = strlen(AUDIOBOOKDB_FOLDER);
	return strncasecmp(path, AUDIOBOOKDB_FOLDER, folder) == 0 && (path[folder] == '\0' || path[folder] == '/');
}

bool parental_file_blocked(const char *path) {
	if (!path || !path[0] || parental_allowed(PARENTAL_AUDIOBOOKS)) {
		return false;
	}
	// By the folder first: it answers for a book no scan has found yet, and
	// while the index is closed.
	return parental_is_audiobook_path(path) || audiobookdb_book_for_file(path, NULL, 0);
}

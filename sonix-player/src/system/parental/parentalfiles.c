#include "parentalfiles.h"

#include <string.h>
#include <strings.h>

#include "src/system/library/audiobookdb.h"
#include "src/system/parental/parental.h"
#include "src/system/playback/playlist.h"
#include "src/system/streaming/podcastcache.h"
#include "src/system/streaming/podcastdl.h"
#include "src/system/streaming/qobuzcache.h"
#include "src/system/streaming/tidalcache.h"

// True for `folder` at the root of the card, and for everything in it.
static bool in_card_folder(const char *path, const char *folder) {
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
	size_t n = strlen(folder);
	return strncasecmp(path, folder, n) == 0 && (path[n] == '\0' || path[n] == '/');
}

bool parental_is_audiobook_path(const char *path) { return in_card_folder(path, AUDIOBOOKDB_FOLDER); }

// What the streaming services keep on the card: the caches, and the episodes
// that were downloaded.
static bool is_streaming_path(const char *path) { return in_card_folder(path, PODCASTDL_FOLDER) || qobuzcache_owns(path) || tidalcache_owns(path) || podcastcache_is_episode(path); }

bool parental_folder_blocked(const char *path) {
	if (!parental_allowed(PARENTAL_AUDIOBOOKS) && parental_is_audiobook_path(path)) {
		return true;
	}
	return !parental_allowed(PARENTAL_STREAMING) && in_card_folder(path, PODCASTDL_FOLDER);
}

bool parental_file_blocked(const char *path) {
	if (!path || !path[0]) {
		return false;
	}
	if (!parental_allowed(PARENTAL_STREAMING) && is_streaming_path(path)) {
		return true;
	}
	// By the folder first: it answers for a book no scan has found yet, and
	// while the index is closed.
	return !parental_allowed(PARENTAL_AUDIOBOOKS) && (parental_is_audiobook_path(path) || audiobookdb_book_for_file(path, NULL, 0));
}

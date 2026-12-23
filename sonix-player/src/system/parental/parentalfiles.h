#ifndef PARENTALFILES_H
#define PARENTALFILES_H

#include <stdbool.h>

// Which files on the card the parental controls keep from being played: the
// audiobooks and what the streaming services left there, while those are not
// allowed. A book is a book wherever it is started from -- a queue, a playlist,
// the folder browser -- so the player asks about the file and not about the
// page.

// Is `path` the audiobooks folder of the card, or something in it?
bool parental_is_audiobook_path(const char *path);

// Is `path` a folder with nothing in it that may be played right now? For the
// folder browser, which leaves it out.
bool parental_folder_blocked(const char *path);

// May `path` not be played right now? False for everything while both are
// allowed.
bool parental_file_blocked(const char *path);

#endif /* PARENTALFILES_H */

#ifndef PARENTALFILES_H
#define PARENTALFILES_H

#include <stdbool.h>

// Which files on the card the parental controls keep from being played: the
// audiobooks, while those are not allowed. A book is a book wherever it is
// started from -- a queue, a playlist, the folder browser -- so the player asks
// about the file and not about the page.

// Is `path` the audiobooks folder of the card, or something in it?
bool parental_is_audiobook_path(const char *path);

// May `path` not be played right now? False for everything while audiobooks are
// allowed.
bool parental_file_blocked(const char *path);

#endif /* PARENTALFILES_H */

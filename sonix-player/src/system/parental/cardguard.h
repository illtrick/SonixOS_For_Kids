#ifndef CARDGUARD_H
#define CARDGUARD_H

// Keeps what is on the card on the card.
//
// The player runs as root and writes to the card in many places: presets,
// playlists, databases, logs, the file manager. A card made in a computer can
// hold a link in one of them that leads into the player's own settings, and
// saving a preset would then write over the parent code. This kernel has no
// `nosymfollow` mount option, so while the parental controls are on a path
// under the card that leads anywhere else is refused with EACCES.
//
// It works on the file functions themselves (the linker's --wrap, see
// CARD_GUARD in the Makefile), so new code is covered without knowing of it.

// Another name the card's folder goes by. The device's own are known already.
void cardguard_add_root(const char *path);

#endif /* CARDGUARD_H */

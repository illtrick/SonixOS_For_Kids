#ifndef FEATURES_H
#define FEATURES_H

// What this build of the player leaves out.
//
// NET_FEATURES 0 is SonixOS For Kids: no Wi-Fi, no streaming and nothing that
// needs either. The code stays in the tree and still compiles, so that merging
// a new Sonix Player stays easy; it is the ways in that are closed. Build with
// NET=1 to get them back.
#ifndef NET_FEATURES
#define NET_FEATURES 0
#endif

#endif /* FEATURES_H */

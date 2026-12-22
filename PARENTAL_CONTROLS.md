# SonixOS For Kids

Sonix Player for the **HiBy R1** with parental controls, and without Wi-Fi,
streaming or updates over the internet.

## Install

You need a HiBy R1 charged **above 30%**, a FAT32 microSD card and `r1.upt`.
**This file is for the R1 only.** The player does not check, and it must never
go on an R3 Pro II.

1. Copy `r1.upt` to the root of the microSD card, not into a folder.
2. Put the card in the player and start the update:
   - from HiBy's firmware: its own firmware update from the card;
   - from Sonix Player: Settings > System > Update firmware > From SD card;
   - from SonixOS For Kids: Settings > System > Update firmware. It asks for
     the parent code.
3. Wait for "Upgrading...", then "Succeeded". It restarts by itself.
4. **Delete `r1.upt` from the card** before you hand the player over.

Updating keeps your settings, code and choices.

## First start

After the language and the clock, the player says that parental controls are on.
**The first code is `0000`.** Go straight to Settings > Parental controls, enter
it, and choose your own. Write down the 8-digit recovery code it shows: it is
shown only once.

## What you can switch

| | At first |
|---|---|
| Games, File manager, Line out and gain | off |
| Audiobooks, Books, Bluetooth, USB DAC, Metronome, Sound effects | on |
| Loudest volume (headphones and USB, not Bluetooth) | 80% |

Whatever is off disappears from the player. Updates, factory reset and
developer options always ask for the code. After five wrong codes the player
waits a minute, then longer each time, up to an hour. Restarting starts the wait
again.

## Forgotten code

On the code page, tap **Forgot?** and enter the recovery code. You choose a new
code and get a new recovery code.

If you have lost both, install HiBy's own R1 firmware (card in, turn the player
on holding Volume up), run a factory reset in HiBy's settings, and install
SonixOS For Kids again. This erases settings and Bluetooth pairings, not the
music on the card.

## What it cannot stop

- Someone who puts firmware on the card and holds Volume up at power-on can
  replace the whole system, and the controls with it.
- The card can be read and changed in a computer.
- With the file manager on, anything on the card can be deleted or moved, and
  text files opened.
- Bluetooth headphones have their own volume, which the limit does not cover.

## Building

As in the [README](README.md), with networking left out unless you ask for it:

```bash
cd sonix-player && make target             # NET=1 make target: with networking
cd ../sonix-packer && ./sonix_firmware_packer.sh --strip-debug-tools
```

Use the same `NET` for both. Upstream is
[Tartarus6/sonix-player](https://github.com/Tartarus6/sonix-player).

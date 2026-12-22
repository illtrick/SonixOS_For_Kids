# SonixOS For Kids

**A kid-friendly version of [Sonix Player](https://github.com/Tartarus6/sonix-player)
for the HiBy R1 music player**, with parental controls behind a code, and
without Wi-Fi, streaming or updates over the internet.

<p>
<img src="../screenshots/kids/menu.png" width="220" alt="The main menu: Music, Audiobooks, Bluetooth, More and Settings">
<img src="../screenshots/kids/controls.png" width="220" alt="The Parental controls page, with a switch for each feature">
<img src="../screenshots/kids/limit.png" width="220" alt="The volume limit, set to 80%">
</p>

**[Download the firmware (r1.upt)](https://github.com/illtrick/SonixOS_For_Kids/raw/download/r1.upt)** · [Install](#install) · [Set it up](#set-it-up)

## The goal

A music player you can hand to a child: their music, audiobooks and books, and
nothing you did not choose. A parent decides what is on the player and how loud
it goes. Whatever is switched off disappears instead of asking to be unlocked.

The project aims to stay in step with Sonix Player, so that its improvements
can keep coming in.

## Credit

**This is Sonix Player. All credit for the player itself goes to its authors.**
The interface, the sound, the library, Bluetooth and the firmware tools are
their work; this project adds the parental controls and takes the networking
out.

- The original project: **[Tartarus6/sonix-player](https://github.com/Tartarus6/sonix-player)**
- Started by Jepl4r/M4ttia, and made by [@Tartarus6](https://github.com/Tartarus6),
  [@noisetta](https://github.com/noisetta), [@endgame47](https://github.com/endgame47),
  [@hkhrithik007](https://github.com/hkhrithik007) and the Sonix community.

If you want the full player, with streaming and Wi-Fi, or have an R3 Pro II,
use [the original](https://github.com/Tartarus6/sonix-player). Please report
problems with this version here, not to them.

This is an unofficial project, not connected with HiBy or endorsed by the Sonix
Player authors. Like Sonix Player, it is licensed under the
[GPL-3.0](../LICENSE).

## Before you start

> [!WARNING]
> **For the HiBy R1 only.** Never install it on another player: the update does
> not check. This version has been tested in a simulator and **not yet on a real
> R1**. Installing firmware is at your own risk.

You need:

- a HiBy R1, charged **above 30%**;
- a FAT32 microSD card;
- the firmware file, **[r1.upt](https://github.com/illtrick/SonixOS_For_Kids/raw/download/r1.upt)** (43 MB). The
  [download page](https://github.com/illtrick/SonixOS_For_Kids/tree/download) has
  its checksum;
- HiBy's own R1 firmware, from HiBy's website, saved on your computer in case
  you want to go back.

## Install

1. [Download r1.upt](https://github.com/illtrick/SonixOS_For_Kids/raw/download/r1.upt) and copy it to the root of the microSD card, not into a folder.
2. Put the card in the player and start the update:
   - **from HiBy's firmware**: use its firmware update from the card;
   - **from Sonix Player**: Settings > System > Update firmware > From SD card;
   - **from SonixOS For Kids**: Settings > System > Update firmware. It asks for
     the parent code.
3. Wait for "Upgrading...", then "Succeeded". The player restarts by itself.
4. **Delete `r1.upt` from the card** before you hand the player over.

Your music stays on the card. Installing a newer version later keeps your
settings, code and choices.

## Set it up

### 1. Choose the language and the clock

The player then says that parental controls are on, and shows the first code:
**`0000`**.

<p>
<img src="../screenshots/kids/language.png" width="220" alt="Choosing the language">
<img src="../screenshots/kids/notice.png" width="220" alt="The page that says parental controls are on and the code is 0000">
</p>

### 2. Open Parental controls

It is at the bottom of Settings. Enter `0000`.

<p>
<img src="../screenshots/kids/settings.png" width="220" alt="Settings, with Parental controls at the bottom">
<img src="../screenshots/kids/code.png" width="220" alt="The page asking for the parent code">
</p>

### 3. Choose your own code

You enter it twice. The player then shows an 8-digit recovery code, which is
your way back in if you forget yours. **Write it down: it is shown only once.**

<p>
<img src="../screenshots/kids/choose.png" width="220" alt="Choosing a new 4-digit code">
<img src="../screenshots/kids/recovery.png" width="220" alt="An example recovery code">
</p>

### 4. Choose what can be used

| | At first |
|---|---|
| Games | off |
| File manager | off |
| Line out and gain | off |
| Audiobooks, Books, Bluetooth, USB DAC, Metronome, Sound effects | on |
| Loudest volume, for headphones and USB | 80% |

Changes work at once. Check the volume with your child's own headphones: how
loud 80% is depends on them.

<p>
<img src="../screenshots/kids/controls.png" width="220" alt="A switch for each feature">
<img src="../screenshots/kids/limit.png" width="220" alt="The volume limit and Change code">
<img src="../screenshots/kids/system.png" width="220" alt="Update firmware and Factory reset, each with a lock">
</p>

Firmware updates, factory reset and developer options always ask for the code.
The page locks when you leave it, when the screen goes off, or after two
minutes untouched. Five wrong codes make the player wait a minute, then longer
each time, up to an hour. Restarting starts the wait again.

## If you forget the code

Tap **Forgot?** on the code page and enter the recovery code. You choose a new
code and get a new recovery code.

**Lost both?** Copy HiBy's own R1 firmware to the card, turn the player on while
holding Volume up, run a factory reset in HiBy's settings, and install SonixOS
For Kids again. This erases settings and Bluetooth pairings, not the music on
the card.

## What it cannot stop

- Someone who puts other firmware on the card and holds Volume up at power-on
  can replace the whole system, and the controls with it.
- The card can be read and changed in a computer.
- With the file manager on, anything on the card can be deleted or moved, and
  text files opened.
- Bluetooth headphones have their own volume, which the limit does not cover.

## Build it yourself

You don't have to: the [download](#before-you-start) is ready to install. If you
would rather build your own, you need Linux, or a Linux virtual machine. The
[original README](../README.md#building-for-the-device) lists the tools to
install and explains each step.

```bash
git clone --single-branch https://github.com/illtrick/SonixOS_For_Kids.git
cd SonixOS_For_Kids/sonix-player
make target
cp sonix_player sonix_launch ../sonix-packer/
```

Save HiBy's own R1 firmware in `sonix-packer/` as `r1_original.upt`, then:

```bash
cd ../sonix-packer
./sonix_firmware_packer.sh --strip-debug-tools
```

The result is `sonix-packer/r1.upt`. The first build takes a while, because it
also builds a compiler for the player. Networking is left out by default; to
keep it, put `NET=1` before both the `make` and the packer command.

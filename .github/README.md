# SonixOS For Kids

A version of [SonixOS (Sonix Player)](https://github.com/Tartarus6/sonix-player)
for the **HiBy R1** that you can hand to a child. Parental controls sit behind a
code, and there is no Wi-Fi, streaming or internet updating.

<p>
<img src="../screenshots/kids/menu.png" width="220" alt="The main menu: Music, Audiobooks, Bluetooth, More and Settings">
<img src="../screenshots/kids/controls.png" width="220" alt="The Parental controls page, with a switch for each feature">
<img src="../screenshots/kids/limit.png" width="220" alt="The volume limit, set to 80%">
</p>

**[Download r1.upt](https://github.com/illtrick/SonixOS_For_Kids/releases/latest/download/r1.upt)** · [All releases](https://github.com/illtrick/SonixOS_For_Kids/releases) · [Install](#install) · [Set it up](#set-it-up)

You choose which features your child can use and how loud the player goes.
Anything you switch off disappears from the menus.

**All credit for the player goes to the [SonixOS](https://github.com/Tartarus6/sonix-player)
authors.** This project adds the parental controls, takes out the networking, and
aims to keep up with their new versions. If you want streaming and Wi-Fi, or have
an R3 Pro II, use [the original](https://github.com/Tartarus6/sonix-player).

## Install

> [!WARNING]
> **HiBy R1 only.** The updater doesn't check which player it's on, so never
> install this on another model. You install it at your own risk.

You need an R1 charged above 30% and a FAT32 microSD card. Keep a copy of HiBy's
own R1 firmware, from their website, in case you want to go back.

1. [Download r1.upt](https://github.com/illtrick/SonixOS_For_Kids/releases/latest/download/r1.upt) and copy it to the card, outside any folder.
2. Put the card in the player and start the update:
   - **From SonixOS:** Settings > System > Update firmware > From SD card
   - **From HiBy's firmware:** use its firmware update from the card
   - **From SonixOS For Kids:** Settings > System > Update firmware, then enter your code
3. Wait for "Succeeded". The player restarts by itself.
4. Delete `r1.upt` from the card before you hand the player over.

Your music stays on the card. Later updates keep your code and settings.

Upgrading from SonixOS has been tested on a real R1. Installing straight from
HiBy's firmware hasn't been tried yet.

## Set it up

**1. Choose the language and clock.** The player then shows the first code, `0000`.

<p>
<img src="../screenshots/kids/language.png" width="220" alt="Choosing the language">
<img src="../screenshots/kids/notice.png" width="220" alt="The page that says parental controls are on and the code is 0000">
</p>

**2. Open Settings > Parental controls** and enter `0000`.

<p>
<img src="../screenshots/kids/settings.png" width="220" alt="Settings, with Parental controls at the bottom">
<img src="../screenshots/kids/code.png" width="220" alt="The page asking for the parent code">
</p>

**3. Choose your own code.** You'll also get an 8-digit recovery code. Write it
down, because it's shown only once.

<p>
<img src="../screenshots/kids/choose.png" width="220" alt="Choosing a new 4-digit code">
<img src="../screenshots/kids/recovery.png" width="220" alt="An example recovery code">
</p>

**4. Choose what your child can use.** Changes work right away.

| Feature | To begin with |
|---|---|
| Games, file manager, line out and gain | Off |
| Audiobooks, books, Bluetooth, USB DAC, metronome, sound effects | On |
| Loudest volume, for headphones and USB | 80% |

Try the volume with your child's own headphones, since 80% is louder on some than
on others. Bluetooth headphones have their own volume, which the limit doesn't
cover.

Updating firmware, factory reset and developer options always need the code.
After five wrong codes the player makes you wait, and the wait grows each time.

## If you forget the code

Tap **Forgot?** and enter the recovery code. You'll choose a new code and get a
new recovery code.

If you've lost both, copy HiBy's own R1 firmware to the card and hold Volume up
while turning the player on. Then run a factory reset in HiBy's settings and
install SonixOS For Kids again. You'll lose settings and Bluetooth pairings, but
not the music on the card.

## What it can't stop

- Anyone who puts other firmware on the card and holds Volume up while turning the
  player on can replace the whole system, including the controls.
- The card can be read and changed in a computer.
- If you switch the file manager on, your child can delete or move anything on the
  card and open text files.

## Help and credits

Please [report problems here](https://github.com/illtrick/SonixOS_For_Kids/issues),
not to the SonixOS authors.

SonixOS was started by Jepl4r/M4ttia and made by
[@Tartarus6](https://github.com/Tartarus6), [@noisetta](https://github.com/noisetta),
[@endgame47](https://github.com/endgame47), [@hkhrithik007](https://github.com/hkhrithik007)
and the Sonix community. This version is unofficial and isn't endorsed by them or by
HiBy. The source code is licensed under the [GPL-3.0](../LICENSE).

<details>
<summary><b>Build it yourself (optional)</b></summary>

You need Linux, or a Linux virtual machine. The
[original README](../README.md#building-for-the-device) lists the tools to install.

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

The result is `sonix-packer/r1.upt`. The first build is slow because it also builds
a compiler for the player. To keep the networking in, put `NET=1` before both the
`make` and the packer command.

</details>

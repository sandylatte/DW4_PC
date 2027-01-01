# Digimon World 4 with friends: setup guide

**Draft.** Nobody has followed the Windows or Mac steps yet, so tell your host if something doesn't match what you see. Linux was tested on one PC.

Do the setup once, before game night. Allow about 30 minutes.

## What you need

- Your own copy of Digimon World 4, **US GameCube version**, as a disc image (`.iso`, `.gcm` or `.rvz`).
- The join file your host sent you. It is made for you and its key works once, so don't share it.
- One of these:

| Computer | Works? | Your join file |
|---|---|---|
| Windows 10 or 11, 64-bit | Yes, the game is made for it | `Join Digimon World 4.cmd` |
| Linux PC (Intel or AMD) | Yes, through Proton | `join-digimon-world-4.sh` |
| Mac with macOS 13.3 or newer (Apple or Intel) | **New and untested.** Ask your host for the separate Mac app | `join-digimon-world-4.sh` |

All of them use Tailscale, a private connection to your host. You don't need an account. If you already use Tailscale for something else, tell your host first.

## Windows

**Install the game**

1. Download [DW4_PC-1.3.0-windows-x64.zip](https://github.com/pedroafabri/DW4_PC/releases/tag/v1.3.0). It is under **Assets**. Don't take **Source code**.
2. Right-click the zip, choose **Extract All** and pick a new folder, such as `C:\Games\DW4_PC`. Don't use Program Files: the game keeps your save in its folder.
3. Copy your disc image and your join file into that folder, next to `DW4_PC.exe`.
4. Double-click `DW4_PC.exe`. The app is unsigned. If Windows warns you and you cannot verify the source, stop and check with your host.
5. Press **Start Game**. Check that you see a picture and hear sound, and that your controller works.
6. Press **F1**, open **Updates** and turn **Automatic updates** off. Everyone needs version 1.3.0. Close the game.

**Join**

1. Wait until your host says they are ready.
2. Double-click **Join Digimon World 4**. If Windows asks whether to run it, choose **Run**.
3. The first time, it downloads and installs Tailscale (about 170 MB). When Windows asks for permission, choose **Yes** only if the publisher is **Tailscale Inc.**
4. The game should open and join automatically. Next time, the same double-click goes straight to the game.

## Linux

**Install the two helpers**

1. Install Tailscale with the steps for your system on [its Linux page](https://tailscale.com/download/linux). Skip the sign-in step.
2. Install umu-launcher, which runs Windows games through Proton:
   - **Arch, CachyOS, EndeavourOS:** `sudo pacman -S umu-launcher`
   - **Nobara:** `sudo dnf install umu-launcher`
   - **Fedora:** download the `.x86_64.rpm` for your version from [its releases](https://github.com/Open-Wine-Components/umu-launcher/releases/latest) and open it.
   - **Ubuntu 24.04 or newer, Debian 12 or 13:** from the same page, download both `.deb` files for your version (`umu-launcher` and `python3-umu-launcher`, amd64) and install them together.

**Install the game**

1. Download [DW4_PC-1.3.0-windows-x64.zip](https://github.com/pedroafabri/DW4_PC/releases/tag/v1.3.0) and extract it to its own folder, such as `~/Games/DW4_PC`.
2. Copy your disc image and your join file into that folder.
3. Open a terminal in that folder and test the game on its own:

   ```bash
   bash join-digimon-world-4.sh solo
   ```

   The first start downloads Proton, which is large. Check the picture, sound and controller, then close the game.

**Join**

When your host is ready, run this in the same folder. The first time, it may ask for your computer's password.

```bash
bash join-digimon-world-4.sh
```

The file also turns off anti-aliasing at every start, because it can give a black window on Linux.

## Mac

Your host sends you `DW4_PC-1.3.0-macos.zip`. This Mac version isn't on the game's website.

**Install the game**

1. Make a new folder, such as `Games/DW4` in your home folder. Put the unzipped **DW4_PC** app, your disc image and your join file in it.
2. Double-click **DW4_PC**. macOS says it can't check the app, because it isn't signed by a registered Apple developer. Choose **Done**, not **Move to Trash**.
3. Open **System Settings**, then **Privacy & Security**. Scroll down to the message about DW4_PC and choose **Open Anyway**. You do this once.
4. The game asks for your disc image. Choose **Disc image...** and pick it. If macOS asks whether DW4_PC may use a folder, allow it.
5. Play for a few minutes. Check the picture, sound and controller, then close the game.

**If something is wrong,** tell your host before you go on: which Mac you have, which macOS version, and a photo of what you see. Don't use your join file yet, because its key works once.

**Connect and join**

1. Download [Tailscale for Mac](https://pkgs.tailscale.com/stable/Tailscale-latest-macos.pkg), install it and open it. Check each permission before accepting. Don't sign in.
2. Wait until your host says they are ready.
3. Open **Terminal**. Type `bash`, then a space, drag `join-digimon-world-4.sh` from your game folder into the window and press Return.
4. The game should open and join automatically. Do steps 2 and 3 again each time you play.

Your save and settings are in `Library/Application Support/DW4_PC` in your home folder, so a newer version of the app keeps them.

## Your save

- At the character select, you have your own slot: B, C or D.
- Save in the save room. When you stop, choose **F1 > Online > LAN game > Leave the LAN game** before you close the game. That puts your save back on your own computer.
- Guests leave first, the host last.
- **If your game crashes, tell your host before you play again.** If your host enabled backups, ask for your latest `.gci` file. In the game, press F1, open **Saves**, choose **Import a GameCube save** and pick it.
- Take a short break every hour: everyone saves, leaves and joins again.

## If joining fails

| You see | Do this |
|---|---|
| Nobody is hosting | Wait until your host says they are ready, then try again |
| Joining failed, the key works once | Ask your host for a new file |
| Can't see your host | Tell your host. Their PC may be off |
| Your game is older, or another version | Windows and Linux: get version 1.3.0 again and turn automatic updates off. Mac: ask your host for a new app |
| Different game data | Your disc image isn't the US GameCube version, or you use mods |

## Smooth picture

- Press F1, open **Settings**, and turn on **Smooth motion**.
- Set **Frame limit** to your monitor's rate, such as 120. The game itself always runs at 60.

## Getting stronger without homework

- [Player wiki](https://dekirai.crygod.de/dw4online/wiki): first steps, techniques and how to unlock every Digimon. It covers the original, so some details differ.
- Everything one player picks up goes to everyone, so there is no need to split loot.
- Levels up to 16 and skills up to 10 come faster than in the original game.
- The Shop Keeper by the Outside World Gate has every shop in one list.

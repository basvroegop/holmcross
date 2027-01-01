<!-- The text for a page with the downloads, such as a release on GitHub. port/setup/page.sh fills in the version, the sizes and the checksums and writes
     build/release/PAGE.md. Nothing publishes it. -->
# Holmcross @VERSION@

Holmcross is a native port of **Wild Arms** (PlayStation) for Linux and the Steam Deck, Windows, the Mac and Android. It is not an emulator: the game's
program has been put together again as source in C, and is compiled for your computer. It can have a higher resolution, widescreen, 60 pictures a second in battles, save states and larger maps, or be just as the
original was.

**There is no file of the game in these downloads.** No pictures, no music, no maps, no story. You need your own disc. What you load is Holmcross Setup, or on Android the app: it has the
source and a compiler, and builds the program on your own device, in a few minutes. It uses no network for that.

## New in 1.0.3

- **Support for [RecompLauncher](https://recomplauncher.com)**, on Windows, Linux and the Mac. The launcher can build the game from your own disc, start it, show its settings, and find its saves, logs and mods.
  Have you played Holmcross before? Under the launcher the game has a folder of its own, so it begins without your saves. To take them along, copy `card1.mcd` and `card2.mcd` into that folder, which the launcher can open for you.
- **Setup on Windows** could fail to build the game after an earlier attempt had been ended half way. That is mended.
- **The downloads have other names**, which say the version, the system and the processor. The ones for the Mac are `.zip` files now.

The game itself plays just as in 1.0.2. If that works for you and you do not use the launcher, you do not need this version.

## New in 1.0.2

- **A page "Filters"** (Settings, Screen, Filters). The CRT filter and the curved screen are there now, and new with them:
  - **Colour styles** for the whole game: Vivid, Warm, Cool, Soft, Old television, Sepia, and Black and white. "Original" is the default and changes nothing.
  - **Your own adjustments** on top of a style: brightness, contrast, saturation, gamma and colour temperature. You see the game change while you choose.

  Old television goes well with the CRT filter. The French, German, Italian and Spanish words of this page have not been proofread yet either.

Your saves, save states and settings of an earlier version stay as they are.

## New in 1.0.1

- **European discs.** The game plays from your own European disc, in its language: English, French, German, Italian or Spanish. That one disc is enough. All five have been tested, but nobody has played one from beginning to end yet.
- **Menus in French, German, Italian and Spanish.** Holmcross's own menus are in the language of your disc, and Setup and the Android app in that of your system.
  **These translations are machine-made and have not been proofread by native speakers yet**, so expect some odd or wrong words. The story and the game's own menus are not affected: those are the official translations on your disc.
  **Your feedback is very welcome:** open an [issue](https://github.com/basvroegop/holmcross/issues) with the language, the text as it is now and how it should be. A screenshot helps.
- **CRT filter** (Settings, Screen, Filters): scanlines, or a whole television with its colours and glow, and a curved screen if you like.
- **Fast forward and Battle Speed** each have a choice between a button that you press once and one that you hold down.
- **Opening film without its own black bars** (Settings, Screen), as large as fits on your screen.
- **A freeze in a shop**, reported by a player at 4x speed: we have not found its cause yet. The game now helps on a text box that never opens, and keeps a file `log-standstill.txt` that says where it stood still. If it happens to you, please send us that file.

## What you need

- The image of your own disc of Wild Arms, as a `.bin` file of about 637 MB, such as `Wild Arms (USA).bin`. The **American release**, or a **European one**, which is then played in its own language: English, French, German, Italian or Spanish. `.chd` and `.iso` files do not work, nor does the Japanese release.
- Linux (64 bits, glibc 2.34 or newer, such as SteamOS 3 or Ubuntu 22.04), Windows 10 or 11 (64 bits), or a Mac with macOS 11 or newer. Or a device with Android 11 or newer and a 64-bit ARM processor, as nearly all have.
- About 1 GB of free disk while it builds, 10 MB afterwards, and 2 GB of free memory. On Android about 2 GB of free storage: the app keeps a copy of the disc image.

## Downloads

| for | file | size |
|---|---|---|
| Linux, Steam Deck | `Holmcross-@VERSION@-linux-x64.tar.gz` | @SIZE linux@ |
| Windows | `Holmcross-@VERSION@-windows-x64.zip` | @SIZE windows@ |
| Mac with Apple's chip (M1 and newer) | `Holmcross-@VERSION@-macos-arm64.zip` | @SIZE mac@ |
| Mac with an Intel chip | `Holmcross-@VERSION@-macos-x64.zip` | @SIZE mac-intel@ |
| Android | `Holmcross-@VERSION@-android-arm64.apk` | @SIZE android@ |

## Steam Deck

1. Press the Steam button, Power, **Switch to Desktop**. Load the file for Linux there, and have your disc image on the Deck or on a memory card.
2. Right-click the download, **Extract**, **Extract archive here**. Open the new folder and double-click `holmcross-setup`; if it asks, choose **Execute**.
3. Setup looks for the disc image by itself. Press **Build the game**.
4. When it is ready, press **Add to Steam**.
5. Go back with **Return to Gaming Mode** on the desktop. The game is in your library, under Non-Steam.

## Linux

As on the Steam Deck, without the first and the last step. Setup can also be started in a terminal: `./holmcross-setup`.

## Windows

1. Right-click the download, **Extract All**. Open the folder that comes out and double-click **Holmcross Setup**.
2. Windows says **"Windows protected your PC"**. It says that of every program that has no paid signature, and this one has none. Click **More info**, then **Run anyway**.
   If you want to be sure that you have the right file, compare its checksum first (see below).
3. Setup looks for the disc image by itself. Press **Build the game**, and then **Play**.

## Mac

1. Double-click the download, and open **Holmcross Setup** in the folder that comes out.
2. macOS says that Apple could not check the app: nobody has paid Apple for that. Click **Done**, not Move to Trash. Then, once:
   - macOS 15 and newer: System Settings, **Privacy & Security**, all the way down, **Open Anyway**.
   - macOS 11 to 14: right-click the app, **Open**, and **Open** once more.
3. Press **Find it** to have Setup look for the disc image, or choose it yourself. macOS asks whether Setup may look into that folder. Press **Build the game**, and then **Play**.

## Android

1. Load the file on the device and open it. Android asks whether your browser or file manager may install apps: allow it for this once. Play Protect may say that it does not know the app; it is in no shop.
2. Open **Holmcross**, tap **Choose the disc image**, and choose the `.bin` file on the device or its memory card.
3. The app copies and checks the image, and then builds the game. That takes some minutes, once for each version; you may do something else meanwhile.

A controller works, and without one there are buttons on the screen. On a device with two screens, such as the AYN Thor, the lower one can have the map, the party and menus for your finger: it is in the settings. The AYN Thor is the only device that it has been tried on.

## What goes where

On Linux, Windows and the Mac:

- **The game** goes to the folder that you choose: `Games/Holmcross` in your own folder, or on a Mac `Applications/Holmcross` there.
- **The disc image** stays where it is, and the game reads it from there. If you want, Setup puts a copy into the game's folder.
- **Saves, save states, settings and mods** are not in the game's folder:
  Linux `~/.local/share/wildarms`, Windows `Saved Games\Wild Arms` in your own folder, Mac `~/Library/Application Support/Wild Arms`.

## A newer version

Load the newer download, unpack it and start Setup. It finds your game and says **Update**. Your saves and settings stay. If you have moved the game's folder since, choose it there first. Neither Setup nor the game looks for new versions by itself.

On Android, install the newer file over the app that you have: do not remove that first, for your saves go with it. The app then offers to build the newer version.

If the game does not start any more, start the Setup that you have: with the same version it says **Repair**, and builds the game anew.

## Removing it

Start Setup and choose **Remove**. It first shows what goes and what stays. Only the files go that Setup has put there; your saves and your disc image are never deleted. If you have added the game to Steam,
take it out of the library there yourself. Setup itself is not installed: delete the folder that you have unpacked.

**On Android your saves are in the app, and go when it is removed.** Take them out first: **Files and saves**, **Copy all saves out of this app**.

## Licence

The port's own code is under the MIT licence. The source of the game's program, put together again from the disc's, is not ours to license; `LICENSE` in the repository says which is which. SDL2, rcheevos, stb_vorbis, the compiler and the other parts have their own; their licences are in the download, in `licences`. Holmcross is made by fans and has nothing
to do with Sony or Media.Vision. Wild Arms belongs to its owners. Please do not pass on a game that you have built, nor a disc image.

## Checksums (SHA-256)

```
@SUMS@
```

To compare: `sha256sum FILE` on Linux, `certutil -hashfile FILE SHA256` on Windows, `shasum -a 256 FILE` on a Mac.

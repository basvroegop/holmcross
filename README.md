<h1 align="center"><img src="docs/pictures/logo.png" alt="Holmcross" width="720"></h1>

[![Watch the trailer on YouTube](docs/pictures/trailer.jpg)](https://youtu.be/IOkWAF_cJ7M)

Holmcross is a native port of Wild Arms (PlayStation, 1996) for Windows, macOS, Android and Linux, including the Steam Deck. It's not an emulator: it's built from a decompilation of the original game. Every new feature is off by default, so you can play it like it used to be, or switch on whatever you like.

**Disclaimer:** This was mostly vibecoded using AI. I've played up until the first Zed fight and had an automated script test 1,100 fights, but someone still needs to finish it from start to finish. *If you run into issues during your playthrough, please report them on GitHub so I can try and fix them.*

## Download

You can find the latest release under [Releases](../../releases/latest), with a step-by-step guide for each system.

<a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

## What you need

The download has no game data in it: no pictures, music, maps or story. You need an image of your own disc as a `.bin` file of about 637 MB, such as `Wild Arms (USA).bin`. An `.iso` or `.chd` file does not work.

- **The American release** (SCUS-94608).
- **Or a European one**, from version 1.0.1 on. One disc is enough, and the game is in the language of that disc. All five have been tried: English (SCES-00321), French (SCES-01171), German (SCES-01172), Italian (SCES-01173) and Spanish (SCES-01174). That was with tests and by looking at the screens of each; nobody has played one of them from beginning to end yet. The port's own menus are in that language too, and Setup is in that of your system. Its translations were not made by native speakers: if something reads badly, you can [correct it](port/words/README.md) without knowing how to program.

What you download is a small installer (on Android the app itself). It has the reconstructed source code and a compiler, and builds the game on your own device in a minute or two.

## Features

### New aspect ratios, resolutions and framerates

By changing your aspect ratio, the entire game can fill out your widescreen tv, ultrawide monitor or any other type of display. You can also deactivate the small black bars at the top and bottom of the screen, that were usually hidden on old CRTs.

By raising the internal resolution, you get a sharper image that's mostly visible during combat. You can also raise the framerate to 60 fps (interpolated) for more fluid combat scenes. The game was already running at 60 on the field and world map.

Prefer the look of an old television? There is a CRT filter with scanlines, or with the colours and glow of the tube as well, and a curved screen if you like. You can also change the colours of the whole game: vivid, warm, cool, soft, sepia or black and white, with brightness, contrast, saturation, gamma and colour temperature to your own taste.

![The same battle in the original and in 16:9 at four times the resolution](docs/pictures/before-after.jpg)

![A battle in 4:3, 16:10, 16:9 and 21:9](docs/pictures/shapes.jpg)

![A monster at 1x, 2x, 3x and 4x the resolution](docs/pictures/resolution.jpg)

### Zooming in and out

You can zoom out the game view so you can see more of the world at once, or zoom in if it looks better that way on a smaller display.

![A town zoomed out, as in the original, and zoomed in](docs/pictures/zoom.jpg)

### Built-in settings menus

Every single tweak and setting can be changed from the official in-game menu. Holmcross does have a launcher, but that mostly exists so you can load in your legally obtained copy of the game before booting.

New quality of life features that are tied to buttons, can even be bound to new keys using the in-game controls menu.

![The page with the screen settings in the game's own Options menu](docs/pictures/settings.jpg)

### Save states

Don't want to wait until you reach a parrot until you can save? The main menu now has a save state feature, allowing you to save and load from anywhere.

There's even quicksaves for those who want to savescum, bindable to one of the in-game keys.

![The list of save states, each with a picture, the party and the time](docs/pictures/save-states.jpg)

### Fast forward and battle speed

While in the field, you can hit a button to speed up the game, allowing you to walk faster and for text to scroll by quicker. Music is unaffected, meaning you can rush through the game while still appreciating Michiko Naruke's jams.

In combat, you can set your preferred battle speed. The game moves at that pace, without the menus getting overly sensitive because of the sped up game. Just like in Trails in the Sky or Octopath Traveler.

For either one you can choose whether one press of the button is enough, or whether it only works while you hold it down.

![The same moment of a battle at 1x and at 4x](docs/pictures/battle-speed.jpg)

### Change encounter rate and exp/gella earned

Lower, raise or completely disable random encounters. You can compensate for missed fights by raising the amount of experience points and gella earned, so you're still the right level for boss fights.

![The settings Encounter rate, Exp and Gella](docs/pictures/encounters.jpg)

### Dual screen support

Dual screen Android handhelds like the AYN Thor make full use of both their screens, showing the minimap while exploring or battle information during random encounters.

![The game on the upper screen; below it the map of a town, and the list of spells in a battle](docs/pictures/two-screens.jpg)

### HP bars and weaknesses

Done with keeping track of those pesky numbers? Now you can activate hp bars to show above your party members!

You can even show hp bars above enemies, so you can keep track of how far along they are. You can either show these bars all the time, or only after having used Analyze on them.

Optionally, you can show the enemy's weakness above them. Just like with hp bars, you can either show these all the time, or only after using Analyze.

![A battle with HP bars above everybody and the weaknesses of the enemies](docs/pictures/hp-bars.jpg)

### Location Maps

You can activate a location map, allowing you to press select in order to see the entire area you're currently in. If you're in a bigger dungeon or town, you can use Triangle to see all connected areas as well. You can set it to show the entire area immediately, or only the bits you've explored.

You can also show this map as a minimap in any corner of the game screen, or on the bottom screen if you're playing a dual screen handheld.

Are you a completionist? You can set the map to show all treasure and item locations.

![A dungeon with the minimap in the corner](docs/pictures/minimap.jpg)

![The large map: explored areas only, and the whole dungeon](docs/pictures/location-map.jpg)

### Better Magic Map

You can replace the world map with an improved version, allowing you to zoom, see which towns have which types of shops and where you still need to go in order to find items.

Just like with location maps, you can set it to only show explored locations, or immediately show all towns, dungeons and other landmarks.

![The world map with towns, shops and dungeons](docs/pictures/magic-map.jpg)

### Improved battle transitions and idle animations

Want fights to get started faster? By activating faster battle transitions, the game skips the opening animation so you can start attacking immediately.

Optionally, you can also have both party members and monsters show their idle animations while you're in between turns. The original game pauses all animation while you're inputting new commands.

![The same moment after an encounter: the original is still fading in, the fast one is ready for commands](docs/pictures/transition.jpg)

![Everybody moves while the battle menu is open](docs/pictures/idle.jpg)

### RetroAchievements

Log into your RetroAchievements account and keep track of all your in-game achievements.

![A message about an achievement during a battle](docs/pictures/achievements.jpg)

*An example; the achievements themselves come from RetroAchievements.*

### Goodbye duplication glitch (unless you don't want to)

A bug allowed players to turn a single item into 255, which was a neat exploit to get strong early with stat boosting items.

If you want, you can enable a bugfix that changes this behavior.

![The list of items after the trick: 255 berries in the original, one with the fix](docs/pictures/item-glitch.jpg)

### Mods

Anyone can make basic game mods, that can be placed in the /mods folder. I've made two example ones: one that swaps the music with Wild Arms 2 (if you provide an image file) and one that re-translated 'holmcross' and 'zepett' into 'homunculus' and 'gepetto'.

These are the least baked, because I've mostly been implementing my tweaks straight into the game. Feel free to report anything that doesn't work or might be missing.

![A line of text in the original, and with the mod that corrects the translation](docs/pictures/mods.jpg)

### Several control schemes

Not using a PlayStation controller? You can replace the in-game button symbols with those used on Xbox, Steam Deck, Nintendo controller or a keyboard.

![The controller settings with the buttons of six kinds of controllers and keyboards](docs/pictures/controls.jpg)

## The decompilation

A matching decompilation of **Wild Arms** (PlayStation, USA, SCUS-94608): C source that compiles back to
the exact bytes of the retail executables and overlays, written to read like the original 1996 source.

- **Compiler:** GCC 2.7.2 (PsyQ), maspsx, splat; everything runs in a Docker image.
- **Rules and project profile:** [`AGENTS.md`](AGENTS.md) (in Dutch). It sets the code rules, the decisions
  made so far and the commands.
- **Progress:** [`reports/progress.txt`](reports/progress.txt) gives two numbers per module and unit:
  - **matched under the rules:** the bytes match *and* the source passes the code rules (no fakematches);
  - **bytes matched:** the bytes match.

### What you need to bring

This repository contains **no game data, no BIOS and no SDK files**, and never will. You need:

1. **Your own dump of Wild Arms (USA)**, as BIN/CUE (MODE2/2352). Track 1 should have MD5
   `19f6de83eb8b7525d7bf8eb27566ce30` (Redump). If you have a CHD, convert it with
   `chdman extractcd -i game.chd -o game.cue`.
2. **The PsyQ SDK headers** (Run-time Library 4.4, from a PsyQ SDK archive you own). Install them with
   `tools/psyq-headers <sdk.zip>` into `include/psyq/`, which is ignored by git.
3. **Optional: your own dump of the European release (SCES-00321)** for the EU cross-check (`make eucheck`).
   Extract it the same way into a directory, and point `WILDARMS_EU` at that directory.

No BIOS is needed to build or check the decompilation.

### Building

```sh
docker build -t wildarms-tools docker      # toolchain image (once)
tools/extract "Wild Arms (USA).bin"        # your disc -> extracted/ (checked against config/extracted.sha1)
tools/dk make split                        # generate asm/ and the linker scripts
tools/dk make -j8 check                    # build and compare every module with retail (165 checks)
```

Other commands (`make diff`, `make rules`, `make progress`, `make eucheck`, the permuter and m2c) are listed in
`AGENTS.md`, under "Commando's".

`tools/dk make maps` lists the maps of your disc (tables, scripts and texts) in `build/maps/`; the format is in
`reports/mapdata.md`.

### Not in this repository

The following are copyrighted, and `.gitignore` keeps them out:
- disc images;
- extracted files (`extracted/`);
- the generated assembly (`asm/`);
- build output;
- SDK headers;
- BIOS files.

### The port

The code of the port is in [`port/`](port/); [`port/README.md`](port/README.md) says how it works and how to build it from source, and
[`port/MODDING.md`](port/MODDING.md) how to make mods.

## License

Holmcross is a fan project and is not affiliated with Sony or Media.Vision. Wild Arms belongs to its owners. The MIT license ([`LICENSE`](LICENSE))
covers our own code only: `port/` and `tools/`. `src/` and `include/` are the game's source put together again, and not ours to license.

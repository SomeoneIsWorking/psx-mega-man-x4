# Mega Man X4 Revamped

Play *Mega Man X4* on your PC, from your own PlayStation disc. It runs at 60 fps, as the original does.

![X on the opening highway stage, firing at a swarm of bee mechaniloids](docs/media/x-highway.png)

## What the port adds

- **Widescreen.** The view is wider and shows more of the level. Nothing is stretched.
- **Two players.** An option: press Start on the second controller and the other hunter joins, and again to leave.
- **Skip the talking.** Hold Start to skip dialogue; Start also skips boss introductions and the new-weapon screen.
- **Autosave and Continue.** Where the original stops between stages to ask about saving, the game saves by itself.
- **Simpler saves.** Your saves are one list, newest first, with their dates and no memory card screens; only writing over
  a save asks first.
- **Options in the pause menu:** infinite lives, X charges by himself, faster menus and doors, calmer flicker.
- **No waiting for the disc.** The game's own loading waits are cut short.

## What you need

A disc image of the game. No game files come with the download.

| Game | Version | Disc | CRC32 |
|---|---|---|---|
| Mega Man X4 | USA | `SLUS_005.61` | `84774766` |

Other regions and revisions are refused. Both `.chd` and
`.bin`/`.cue` images work. The CRC32 is that of the disc's raw data track, the `.bin` file; a `.chd` file has a
different one.

## Play

1. Download the file for your system from the [latest release](https://github.com/SomeoneIsWorking/psx-mega-man-x4/releases/latest):

   | System | File |
   |---|---|
   | Windows 10 or 11, 64-bit | `-windows-x86_64.zip`: unpack it and open the `.exe` |
   | Linux, 64-bit, Steam Deck included | `.AppImage`: make it executable and open it |
   | macOS 13.3 or later | `-macos-arm64.zip` for Apple silicon, `-macos-x86_64.zip` for Intel: unpack it and open the app; macOS asks you to allow it the first time |

2. The first screen asks for your disc image. Choose it once; the program remembers it.

   It needs a graphics card with Vulkan support.

Play with a controller or the keyboard. Esc opens the port's own menu, with the picture settings and the options
above; F11 switches full screen.

| PlayStation button | Key |
|---|---|
| D-pad | Arrow keys or W A S D |
| Cross, Circle, Square, Triangle | K, L, J, I |
| L1, R1, L2, R2 | Q, E, 1, 3 |
| Start, Select | Enter, Right Shift or Tab |

## Screenshots

Pictures at the original 4:3.

![X facing the opening stage's boss under the searchlights](docs/media/x-boss.png)
![Zero dashing and firing through the frozen base](docs/media/zero-ice.png)

## Known problems

In v0.3.1, the current release:

- Nobody has confirmed a full playthrough of this version yet, so something later in the game may still break.
- The options on the title screen are still the original's; the port's own are behind OPTION in the pause menu.
- Zero's sprite can look wrongly put together.
- Two-player play has not been tried in boss fights, and the second player has no sounds of their own.
- The macOS version starts on an Apple silicon Mac, but has not been played there.

Press B in the game to save a report of what went wrong, or [open an
issue](https://github.com/SomeoneIsWorking/psx-mega-man-x4/issues).

## For developers

The port is C++ on [psxport](https://github.com/SomeoneIsWorking/psxport). [docs/development.md](docs/development.md)
says how to build it, how it works and where everything is.

## Legal

This repository is AGPL-3.0-or-later ([LICENSE](LICENSE)) because it may contain code derived from
[sozud/mmx4](https://github.com/sozud/mmx4). [LICENSING.md](LICENSING.md) has the terms of each part.

This is a fan project, not affiliated with or endorsed by the owners of the game, who hold all rights to it.

Built with AI assistance (Claude and other LLMs).

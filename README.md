# Mega Man X4 Revamped

Play *Mega Man X4* on your PC, from your own PlayStation disc. It runs at 60 fps, as the original does.

[![Watch the trailer](docs/media/trailer.jpg)](https://youtu.be/hSonNfb81h4)

*[Watch the trailer](https://youtu.be/hSonNfb81h4) (36 seconds), or its [upright version](https://youtube.com/shorts/mPT3Xm1bg0g) for phones.*

![X on the opening highway stage, firing at a walking mechaniloid](docs/media/x-highway.jpg)

## What the port adds

- **Widescreen.** The view is wider and shows more of the level. Nothing is stretched.
- **Two players.** An option: press Start on the second controller and the other hunter joins, and again to leave.
- **Skip the talking.** Hold Start to skip dialogue; Start also skips boss introductions and the new-weapon screen.
- **Autosave and Continue.** Where the original stops between stages to ask about saving, the game saves by itself.
- **Simpler saves.** Your saves are one list, newest first, with their dates and no memory card screens; only writing over
  a save asks first.
- **Pits and spikes void out.** An option: a pit, spikes or a crushing wall costs some health and puts you back
  on safe ground nearby, instead of costing a life.
- **Infinite lives.** An option: dying never uses up a life, so there is no game over.
- **More options:** X charges by himself, faster menu fades and doors, a quieter charge, calmer flicker.
- **Your controller's buttons.** The game's button pictures match your controller or keyboard.
- **Quick save and quick load** in play, with F5 and F9.
- **No waiting for the disc.** The game's own loading waits are cut short.
- **Updates itself.** The menu says when a newer version is out, and installs it when you ask. On Windows and Linux.
- **Dash on the shoulder button,** so it can be held while jumping and shooting. Touch has a Dash Jump button.
- **Speed up.** The game runs two, three or four times as fast while a key is held.
- **Touch controls** with buttons made for the game, shown at the first touch.
- **Steady 3D.** Textures stay straight and edges still; one switch in the menu brings the console's look back.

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

Play with a controller, the keyboard or a touch screen. OPTION, on the title and in the pause menu, opens the port's
own menu. Esc pauses. The menu holds the options above, the picture settings and the saves. F11 switches
full screen. Every key and button can be changed in that menu, under Controls.

| Action | Keyboard | Controller |
|---|---|---|
| Move | W A S D or arrow keys | Left stick or d-pad |
| Jump, Confirm | Space, K or Z | A |
| Attack, hold to charge | J or X | X |
| Dash | Left Shift, L or C | Right bumper or B |
| X-Buster beside a chosen weapon; learned move (Zero) | I or V | Y |
| Giga Attack | U or F | Left bumper |
| Previous, Next Weapon | Q, E | Triggers |
| Pause | Esc, Enter or P | Menu |
| Speed the game up | Tab, or the key left of 1, held | None until you set one |
| Quick save, quick load | F5, F9 | None until you set one |
| Back | Backspace | Y |

Hold Dash nearly all the time, as in the original: a jump during a dash goes further, off a wall too.

On a touch screen: a stick on the left; Jump, Dash Jump, Dash and Attack on the right. Dash Jump presses both, for the
far jump with one thumb. The second attack, weapon change and giga attack show only when you can use them. The
buttons come at the first touch, stand clear of the gauges on a wide phone, and can be moved and resized in the menu.

[docs/controls.md](docs/controls.md) says why they are where they are.

## Screenshots

![X on the ride chaser, chasing two enemy riders over broken rock](docs/media/x-chaser.jpg)
![Zero swinging his saber on a snowy slope](docs/media/zero-ice.jpg)

## Known problems

In v0.4.5, the current release:

- Nobody has confirmed a full playthrough of this version yet, so something later in the game may still break.
- The original's button setup screen is gone. If you had swapped buttons there, they are back to normal; set them again under
  Controls.
- Two-player play has not been tried in boss fights, and
  X as the second player cannot charge his special weapons, since Zero's game has no armor parts.
- The touch controls have been tried only on a PC, not on a real touch screen.
- The macOS version starts on an Apple silicon Mac, but has not been played there.

Something wrong? Press B in the game, or choose Report a problem in the menu. Write what is wrong and press Save. Then open the folder it
shows and attach `bug-report.zip` to a [new issue](https://github.com/SomeoneIsWorking/psx-mega-man-x4/issues/new). After a crash, the port
packs such a report by itself at the next start, in the same `bug-reports` folder. Nothing is sent on its own. The zip holds
pictures of the game, the buttons pressed since the start and the memory card, and no copy of the game.

## For developers

The port is C++ on [psxport](https://github.com/SomeoneIsWorking/psxport). [docs/development.md](docs/development.md)
says how to build it, how it works and where everything is.

## Credits

Button pictures by Kenney (www.kenney.nl). Button Icons and Controls by Zacksly (CC BY 3.0, https://zacksly.itch.io), made into a font.

## Legal

This repository is AGPL-3.0-or-later ([LICENSE](LICENSE)) because it may contain code derived from
[sozud/mmx4](https://github.com/sozud/mmx4). [LICENSING.md](LICENSING.md) has the terms of each part.
The menu's font, Saira, is under the SIL Open Font License 1.1 (`assets/menu/Saira-OFL.txt`).

This is a fan project, not affiliated with or endorsed by the owners of the game, who hold all rights to it.

Built with AI assistance (Claude and other LLMs).

---
id: "0086"
title: OPTION opens one menu with the PC options and the game's settings
status: done
state_items: S015
created: 2026-12-24
---

# 0086 — OPTION opens one menu with the PC options and the game's settings

psxport plan 0281 for Mega Man X4. A player looks for the resolution or the speakers under OPTION. Before this, the title
menu's OPTION had the game's two settings, the pause menu's had the port's page of eight (0074), and the picture
settings were behind Esc.

## The form

OPTION opens the port's menu (`assets/menu/`) over the screen it was chosen on. More rows on the game's own pages do not
suit this game: its option screen is three lines whose words are ready-made pictures, with no font to write another row
in the same hand; the page 0074 added to the pause menu was already full at ten rows, and there are about twenty
settings. That page goes, so a setting has one home.

- Title menu: OPTION is taken in the menu's own input step. The title stays as it is behind the menu; retail's option
  screen is no longer opened.
- Pause: the pause menu's OPTION column is owned (`Pause_Option` `0x80030DF8`) and draws the pause menu while the port's
  menu is open.
- Stage select, player select and the game-over screen offer no options in this game: the button configuration has two
  callers, the title's option screen and the pause menu.
- Closing: psxport keeps the closing press from the game until it is let go.

## The game's settings

| retail row | here |
|---|---|
| stereo or monaural | Sound: Speakers. Saved. Retail writes it into a save and never reads it back |
| the button configuration | Controls: Button setup opens the game's own screen, which takes a button by pressing it; it closes back onto that row |
| EXIT | Return |

The game has no volumes, no screen position and no vibration setting.

`game_options` gives the game what differs before each frame. The buttons are kept in the settings file too
(`PSXPORT_X4_BUTTONS`), whatever a loaded save holds. A player whose settings file does not have them yet keeps what the
first loaded save has; the same goes for monaural sound.

A title-owned row that leads somewhere does not exist in psxport's menu, so Button setup is a setting of two values that
is not saved and shows none (`options_menu::buttonSetupRow`). The row shows only where the game can open its screen: from
the title menu's or the pause menu's OPTION, not from Esc during play.

## The look

The game's menu screens: deep blue, white capitals that lean to the right, the chosen row in orange. The lettering is
Saira at its widest and boldest under the SIL Open Font License (`assets/menu/Saira-OFL.txt`), cut out by
`tools/art/menu_font.py`; the arrows are drawn by `tools/art/menu_arrows.py`.

## The title's picture

Another screen hides the title's three background layers, and the retail way back (`0x8001EBA0`) restores only some of
their fields: in widescreen the planet then covered OPTION and the copyright lines and was repeated at both sides.
`TitleMenu::keepPicture` holds the layers' bytes from the row's press until the menu is set up again. LOAD GAME and
CONTINUE take the same way back.

## Seen, 2026-12-24

Hidden runs on the Ally at 16:9, automatic resolution, 1920x1080, with settings and a card of their own.

- Title menu: OPTION opens the menu with and without the LOAD GAME row, every page opens, Button setup leads to the
  game's screen and back onto its row, and closing leaves OPTION chosen on an unchanged picture. The closing press and
  Start inside the menu did not reach the game, and the demo did not start in 20 seconds of waiting.
- Pause menu, intro stage: the same, and Start then resumes play with the new shot button working.
- Memory: Mono clears `0x80171EA9` and sets the sound library's mono flag; swapping two actions swaps their words in
  `0x800EE430`. Both came back after a restart.
- A game in memory with mono and swapped buttons, and no settings yet: both were taken over. With settings, a loaded game
  with other values left them as the player had them.
- Esc during play: Button setup is not listed.

Not seen: a phone, the mouse, the update rows with an update waiting, a state loaded while the menu is open, and a save
read from the card (the records above were written into memory).

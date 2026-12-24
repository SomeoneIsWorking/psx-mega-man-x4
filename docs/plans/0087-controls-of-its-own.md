---
id: "0087"
title: Controls of its own for keyboard, controller and touch
status: done
state_items: S016
created: 2026-12-24
---

# 0087 — Controls of its own for keyboard, controller and touch

Mega Man X4's part of psxport `docs/plans/0282-keyboard-and-mouse-play.md`, where the user's decisions are. The page with the reasons:
`docs/controls.md`.

- `game/runtime/controls.*`: the actions, their keys and buttons, and the touch layout.
- The game's button configuration is no longer offered, and `game_options` keeps its map at retail (this undoes that part of 0086).

## Seen, 2026-12-24

Hidden runs on the Ally in the intro stage, the touch pictures at 2400x1080.

- Space or K, J and Left Shift jump, shoot and dash; so do the left trigger (dash), and the touch buttons for jump and attack.
- P opens the game's pause menu, the Controls page lists the actions with their keys, and the game-over screen's prompt changes from A to
  Space with the device.
- Another arrangement written into the game's button map was back at retail's on the next look.

Not seen: a phone, Zero, the giga attack and special weapon (X has none in the intro), the second player.

## Update, 2026-12-24: the dash at the forefinger, fewer touch buttons

- On a controller the dash is the right bumper, and B; the triggers change the weapon and the left bumper is the giga attack. A player holds the
  dash nearly all the time while the thumb jumps and shoots.
- Touch has Dash Jump, which presses dash and jump, beside a small Jump. The special weapon, the weapon change and the giga attack show only
  while X or Zero can use them (`touchButtonsShown`), and menus show Confirm and Back.
- The gauges stay at the edges of the 4:3 picture while touch shows (`WidescreenController::gaugeMargins`), so no control covers them.

Seen at 2400x1080, hidden, on the Ally: Dash Jump on the ground carries X 248 pixels where the plain jump carries him 94, with the dash's
afterimage; off a wall in Split Mushroom's tower it also leaves the wall as a dash jump, where the plain jump returns to the wall. The
special weapon, weapon change and giga attack buttons appear when X's own values allow them. In Web Spider's fight both life bars are clear of
the buttons.

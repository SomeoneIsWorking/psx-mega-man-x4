---
id: 74
title: An options menu behind the pause menu's OPTION entry
status: done
created: 2026-12-22
updated: 2026-12-23
---

# 0074 — An options menu behind the pause menu's OPTION entry

Asked for in player report `20261221-220234` (2026-12-21).

OPTION in the pause menu opens the button configuration. It should open a real options menu, with button
configuration as one of its entries.

## Done

`game/ui/options_page.*`: co-op, X always charges, silence the full charge, faster menu fades, faster doors, calmer web
flicker, button configuration, exit. Values are the settings menu's own and are saved with them. Runs of 2026-12-23 on the Ally, hidden, 16:9, `ires=0`, sink 3840x2160, from the report's own state unless said otherwise. Moving, changing a value,
the button configuration and back, and leaving to the pause menu and to play all work.

The title menu's OPTION still opens the retail option screen.

2026-12-23: opened in the intro stage or the Web Spider stage the page was drawn in the stage's colours, its text hard to
read, because only the button configuration's first frame puts the menus' palette in VRAM (`0x8001E980(0)`). The page
now does so when it opens.

2026-12-24: plan 0086 replaces this page. OPTION, here and in the title menu, opens the port's menu.

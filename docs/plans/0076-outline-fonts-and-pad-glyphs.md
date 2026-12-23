---
id: 76
title: Outline fonts and the pad's own button glyphs
status: done
created: 2026-12-22
updated: 2026-12-23
---

# 0076 — Outline fonts and the pad's own button glyphs

Asked for in player report `20261221-221700` (2026-12-21).

The game's text draws from an outline font at the display's resolution and its button prompts show the pad in hand
(psxport plans 0206 and 0207, `GameRuntime::outlineFonts`). The reported screen is MISSION FAILED, with a Cross
prompt.

## Done

`game/ui/text_fonts.*` names the three text fonts and the button cells for psxport's outline fonts. Runs of 2026-12-23 on the Ally, hidden, 16:9, `ires=0`, sink 3840x2160, from the report's own state unless said otherwise. The menus and
the dialogue draw from outlines; with an Xbox pad the prompts show A, B, X, Y, LB, RB and RT, and with a keyboard the key.

Words that are pictures (the title menu, READY, WARNING, YOU GOT) are not text and stay as they are.

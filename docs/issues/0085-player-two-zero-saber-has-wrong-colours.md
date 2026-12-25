---
id: 85
title: Player 2's Zero swings a saber in the wrong colours
status: resolved
symptom: with two players and Zero as player 2, the saber's arc is teal and dark grey; as player 1 it is green and white
state_items: [S004]
tags: [co-op, sprites, palette]
created: 2026-12-23
updated: 2026-12-25
---

# 0085 — Player 2's Zero swings a saber in the wrong colours

Seen on 2026-12-23 in Web Spider's stage (1/0) with X as player 1: every swing, on the ground and in the air. Zero's own
body has the right colours. Zero as player 1 (Frost Walrus, 2/0) swings a green and white arc.

Cause: the saber copies its colours from the character's palette bank (archive member 0, scratch word `0x1F800024`) into
the RAM copy of the palette rows (`0x1F800028`) and asks for an upload (`0x80166BB0` bit 0). In player 2's pass the bank and
the rows were player 1's, so X's bank was read, X's rows were written, and player 2's rows never changed.

Fixed 2026-12-25: member 0 and the RAM rows are lent with the rest, and an upload player 2's pass asks for goes to its own
rows (VRAM `0,488`). Player 2 no longer changes player 1's colours either. Seen in the jungle: a green and white arc on the
ground and in the air.

---
id: 85
title: Player 2's Zero swings a saber in the wrong colours
status: open
symptom: with two players and Zero as player 2, the saber's arc is teal and dark grey; as player 1 it is green and white
state_items: [S004]
tags: [co-op, sprites, palette]
created: 2026-12-23
updated: 2026-12-23
---

# 0085 — Player 2's Zero swings a saber in the wrong colours

Seen on 2026-12-23 in Web Spider's stage (1/0) with X as player 1: every swing, on the ground and in the air. Zero's own
body has the right colours. Zero as player 1 (Frost Walrus, 2/0) swings a green and white arc.

Lead, not confirmed: `Coop::drawRemapped` moves an object's palette word to player 2's rows only when it names rows
480-487 (`playerTwoClut`). An arc drawn from any other palette row, or by a path that does not go through that call,
uses what player 1's character loaded there.

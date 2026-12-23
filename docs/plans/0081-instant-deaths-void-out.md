---
id: 0081
title: Instant deaths void out
status: planned
created: 2026-12-23
---

# 0081 — Instant deaths void out

The user (2026-12-23): a mod that turns this game's instant deaths into void-outs, as Tomba! 2's "Pits void out" does. It
is harder here, because pits are only one of many things that kill at once.

A setting, off by default. With it on, whatever kills at full health costs some health instead and puts the player back
on safe ground nearby; at no health left the player dies as in the original.

1. List every instant death per stage from the code: pits, spikes, crushing walls and blocks, lava, and stages that carry
   the player along (the ride chaser, the scrolling and rising sections). Each entry needs its cause's owner in the code.
2. The place to return to: the last spot the player stood on that is not hazardous and still on the screen's path.
   Tomba! 2 picks a respawn entry of its own; whether this game has one finer than its checkpoints is not known.
3. What to do where no safe spot exists: a crusher that closes the room, an auto-scrolling section, the ride chaser. The
   likely answers are a short spell of invulnerability or the section's own checkpoint, decided case by case.
4. Co-op (plan 0046): the second player's own deaths follow the same rule.

Tomba! 2's owner to follow is `tomba::HazardFall` (psx-tomba).

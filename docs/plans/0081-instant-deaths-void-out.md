---
id: 0081
title: Instant deaths void out
status: built
created: 2026-12-23
---

# 0081 — Instant deaths void out

The user (2026-12-23): a mod that turns this game's instant deaths into void-outs, as Tomba! 2's "Pits void out" does. It
is harder here, because pits are only one of many things that kill at once.

A setting, off by default. With it on, whatever kills at full health costs some health instead and puts the player back
on safe ground nearby; at no health left the player dies as in the original.

1. List every instant death per stage from the code: pits, spikes, crushing walls and blocks, lava, and stages that carry
   the player along (the ride chaser, the scrolling and rising sections). Each entry needs its cause's owner in the code.
2. The place to return to. The game has checkpoints and no notion of safe ground (the user raised this, 2026-12-23), so
   the port keeps its own: while the player stands (player `+0x89 & 8`, mmx4 `docs/re-player-object.md`) on ground that
   does not move, it remembers the last few places with the camera's position. A void-out uses the newest one that is
   still inside the scroll limits, touches nothing deadly, and is not the ledge just left; with none left, the
   checkpoint. The places are dropped when the stage, section or scroll limits change.
3. What to do where no safe spot exists: a crusher that closes the room, an auto-scrolling section, the ride chaser. The
   likely answers are a short spell of invulnerability or the section's own checkpoint, decided case by case.
4. Co-op (plan 0046): the second player's own deaths follow the same rule.

Tomba! 2's owner to follow is `tomba::HazardFall` (psx-tomba).

## What kills at once

Every death goes through the player's damage check `0x80033BC8`. It kills at any health on four conditions: contact from
above and below, contact from both sides, spike contact (tile attributes 0x3E and 0x3F; not while invincible or
`spike_immune`), or a life of 0x80. That life comes from ordinary damage that leaves nothing, or from one of four routines:

| routine | what it is |
|---|---|
| `0x80027BE4` | the camera's bounds: the player is 8 pixels past the bottom of the lowest screen (every pit) |
| `0x800C3438` | the moving wall of Slash Beast's train, over a player who stands |
| `0x800402C4` | the ride armor fell below the lowest bound with the player in it |
| `0x8003D01C` | the ride chaser is pressed off the left edge of the screen by a wall |

No attack was found that takes a full gauge.

Per stage part (warp numbers), from the block map, tile attributes and object lists of a RAM dump taken in each. Pits are
stretches with no floor down to the map's end; a room whose lowest screen ends above a floor can add more.

| part | spikes, lava | pits | things that can crush |
|---|---|---|---|
| 0/0, 0/1 Intro | - | 0/1: x 864 | stage blocks (both), item 8 doors |
| 1/0, 1/1 Web Spider | - | - | moving lift (1/0) |
| 2/0 Frost Walrus | 13 beds, x 2000-2495 and 3296-5567 | - | - |
| 2/1 Frost Walrus | - | - | ice blocks |
| 3/0 Split Mushroom | 5, x 4608 and 5952-6175 | x 2048, 3584, 5632 | trap floors |
| 3/1 Split Mushroom | - | x 2560, 4096 | trap floor, big elevator |
| 4/0 Magma Dragoon | - | - | - |
| 4/1 Magma Dragoon | lava, 10 pools from x 2992 | - | - |
| 5/0 Jet Stingray (chaser) | - | 6, x 6656-15488 | walls against the screen's edge |
| 5/1 Jet Stingray (chaser) | 1 bed along the top, x 17008 | - | walls against the screen's edge, sliding floors |
| 6/0, 6/1 Cyber Peacock | - | - | - |
| 7/0, 7/1 Storm Owl | 7/1: 3 beds, x 1680-2047 | - | 7/1: moving block |
| 8/0 Slash Beast | - | between the cars | the moving wall, four times |
| 8/1 Slash Beast | - | 5, x 6416-7296 | - |
| 9/0 Colonel, 10/0 Space Port | - | - | - |
| 11/0, 11/1 Final Weapon 1 | 11/1: 10, x 1552-2735 | - | - |
| 12/0 Final Weapon 2 | 4, two in each spiked room | x 2992, 3712 | - |
| 12/1 Final Weapon 2 | - | - | - |

## As built

`game/player/void_out.*` (`x4::void_out::VoidOut`) over `game/player/terrain.*`, the setting `PSXPORT_X4_VOID_OUT` ("Pits
and spikes void out", off by default). It wraps the damage check and the four routines above, and with the setting off
each one only runs its original.

- **Cost**: 8 of a full gauge of 32. With no more than that left, the original death runs.
- **Places**: 16 a player, at least 48 pixels apart, taken while standing or walking under the player's control on level
  map (never on an object that moves). The newest one still inside the camera's bounds and still safe is used. With none,
  the nearest level ground in view; with none of that, the stage goes on from the checkpoint with the life and weapons
  kept, by the game's own change of part (`0x800200D4`).
- **On return** the player stands, cannot be hurt for 120 fields, and the camera scrolls there at 16 pixels a frame with
  the pad held off, so no object strip is skipped.
- **Crushers**: the way back is at least 64 pixels from the crush, and for those 120 fields what still closes passes over.
- **Ride chaser**: there is no ground to go back to in a section that scrolls on. The chaser hangs in view until road is
  under it, at most 180 fields, and nothing kills it meanwhile.
- **Ride armor**: the armor goes back with its rider, to places of its own.
- **Co-op**: each player has their own places; the second player's are limited to the view, since the camera is shared.

Seen on 2026-12-23 at 16:9, for X and for Zero: the lava of 4/1 at x 3037, the pit of 8/1 at x 6619, the car that falls
off the train in 8/0 (the player comes back on the next car), standing inside rock in 8/0 (a crush), and the holes of 5/0
at x 9015 and 10365. With the setting off the lava, the pit, the rock and the first hole take a life as before. The
second player (Zero beside X) voids out of the lava of 4/1 with their own health; a pit costs them nothing with the
setting on or off, since they leave the view and rejoin beside player 1 (plan 0046). The ride armor falls
into the pit of 8/1 and goes back with X in it (the armor was carried there by a debug write). Not seen yet: the moving
wall's own kill.

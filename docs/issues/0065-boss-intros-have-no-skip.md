---
id: 65
title: Boss entrances skip only their music count and gauge fill; walk-ins, poses and the ending have no Start skip
status: open
symptom: Start during a boss's walk-in or pose, or during the ending, does nothing; Start during the boss music count skips the count and the gauge fill, and a held Start pages the boss's dialogue
tags: skip,sequence,boss,warp
state_items: S011, S012
created: 2026-12-09
updated: 2026-12-09
---

## Reproduction

`warp 1/1/5` then `bossdoor` (`game/debug/stage_warp.cpp`) reaches Web Spider's room: the warp arrives in the
corridor between the two boss doors (the room entry retail respawns X at after dying at the boss) and `bossdoor`
stands X against the closed door ahead, which opens through its own touch test. Runs `scratch/x4boss/runs/{s,n}{1,2}`
(`boss.py`, `cmp.py`, `cmp.txt`), fields counted from the door opening:

| | dialogue | music count starts | fight (boss +4 = 1) |
|---|---|---|---|
| skip on: Start held through the dialogue, Start once at the count | 862-958 | 958 | 1116 |
| skip off: Cross every 20 fields, Start at the count (no effect) | 862-1318 | 1325 | 1530 |

The walk-in (862 fields) is the same in both.

## Cause

A boss entrance is not an engine screen: the boss object's own state table runs it in engine state 6. Web Spider
(object type 0x2B in the enemy list `0x8013BED0`, update `0x800631C8`, entrance steps `0x800FF6FC[+5]` while +4 is 0)
is the representative read here:

| step | function | waits for | sets |
|---|---|---|---|
| 0 | `0x800632A4` | X's door walk to end (`0x8014198C`) | spawns a helper (+0x84), music fade `0x80036AE4` |
| 1 | `0x80063334` | the helper to end | engine +0x20 = boss (gauge object), +0x24 = 0, +0x25 = 1 |
| 2 | `0x8006346C` | 17 web pieces, 16 fields apart (`0x800CAB10`, table `0x800FF724`) | the arena webs |
| 3-5 | `0x80063600`, `0x8006364C`, `0x800636A0` | 64 fields, then the drop to camera y + 0x88 | the hanging web `0x80064E58` |
| 6 | `0x800637A8` | its animation (+0x45) | the dialogue `0x8002217C(8, 0xFF, engine +0x2E)`, +0x2E = 1 |
| 7 | `0x80063814` | the dialogue to close (`0x8013BC34`) | engine +0x24 = 1 (gauge shown), `0x800921E8(0)` |
| 8 | `0x80063854` | the music count, +0x46, life +0x5C < 0x30 | life +1 per field, tick sound every 2 |
| 9 | `0x80063914` | +3 | +4 = 1 (fight) |

Steps 2-5 build the arena the fight uses, so they have no terminal step a skip could enter without the objects they
spawn. Every boss ends the same way, though: the 15 callers of `0x800921E8` (one per boss) set the music count engine
+0x36 to 60, `0x8009227C` counts it down and starts the boss music at zero, and each boss's fill step waits on it and
fills +0x5C to 0x30 (checked at all 15). Engine +0x1C is set through the whole entrance, so the pause menu
(`0x8001FF8C`) never takes a Start there.

Fixed: `game/input/sequence_skip.cpp:SequenceSkip::skipBossIntro` takes a Start edge during the count, leaves one
count, so the next tick starts the music, and once the gauge shows leaves the fill its last point, so the boss's own
fill step ends it and hands over. Shown above: 47 fields shorter from the count to the fight (158 instead of 205).
Web Spider's step 8 then still waits on +0x46 (about 100 fields after the count; its writer is not read) and step 9 on
+3. At the hand-over field the engine block (256 bytes) is byte-identical across all four runs and X's object (256
bytes) within each pair; between skip on and off X differs only at +0x34/+0x44/+0x47/+0x48, which move with the idle
time, and the boss at +0x7C (0x38 vs 0x34). Within each pair the boss's x (+0xA, +0x1A) and +0x94 differ run to run,
skip on and off alike; the runs reach the stage one field apart (door at 1096 vs 1097).

The ending is engine state 11 (`0x80023A54`, sub-states `0x800F2FE0`, eight steps `0x80023624`-`0x800239E0`), entered
by `0x800200D4` when stage 12 part 1 is cleared (engine +0xC halfword 0x10C). Step 0 plays an STR movie through
`0x80018000`, then it loads a scene through `0x80013014`/`0x80028BF0` and runs the credit objects of the list
`0x80173CA0` with fades `0x800129A4`/`0x800129F0`. Engine state 10 (`0x80020464`) is the movie between stage 11 and
12 (`0x80018000(8/9)` for Zero) followed by part 1's load; it is not the ending.

The boss dialogue (step 6) and in-stage dialogues page through the shared dialogue update `0x80022730` and take the
held-Start skip (S011): Web Spider's in 96 fields instead of 456, the intro stage part 1's in 109 instead of 463.

## What a fix needs

1. Per boss, its walk-in steps and what they spawn (Web Spider's above), before a Start can enter a later step; and
   what holds +0x46 in Web Spider's step 8.
2. The ending: whether its movie takes the retail Start skip the opening movie has (S004), and the credit steps' own
   closing step.

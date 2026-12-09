---
id: 65
title: Boss entrances and the ending have no Start skip yet; no debug route reaches a boss room
status: open
symptom: Start does nothing while a boss walks in, poses and fills its life gauge, or while the ending plays; only the boss's dialogue pages under a held Start
tags: skip,sequence,boss,warp
state_items: S011, S012
created: 2026-12-09
updated: 2026-12-09
---

## Reproduction

No product run reaches a boss room without steering: `warp <stage>/<part>/<checkpoint>` arrives at the part's room
entries (`StageWarp::kRoomEntries` `0x800F42B4`), and the last entry of Web Spider part 1 (`warp 1/1/5`,
`scratch/x4skip/explore_1_1_5.png`) is a jungle room short of the boss door. `warp 9/0/0` (Colonel) arrives with no
background loaded (`scratch/x4skip/ex_5.png`).

## Cause

A boss entrance is not an engine screen: the boss object's own state machine runs it inside engine state 6, one per
boss (the 32 callers of the dialogue start `0x8002217C` include one per boss, e.g. `0x800637A8` Web Spider and
`0x8006E260` Slash Beast; each passes engine `+0x2E` as the "seen" flag, so a retry already plays the short version).
The dialogue inside it runs through `0x80022730` and is skipped by the held-Start route (S011). The walk-in, the pose
and the gauge fill have no pad reader, so each boss would need its own terminal step read from its state table before
a Start skip could enter it. The ending's owner is not identified (engine states 10 `0x80020464` and 11 `0x80023A54` are unread).

## What a fix needs

1. A boss-room arrival in `StageWarp`: the boss door's checkpoint is not in the room-entry list, so the arrival must
   come from the boss door object (body `+0xC4`) or the room the boss trigger lives in, read from the stage tables.
2. Per boss, the entrance states and the state its gauge fill hands over to (the fight), and what the skipped states
   set (engine `+0x24` enable_boss, the gauge value), before a skip enters that state.

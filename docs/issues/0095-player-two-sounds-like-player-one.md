---
id: "0095"
title: "The second player makes the first player's sounds and voice"
status: resolved
symptom: "in co-op the second character plays the sounds and voice of the first"
state_items: []
tags: [co-op,audio,user-report]
created: 2026-12-29
updated: 2026-12-31
---

A player's report on RecompLauncher, passed on by the user on 2026-12-29: with X and Zero together, each must use the sounds and the voice
of its own character.

Cause: a hunter's archive carries two sample banks, movement and weapon sounds and the voice. Only player 1's are in sound RAM, which has no
room left for the other's.
Fix: `coop::CounterpartSounds` keeps the other hunter's samples in a second sound RAM of the host (psxport `writeHostSamples`), and a sound
call made for player 2 reads that hunter's bank.
Seen on 2026-12-29 in Web Spider's stage, X with Zero and Zero with X: attack, jump, dash and charge of player 2 sound as they do when that
hunter is player 1. Left: both players share the game's few voices for such sounds, so one can cut the other's short.

Released in v0.4.4 and answered on RecompLauncher (report 240163) on 2026-12-31.

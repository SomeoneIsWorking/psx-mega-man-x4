---
id: 83
title: Button prompts have squashed letters
status: resolved
symptom: on BUTTON CONFIG with an Xbox pad RT is a smear, LB and RB are tall and narrow, B reads like an 8
state_items: [S004]
tags: [prompts, ui]
created: 2026-12-23
updated: 2026-12-23
---

# 0083 — Button prompts have squashed letters

Reported by the user (2026-12-23) from the BUTTON CONFIG page.

The cause was in psxport's shared prompt drawing, which stretched each button over the bitmap it replaces: psxport issue
0268. The page itself is unchanged; its buttons now have one letter size and even shapes.

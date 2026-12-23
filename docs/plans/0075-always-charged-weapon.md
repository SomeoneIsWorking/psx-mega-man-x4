---
id: 75
title: A mod that keeps the weapon charged
status: done
created: 2026-12-22
updated: 2026-12-23
---

# 0075 — A mod that keeps the weapon charged

Asked for in player report `20261221-220530` (2026-12-21).

X's weapon charges without holding the button and the charged shot leaves on the next press of fire. Two options go
with it: only for the normal weapon, because a charged special weapon costs more ammunition, and one that silences
the sound that repeats while the charge is full.

## Done

`PSXPORT_X4_AUTO_CHARGE` ("X always charges": off, X-Buster, all weapons; off by default) and `PSXPORT_X4_QUIET_CHARGE`
("Silence the full charge"). Runs of 2026-12-23 on the Ally, hidden, 16:9, `ires=0`, sink 3840x2160, from the report's own state unless said otherwise. X charges with fire up and a press shoots the full charge; with a special weapon and
the arm part it charges on "all weapons" and not on "X-Buster"; the quiet setting takes the recorded sound's level from
about 1930 to 1450 RMS.

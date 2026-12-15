---
id: 64
title: Bug-report states written before the textures section do not load
status: resolved
created: 2026-12-05
updated: 2026-12-15
---

# 0064 — Bug-report states written before the textures section do not load

Found 2026-12-05 (Fedora) while reproducing 0063: every report state filed before psxport `d84e41a9`
(2026-12-02, "add(present): indexed replacement art and the textures state section") is refused at load on HEAD.

## Reproduction

`PSXPORT_LOAD_STATE=~/.config/megamanx4/bug-reports/20261203-200708/state.bin`
on a build of psx-mega-man-x4 `165f5dc` over psxport `d92e3168`:
`[boot:error] ... the file carries 16 sections and none of them is 'textures', which this machine needs`.

## Cause

`psxport/runtime/psx/state/machine_state.cpp` requires every entry of `kSections`, and `d84e41a9` added `textures`
to it, so the 2026-11-12 and 2026-12-03 reports (0050-0063) can only be loaded by a build over psxport `3811660e`.

A framework decision (psxport owns the state format); until then the reports are reproduced on a
build over a detached psxport worktree at the report's own revision.

Transcripts, 2026-12-05: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30) hit the same refusal and also found the x4.tasks section now at version 3, which refuses the version-2 report states; no psxport change since addresses it.

## Resolution

2026-12-15: the report states are no longer the route to a report. psxport `88dc2397` loads older bus layouts (8-10)
and files without the `textures` section, but these reports carry GPU layout 14 or older, which stays unreadable.
Each report is reached instead through the title's `warp` (stage/part/checkpoint, `game/debug/stage_warp.*`) and,
where needed, a short walk, and judged against its `screen.png`. The report's own RAM still answers where it was
and what the game was doing: `scratch/x4-reports/stateinfo.py` reads the `ram` section's bytes (stage, part,
checkpoint, X, camera and its bounds) without loading the state, and `objs.py`/`musicinfo.py` read the object pools
and the XA music machine the same way. That is how 0057, 0060-0062 and 0055 were placed.

2026-12-15: `x4.tasks` version 4 (0051's view: room, bar veils, seen world) still reads version 3, per psxport 0233
(`TitleState::oldestVersion`/`loadVersion`): a version-3 view loads with those fields at a stage entry's values (no
veil, nothing seen) and recentres on the next step. Proof (`scratch/x4-reports2/runs/sc3`, `statecompat.py`): a
version-4 save in the Web Spider secret area, rewritten to the version-3 layout, loads and the stage runs on 120
frames (offset 0, no veil); the version-4 save itself loads and resumes its bar fade from the saved level.

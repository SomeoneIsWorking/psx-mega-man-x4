---
id: 64
title: Bug-report states written before the textures section do not load
status: open
created: 2026-12-05
updated: 2026-12-05
---

# 0064 — Bug-report states written before the textures section do not load

Found 2026-12-05 (Fedora) while reproducing 0063: every report state filed before psxport `d84e41a9`
(2026-12-02, "add(present): indexed replacement art and the textures state section") is refused at load on HEAD.

## Reproduction

`PSXPORT_LOAD_STATE=~/.config/megamanx4/bug-reports/20261203-200708-ouch-i-can-t-progress-the-game-further-because-t/state.bin`
on a build of psx-mega-man-x4 `165f5dc` over psxport `d92e3168`:
`[boot:error] ... the file carries 16 sections and none of them is 'textures', which this machine needs`.

## Cause

`psxport/runtime/psx/state/machine_state.cpp` requires every entry of `kSections`, and `d84e41a9` added `textures`
to it, so the 2026-11-12 and 2026-12-03 reports (0050-0063) can only be loaded by a build over psxport `3811660e`.

A framework decision (psxport owns the state format); until then the reports are reproduced on a
build over a detached psxport worktree at the report's own revision.

Transcripts, 2026-12-05: the 2026-12-05 fix pass (workflow wf_0a0600bc-c30) hit the same refusal and also found the x4.tasks section now at version 3, which refuses the version-2 report states; no psxport change since addresses it.

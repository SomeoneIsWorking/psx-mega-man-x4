---
id: "0091"
title: The takes of the trailer, filmed by one command
status: done
created: 2026-12-25
updated: 2026-12-25
---
# The takes of the trailer

psxport plan 0294, for Mega Man X4: what the port adds, filmed from the running game. The cut, the captions and the music are made elsewhere.

`tools/trailer.py` holds every take: the place it starts from, the presses at each picture, and the setting it compares. It drives psxport's
`tools/port/film.py` and writes `scratch/film/takes/<name>.mov` (1920x1080, 60 pictures a second). On the Ally:

    python3 coord/ally.py run psx-mega-man-x4 --jobs 8 --minutes 55 -- python3 tools/trailer.py

- **No pair for resolution or 60 fps.** The game is 2D and runs at 60 of its own.
- **The hunter** is chosen on the player select, so X's takes and Zero's are two runs. Writing the character byte before a warp loads the other
  hunter's archives and hangs.
- **Co-op.** Player 2 is not in a saved state. Every take loads its state with co-op off, so that the player 2 of the take before leaves, and he joins
  again in the take.
- **Speed.** At three times the speed the take is filmed at 180 pictures a second and then put at 60, so it lasts as long as it does for the player.
- **Touch, 4:3 and the menu** get a run each: they are read when the game starts, or cannot be put away.
- **Sound.** The game has no music volume. `SetCdVolume` (`0x80018FD0`) called with 0 before a state is saved leaves the effects alone.
- **A stage that opens with a talk** (0/1/0) never counts as landed; take another part of it.

`tools/trailer.py` steered the player by scripted button presses and was removed on 2026-12-30: nothing simulates a press (psxport issue
0326). The next takes come from the title's own demos and from commands. What follows is how the first ones were made.

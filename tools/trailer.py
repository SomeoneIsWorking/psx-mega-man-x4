#!/usr/bin/env python3
"""Films the takes of the trailer (plan 0091): one command makes every take again.

    python3 tools/trailer.py                      every take, into scratch/film/takes/<name>.mov
    python3 tools/trailer.py coop wide1           these only
    python3 tools/trailer.py --list

It needs the built product (build/agent), the disc (the title's DISC variable), ffmpeg and a display (headless
gamescope); the workspace's `ally.py run` gives all of them. A *moment* is a place reached by a warp and saved as a
state; the takes of one moment start from the same frame, so with the same presses two of them match picture by
picture. The filming itself is psxport's tools/port/film.py.

The game has no volume of its own for the music, so its CD volume is set to 0 before a moment is saved.
"""

from __future__ import annotations

import argparse
import os
import subprocess
import sys
import time
from collections.abc import Mapping
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "external/psxport/tools/port"))

import film  # noqa: E402

OUT = ROOT / "scratch/film/takes"
SETTINGS = {"aspect": "1", "ires": "0", "PSXPORT_X4_SKIP": "1"}
AT_START = ("aspect", "touch_controls")  # read when the game starts, or never put away: a run for each
ENGINE = 0x801721C0  # state, sub-state
IN_STAGE, PLAYING = 6, 0
STAGE_INTRO = ENGINE + 0x1C  # not 0 until he has landed
CAMERA_RUNS = 0x801419F4
MENU = 0x80173C70  # its state, sub-state (GameInfo)
PLAYER_SELECT = (6, 2)
BRIEFING = (3, 9)  # the engine's states while Hunter Headquarters talk
X, ZERO = 0, 1
SET_CD_VOLUME = "80018FD0"
PORT = 6150  # of the control channel; no other title films on it
BUTTONS = ("up", "down", "left", "right", "x", "o", "sq", "t", "l1", "r1", "r2", "start")

Event = tuple[int, str]


@dataclass(frozen=True)
class Moment:
    place: str  # stage/part/checkpoint of `warp`
    hunter: int = X
    prepare: tuple[Event, ...] = ()  # commands at a game frame after the landing
    wait: int = 30  # then game frames until it is saved
    settings: Mapping[str, str] = field(default_factory=dict)


@dataclass(frozen=True)
class Take:
    moment: str
    pictures: int
    events: tuple[Event, ...] = ()
    settings: Mapping[str, str] = field(default_factory=dict)
    alone: bool = False  # leaves a menu open: a run of its own
    rate: int = film.FPS  # pictures the game shows in a second: 180 at three times the speed


def hold(button: str, begin: int, end: int, player: str = "") -> tuple[Event, ...]:
    return ((begin, f"press {button} {player}".strip()), (end, f"release {button} {player}".strip()))


def fire(first: int, last: int, every: int, player: str = "", held: int = 4) -> tuple[Event, ...]:
    """Shots, or cuts of the saber, from `first` to `last`."""
    return tuple((at, f"tap sq {held} {player}".strip()) for at in range(first, last, every))


def jumps(*times: int, player: str = "", held: int = 18) -> tuple[Event, ...]:
    return tuple((at, f"tap x {held} {player}".strip()) for at in times)


def dashes(*times: int, player: str = "p2", held: int = 26) -> tuple[Event, ...]:
    return tuple((at, f"tap o {held} {player}".strip()) for at in times)


COOP = {"PSXPORT_X4_COOP": "1"}
JOIN = (30, "tap start 6 p2")


def charge(begin: int, end: int, player: str = "") -> tuple[Event, ...]:
    """X's charged shot: Attack held, then let go."""
    return hold("sq", begin, end, player)


# Both walk right and fight, player 2 from the join on; the leash keeps them on one screen.
X_LEADS = (JOIN, *hold("right", 125, 650), *hold("right", 118, 650, "p2"), *fire(60, 200, 18), *charge(215, 300), *fire(320, 430, 18), *charge(440, 530),
           *fire(545, 650, 18), *jumps(180, 260, 350, 440, 530), *fire(95, 650, 24, "p2", 6), *dashes(150, 330, 500),
           *jumps(205, 285, 375, 455, 545, 600, player="p2"))
ZERO_LEADS = (JOIN, *hold("right", 125, 650), *hold("right", 118, 650, "p2"), *fire(60, 650, 24, held=6), *dashes(150, 330, 500, player=""),
              *jumps(180, 260, 350, 440, 530), *fire(95, 200, 18, "p2"), *charge(215, 300, "p2"), *fire(320, 430, 18, "p2"),
              *charge(440, 530, "p2"), *fire(545, 650, 18, "p2"), *jumps(205, 285, 375, 455, 545, 600, player="p2"))

JUNGLE = (*hold("right", 4, 290), *jumps(62, 150, 230), *fire(20, 290, 26))
CHASE = (*fire(20, 290, 20), *jumps(110, 200))
FALL = (*hold("right", 4, 206), *jumps(50, 125), *fire(20, 200, 25))
NARROW = {"aspect": "0"}
# Of a 1920x1080 picture (game/runtime/controls.cpp).
DASH_JUMP, FIRE = "1780 910", "1520 690"


def thumb(down: int, last: int) -> tuple[Event, ...]:
    """The stick held right."""
    return ((down, "touch 0 down 300 790"), (down + 4, "touch 0 move 370 790"), (down + 8, "touch 0 move 430 790"), (last, "touch 0 up 430 790"))



def after(time: int, events: tuple[Event, ...]) -> tuple[Event, ...]:
    return tuple((time + at, command) for at, command in events)


MOMENTS: dict[str, Moment] = {
    "train2": Moment("8/1/0", X, wait=60, settings=COOP),
    "jungle2": Moment("1/0/0", X, wait=60, settings=COOP),
    "cave2": Moment("4/0/0", ZERO, wait=60, settings=COOP),
    "jungle3": Moment("1/0/0", ZERO, wait=60, settings=COOP),
    "jungle": Moment("1/0/0", X, wait=60),
    "snow": Moment("2/0/0", ZERO, wait=60),
    "chase": Moment("5/0/0", X, wait=20),
    "fleet": Moment("7/0/0", X, wait=60),
    "last": Moment("7/0/0", X, ((1, "w8 80172204 0"),), 60),  # no life left
    "briefing": Moment(""),  # saved on the way into the game
}

TAKES: dict[str, Take] = {
    "coop-train": Take("train2", 660, X_LEADS),
    "coop-jungle": Take("jungle2", 660, X_LEADS),
    "coop-cave": Take("cave2", 660, ZERO_LEADS),
    "coop-falls": Take("jungle3", 660, ZERO_LEADS),
    "skip": Take("briefing", 420, hold("start", 90, 410)),
    "end-coop": Take("jungle2", 540, ((4, "tap start 6 p2"),)),
    "end-jungle": Take("jungle", 420),
    "end-snow": Take("snow", 420),
    "wide1": Take("jungle", 300, JUNGLE),
    "wide1-4x3": Take("jungle", 300, JUNGLE, NARROW),
    "wide2": Take("chase", 300, CHASE),
    "wide2-4x3": Take("chase", 300, CHASE, NARROW),
    "void-off": Take("fleet", 420, FALL),
    "void-on": Take("fleet", 420, FALL, {"PSXPORT_X4_VOID_OUT": "1"}),
    "speed-1x": Take("chase", 300, CHASE),
    "speed-3x": Take("chase", 240, ((0, "key 53 down"), *fire(20, 700, 20), *jumps(110, 200, 320, 430, 520, 620), (716, "key 53 up")), rate=180),
    "quick": Take("fleet", 480, ((14, "key f5 tap"), *after(20, FALL), (252, "key f9 tap"), *hold("right", 300, 412), *jumps(346), *fire(310, 470, 25))),
    "lives": Take("last", 720, ((10, "tap start"), (80, "tap start"), *after(130, FALL)), {"PSXPORT_INFINITE_LIVES": "1"}),
    # The pause menu's OPTION; co-op, infinite lives and void-outs switched on; then a key for Attack.
    "menu": Take("jungle", 730, ((20, "tap start"), (70, "tap down"), (110, "tap x"), (235, "key down tap"), (260, "key return tap"),
                                 (305, "key right tap"), (332, "key down tap"), (350, "key right tap"), (377, "key down tap"), (395, "key right tap"),
                                 (440, "key escape tap"), (465, "key down tap"), (482, "key down tap"), (507, "key return tap"),
                                 *((540 + 12 * n, "key down tap") for n in range(5)), (620, "key return tap"), (670, "key g tap")), alone=True),
    "touch": Take("jungle", 300, (*thumb(20, 290), (60, f"touch 1 tap {DASH_JUMP} 20"), (130, f"touch 1 tap {FIRE} 6"), (160, f"touch 1 tap {DASH_JUMP} 20"),
                                  (230, f"touch 1 tap {FIRE} 6"), (250, f"touch 1 tap {FIRE} 6")), {"touch_controls": "1"}, alone=True),
}


class Stage(film.Film):
    """One run of the game."""

    def __init__(self, hunter: int, start: Mapping[str, str], out: Path, size: tuple[int, int] = (1920, 1080)) -> None:
        disc = next(value for name, value in sorted(os.environ.items()) if name.endswith("DISC"))
        super().__init__(ROOT / "build/agent/bin/megamanx4_port", out, disc=disc, settings={**SETTINGS, **start}, size=size,
                         port=PORT)
        self.scale = size[0] / 1920
        self.applied: dict[str, str] = {}
        self.wait(200)
        self._begin(hunter)
        self.until_landed()
        self.save("base")

    def _begin(self, hunter: int) -> None:
        """From the title into the first stage, by way of the player select and the briefing."""
        chosen = briefed = False
        for _ in range(200):
            if self.playing():
                return
            if not chosen and self.states(MENU) == PLAYER_SELECT and self.byte(ENGINE) == 1:
                self.wait(60)
                if hunter == ZERO:
                    self.send("tap right 6")
                    self.wait(40)
                chosen = True
            if not briefed and self.states(ENGINE) == BRIEFING:
                self.wait(30)
                self.send(f"call {SET_CD_VOLUME} 0")
                self.save("briefing")
                briefed = True
            self.send("tap start 6")
            self.wait(30)
        raise RuntimeError("no stage began")

    def byte(self, address: int) -> int:
        return self.client.word(address & ~3) >> (address & 3) * 8 & 0xFF

    def states(self, address: int) -> tuple[int, int]:
        return self.byte(address), self.byte(address + 1)

    def playing(self) -> bool:
        return self.states(ENGINE) == (IN_STAGE, PLAYING)

    def until_landed(self) -> None:
        for _ in range(400):
            if self.playing() and self.byte(STAGE_INTRO) == 0 and self.byte(CAMERA_RUNS) != 0:
                return
            self.wait(10)
        raise RuntimeError("nobody landed")

    def state(self, name: str) -> Path:
        return self.out / f"{name}.state"

    def save(self, name: str) -> None:
        reply = self.send(f"state save {self.state(name)}")
        if "saved" not in reply:
            raise RuntimeError(f"{name}: {reply}")

    def load(self, name: str) -> None:
        reply = self.send(f"state load {self.state(name)}")
        if "loaded" not in reply:
            raise RuntimeError(f"{name}: {reply}")

    def step(self, frames: int) -> None:
        """So many frames of a paused game."""
        end = self.client.frame() + frames
        if frames > 0:
            self.send(f"step {frames}")
        while self.client.frame() < end:
            time.sleep(0.005)

    def let_go(self) -> None:
        for button in BUTTONS:
            self.send(f"release {button}")
            self.send(f"release {button} p2")

    def apply(self, settings: Mapping[str, str]) -> None:
        for name in self.applied.keys() - settings.keys():
            self.send(f"cvar {name}")
        for name, value in settings.items():
            self.send(f"cvar {name} {value}")
        self.applied = dict(settings)

    def make(self, name: str) -> None:
        moment = MOMENTS[name]
        self.apply(moment.settings)
        self.send("play")
        self.load("base")
        self.wait(5)
        print(f"[trailer] {name}: {self.send('warp ' + moment.place)}", flush=True)
        self.wait(30)
        self.until_landed()
        self.send("pause")
        now = 0
        for at, command in moment.prepare:
            self.step(at - now)
            now = at
            self.let_go() if command == "stop" else self.send(command)
        self.let_go()
        self.step(moment.wait)
        self.send(f"call {SET_CD_VOLUME} 0")
        self.save(name)
        self.send("play")

    def placed(self, command: str) -> str:
        """A touch given for 1920x1080, at this film's size."""
        words = command.split()
        if words[0] == "touch":
            words[3:5] = [str(round(int(word) * self.scale)) for word in words[3:5]]
        return " ".join(words)

    def shoot(self, name: str, take: Take) -> None:
        during = {**MOMENTS[take.moment].settings, **take.settings}
        self.apply({})  # with co-op off, the player 2 of the take before leaves
        self.wait(10)
        self.apply({key: value for key, value in during.items() if key not in AT_START})
        if "touch_controls" in take.settings:  # the buttons come with the first touch
            for _ in range(2):
                self.send("touch 3 tap 300 110 4")
                self.wait(60)
        self.send("pause")
        self.load(take.moment)
        self.step(4)  # the picture that stood before the load is gone
        # Pictures are counted in the finished take, events in the game's own frames; it shows `rate` of them in a second.
        shown = take.pictures * take.rate // film.FPS
        normal, film.FPS = film.FPS, take.rate
        try:
            made = self.take(name, shown, ((0, "play"), *((at, self.placed(command)) for at, command in take.events), (shown, "pause")))
        finally:
            film.FPS = normal
        if take.rate != film.FPS:
            even = made.with_suffix(".even.mov")
            subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", str(made), "-r", str(film.FPS), "-c:v", "libx264", "-preset",
                            "veryfast", "-crf", "8", "-pix_fmt", "yuv444p", "-c:a", "copy", str(even)], check=True)
            even.replace(made)
        self.let_go()
        self.send("play")
        print(f"[trailer] {name}: done", flush=True)


def run_of(name: str) -> tuple[bool, int, str, tuple[tuple[str, str], ...]]:
    """What two takes must share to be filmed in one run; the plain ones come first and save the moments."""
    take = TAKES[name]
    start = tuple((key, take.settings[key]) for key in AT_START if key in take.settings)
    return bool(start), MOMENTS[take.moment].hunter, name if take.alone else "", start


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("takes", nargs="*", help="names of --list; all of them if none is given")
    parser.add_argument("--list", action="store_true", help="the takes: name, moment, length in pictures")
    parser.add_argument("--out", type=Path, default=OUT)
    parser.add_argument("--size", default="1920x1080", help="a smaller one for a trial")
    options = parser.parse_args()
    wanted = options.takes or list(TAKES)
    if unknown := [name for name in wanted if name not in TAKES]:
        parser.error(f"no take {', '.join(unknown)}")
    if options.list:
        for name in wanted:
            print(f"{name:16} {TAKES[name].moment:12} {TAKES[name].pictures}")
        return 0
    width, height = map(int, options.size.split("x"))
    runs = {run_of(name) for name in wanted}
    # A moment is saved by a plain run of its hunter, also when only a take of another run wants it.
    runs |= {(False, hunter, "", ()) for _, hunter, _, _ in runs}
    for run in sorted(runs):
        plain, hunter = run[1:] == (run[1], "", ()), run[1]
        with Stage(hunter, dict(run[3]), options.out.resolve(), (width, height)) as stage:
            for moment in dict.fromkeys(TAKES[name].moment for name in wanted) if plain else ():
                if MOMENTS[moment].place and MOMENTS[moment].hunter == hunter:
                    stage.make(moment)
            for name in wanted:
                if run_of(name) == run:
                    stage.shoot(name, TAKES[name])
    return 0


if __name__ == "__main__":
    sys.exit(main())

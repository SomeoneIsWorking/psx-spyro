"""Films the takes of the trailer (plan 0294): one command makes every take again.

    python3 tools/trailer.py                      every take, into scratch/film/takes
    python3 tools/trailer.py camera grass-on      these only
    python3 tools/trailer.py --list

Takes that differ in one setting start from one saved state with the same presses, so they match picture by picture.
Needs the built product (build/agent), ffmpeg, a display (headless gamescope) and the discs in PSXPORT_SPYRO*_DISC.
The filming itself is psxport's tools/port/film.py; the takes are cut with re-harness tools/trailer_cut.py.
"""

from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys
import time
from collections.abc import Callable
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, os.environ.get("PSXPORT", str(ROOT / "external/psxport")) + "/tools/port")

import film  # noqa: E402

# On the Ally, coord/ally_run.py names the product, the disc folder and the output folder.
PRODUCT = Path(os.environ.get("EXE", ROOT / "build/agent/bin/spyro_port"))
OUT = Path(os.environ.get("OUT", ROOT / "scratch/film/takes"))
DISCS = {1: "PSXPORT_SPYRO_DISC", 2: "PSXPORT_SPYRO2_DISC", 3: "PSXPORT_SPYRO3_DISC"}
# The word that is 0 while the game is played (titles/*/core).
GAME_STATE = {1: 0x800757D8, 2: 0x800681C8, 3: 0x8006E344}
LEVEL = {1: 0x8007596C, 2: 0x80066F90, 3: 0x8006C5BC}
# No music and no voices (the games' own options), and no death ends the session.
SETTINGS = {
    "aspect": "1",
    "fps60": "1",
    "ires": "0",
    "spyro_music_volume": "0",
    "spyro_voices_off": "1",
    "PSXPORT_INFINITE_LIVES": "1",
}

Event = tuple[int, str]


def hold(button: str, begin: int, end: int) -> list[Event]:
    return [(begin, f"press {button}"), (end, f"release {button}")]


def stick(value: int, begin: int, end: int) -> list[Event]:
    """The right stick to the side: the camera."""
    return [(begin, f"gamepad axis rightx {value}"), (end, "gamepad axis rightx 0")]


@dataclass(frozen=True)
class Take:
    name: str
    start: str
    pictures: int  # of the finished take, at 60 a second
    events: list[Event] = field(default_factory=list)
    grass: bool = False  # more vegetation and real shadows
    ires: int = 0
    straight: bool = True  # Steady 3D
    skip: int = 4  # frames of the game before the first picture, so that it is the loaded place
    settings: dict[str, str] = field(default_factory=dict)  # read when a run starts: a run for each set
    rate: int = film.FPS  # pictures the game shows in a second of its time


class Stage(film.Film):
    """One run of one game."""

    def __init__(self, game: int, settings: dict[str, str]) -> None:
        self.game_state, self.level = GAME_STATE[game], LEVEL[game]
        super().__init__(PRODUCT, OUT, disc=os.environ[DISCS[game]], settings=SETTINGS | settings)

    def playing(self) -> bool:
        return self.client.word(self.game_state) == 0

    def warp(self, place: str) -> None:
        self.wait(200)  # the title screen; an attract demo follows it
        reply = self.send(f"warp {place}")
        if not (armed := re.search(r"armed (?:for|in) level (\d+)", reply)):
            raise RuntimeError(f"warp {place}: {reply}")
        self.wait(100)
        for turn in range(300):
            if self.playing() and self.client.word(self.level) == int(armed[1]):
                self.wait(300)  # the counters shown on arrival leave
                if self.playing():
                    return
            elif turn % 5 == 4:  # past a picture that waits for a press
                self.send("tap x 4")
            self.wait(20)
        raise RuntimeError(f"warp {place}: gameplay did not begin")

    def shoot(self, take: Take) -> None:
        if take.settings == TOUCHED:  # the buttons come with the first touch
            self.send("play")
            for _ in range(2):  # one alone does not always bring them
                self.send("touch 3 tap 900 330 4")
                self.wait(60)
        self.send("pause")
        if "loaded" not in (reply := self.send(f"state load {state(take.start)}")):
            raise RuntimeError(f"{take.name}: {reply}")
        for name in ("more_vegetation", "real_shadows"):
            self.send(f"cvar {name} {int(take.grass)}")
        self.send(f"cvar steady_3d {int(take.straight)}")
        self.send(f"setires {take.ires}")
        self.send(f"step {take.skip}")
        time.sleep(0.5 + take.skip / 15)
        # Pictures and presses are counted in the finished take; the game shows `rate` of them in a second.
        share = take.rate / film.FPS
        events = [(max(2, round(at * share)), line) for at, line in take.events]
        film.FPS, normal = take.rate, film.FPS
        try:
            made = self.take(take.name, round(take.pictures * share), [(1, "play"), *events])
        finally:
            film.FPS = normal
        if take.rate != film.FPS:
            even = made.with_suffix(".even.mov")
            subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", str(made), "-r", str(film.FPS), "-c:v", "libx264", "-preset",
                            "veryfast", "-crf", "8", "-pix_fmt", "yuv444p", "-c:a", "copy", str(even)], check=True)
            even.replace(made)
        for button in ("up", "down", "left", "right", "x", "o", "sq", "t"):
            self.send(f"release {button}")


def state(start: str) -> Path:
    return OUT / f"{start}.state"


def paced(ticks: list[Event], pictures: float) -> list[Event]:
    """Presses counted in the game's own frames, in a take that shows each for `pictures`."""
    return [(round(tick * pictures), line) for tick, line in ticks]


def at(place: str, *moves: Event) -> Callable[[Stage], None]:
    """A warp, then commands, each with the pictures to wait after it."""

    def go(stage: Stage) -> None:
        stage.warp(place)
        for pictures, line in moves:
            print(f"[trailer] {line}: {stage.send(line)}", flush=True)
            stage.wait(pictures)

    return go


@dataclass(frozen=True)
class Start:
    game: int
    reach: Callable[[Stage], None]


# In the order a run reaches them; a game's first one is reached from its title screen.
STARTS = {
    "artisans": Start(1, at("0/0/0")),
    "fountain": Start(1, at("0/0/0", (150, "spyro-at 76500 43766 6900 2048"))),
    "dream-weavers": Start(1, at("4/0/0")),
    "summer-forest": Start(2, at("0/0/0")),
    "colossus": Start(2, at("0/3/0")),
    "sunrise-spring": Start(3, at("0/0/0")),
}


# Spyro 2's touch buttons in a 1920x1080 picture (game/ui/controls.cpp).
JUMP, FLAME, CHARGE = "1680 770", "1733 505", "1410 818"
TOUCHES: list[Event] = [
    (14, "touch 1 down 290 770"),
    (18, "touch 1 move 290 730"),
    (22, "touch 1 move 290 690"),
    (45, f"touch 2 tap {CHARGE} 6"),  # it stays on until the next tap; off before the glide, which it would end in the stream
    (62, f"touch 2 tap {JUMP} 8"),
    (72, f"touch 3 tap {CHARGE} 6"),
    (82, f"touch 2 tap {JUMP} 16"),
    (205, f"touch 2 tap {FLAME} 8"),
    (240, "touch 1 up 290 690"),
]

DREAM_RUN = [*hold("up", 8, 190), *hold("x", 95, 108)]
FOUNTAIN_RUN = [*hold("right", 8, 75), *hold("left", 80, 205), *hold("sq", 95, 205), *hold("x", 150, 163), *hold("down", 210, 262)]
COLOSSUS_RUN = [*hold("left", 8, 30), *hold("up", 20, 200), *hold("sq", 50, 200), *hold("x", 110, 122)]
# The camera turns and tilts while he runs.
CAMERA_RUN = [*hold("up", 8, 390), *stick(17000, 20, 200), *stick(-21000, 215, 385), (60, "gamepad axis righty -14000"), (110, "gamepad axis righty 0"),
              (250, "gamepad axis righty 14000"), (300, "gamepad axis righty 0"), *[(tick, "tap x 6") for tick in (130, 330)]]
PLAZA_RUN = [*hold("left", 8, 250), *stick(9000, 8, 250)]
# In game frames, so that the run is the same one at three times the speed. The key left of 1 is held.
SPRING_RUN = [*hold("up", 6, 190), *hold("right", 10, 16), *[(tick, "tap x 6") for tick in range(40, 190, 26)],
              *hold("left", 190, 352), *hold("sq", 204, 352)]
FASTER = [(3, "key 53 down"), (356, "key 53 up")]
QUICK = [(15, "key f5"), *hold("up", 45, 100), *hold("right", 90, 200), *hold("sq", 95, 170), (212, "key f9"), *hold("up", 262, 330)]
NARROW = {"aspect": "0"}
AS_IT_WAS = {"fps60": "0"}
TOUCHED = {"touch_controls": "1"}  # as always, but in a run of its own: the buttons stay once they are drawn

TAKES = [
    Take("wide1", "dream-weavers", 210, DREAM_RUN),
    Take("wide1-4x3", "dream-weavers", 210, DREAM_RUN, settings=NARROW),
    Take("camera", "artisans", 400, CAMERA_RUN, grass=True),
    Take("camera3", "sunrise-spring", 400, CAMERA_RUN, grass=True),
    Take("grass-off", "fountain", 270, FOUNTAIN_RUN),
    Take("grass-on", "fountain", 270, FOUNTAIN_RUN, grass=True),
    Take("quick", "dream-weavers", 340, QUICK, grass=True),
    Take("end1", "fountain", 400, grass=True),
    Take("wide2", "colossus", 240, COLOSSUS_RUN),
    Take("wide2-4x3", "colossus", 240, COLOSSUS_RUN, settings=NARROW),
    Take("fps-60", "summer-forest", 240, PLAZA_RUN),
    Take("fps-30", "summer-forest", 240, PLAZA_RUN, settings=AS_IT_WAS, rate=30),
    Take("sharp", "colossus", 240, stick(-24000, 5, 230)),
    Take("sharp-original", "colossus", 240, stick(-24000, 5, 230), ires=1, straight=False),
    Take("touch", "summer-forest", 255, TOUCHES, grass=True, settings=TOUCHED),
    Take("end2", "summer-forest", 400, grass=True),
    # Three times 30 frames a second: 90 pictures of the game in each second of the take.
    Take("speed-3x", "sunrise-spring", 240, paced([*FASTER, *SPRING_RUN], 2 / 3), grass=True, rate=90),
    Take("speed-1x", "sunrise-spring", 480, paced([event for event in SPRING_RUN if event[0] < 240], 2)),
    Take("end3", "sunrise-spring", 400, skip=75),
]


def film_selector() -> None:
    """The game selector, once all three title screens run in it."""
    discs = {name: os.environ[name] for name in DISCS.values()}
    with film.Film(PRODUCT, OUT, disc=None, settings=SETTINGS, environment=discs) as run:
        time.sleep(80)
        run.take("selector", 475, [(110, "key right tap"), (230, "key right tap"), (350, "key left tap")])
        print("[trailer] selector: done", flush=True)


def film_all(names: list[str]) -> None:
    wanted = [take for take in TAKES if not names or take.name in names]
    runs = sorted({(STARTS[take.start].game, tuple(take.settings.items())) for take in wanted})
    games = {game for game, _ in runs}
    for game in sorted(games):
        kinds = [settings for number, settings in runs if number == game]
        needed = {take.start for take in wanted if STARTS[take.start].game == game}
        for settings in [(), *(kind for kind in kinds if kind)]:  # the plain run saves the states the others load
            with Stage(game, dict(settings)) as stage:
                if not settings:
                    for name, start in STARTS.items():
                        if name in needed:
                            start.reach(stage)
                            print(f"[trailer] {name}: {stage.send(f'state save {state(name)}')}", flush=True)
                else:
                    stage.warp("0/0/0")  # a state loads over gameplay
                for take in wanted:
                    if STARTS[take.start].game == game and tuple(take.settings.items()) == settings:
                        stage.shoot(take)
                        print(f"[trailer] {take.name}: done", flush=True)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("takes", nargs="*", help="names of --list; all of them if none is given")
    parser.add_argument("--list", action="store_true", help="the takes: name, start, length in pictures")
    args = parser.parse_args()
    if unknown := set(args.takes) - {take.name for take in TAKES} - {"selector"}:
        parser.error(f"no take {', '.join(sorted(unknown))}")
    if args.list:
        print(f"{'selector':16} all three {'':12} 475")
        for take in TAKES:
            print(f"{take.name:16} Spyro {STARTS[take.start].game}  {take.start:14} {take.pictures}")
        return 0
    if not args.takes or "selector" in args.takes:
        film_selector()
    if args.takes != ["selector"]:
        film_all(args.takes)
    return 0


if __name__ == "__main__":
    sys.exit(main())

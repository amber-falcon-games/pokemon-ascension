#!/usr/bin/env python3
"""F034a gym regression: play each gym leader battle headless, AI vs AI, from its checkpoint.

Usage: python3 -I tools/ascension/shots/gym_regression.py GBASHOT ROM [--gyms 1,2,...,9] [--presses N] [--seed-shift K] [--difficulty easy|normal|hard] [--log-dir DIR]

GBASHOT is the gbashot binary (see README.md); ROM is a dev build (the debug menu is needed).
For each gym it loads the checkpoint (R+START -> Checkpoints -> Gym N), then R+START -> Gym leader
(auto), presses A to advance the battle text, and prints the game's CAMPAIGN start/end lines.
"Gym" 9 is the League checkpoint (F034d): the Elite Four and the Champion, five battles in a row,
each with the party healed.
Exit status is 1 if any gym produced no CAMPAIGN end line (crash, assert or out of presses).
--seed-shift changes the first wait, which shifts the game's RNG, to try other battle rolls.
--difficulty sets it after the checkpoint loads (R+START -> Difficulty (cycle): Normal -> Hard -> Easy).
--log-dir keeps each run's full game log (DIR/gymN.log) for diagnosing a stall.
"""
import os
import subprocess
import sys
import tempfile

# Debug menu order (src/debug.c): main menu row 0 is Checkpoints..., row 2 is Gym leader (auto).
# The Checkpoints submenu lists Start, Poke Balls, then Gym 1..8.
GYM_LEADER_AUTO_ROW = 2
DIFFICULTY_ROW = 3
DIFFICULTY_PRESSES = {"normal": 0, "hard": 1, "easy": 2}   # cycles from Normal


LEAGUE = 9
LEAGUE_BATTLES = 5


def script(gym, presses, seed_shift, difficulty="normal"):
    lines = [f"wait {240 + seed_shift}", "press START", "wait 240", "press START", "wait 600",
             "press SELECT", "wait 900"]
    # F038d: skip the montage with START (pressed a few times: it is ignored during fades), wait out
    # the truck ride, walk out of the truck.
    lines += ["press START", "wait 60"] * 3 + ["wait 600"] + ["hold RIGHT 20", "wait 10"] * 4 + ["wait 120"]
    lines += ["press A", "wait 80"] * 24   # F038a: Mom's welcome at the truck (the debug menu waits for it)
    lines += ["hold R+START 8", "wait 60", "press A", "wait 40"]
    lines += ["press DOWN", "wait 10"] * (gym + 1)   # Start, Poke Balls, Gym 1..8, League
    lines += ["press A", "wait 600"]
    for _ in range(DIFFICULTY_PRESSES[difficulty]):
        lines += ["hold R+START 8", "wait 60"]
        lines += ["press DOWN", "wait 10"] * DIFFICULTY_ROW
        lines += ["press A", "wait 120", "press A", "wait 60"]
    for _ in range(LEAGUE_BATTLES if gym == LEAGUE else 1):
        lines += ["hold R+START 8", "wait 60"]
        lines += ["press DOWN", "wait 10"] * GYM_LEADER_AUTO_ROW
        lines += ["press A"]
        lines += ["wait 30", "press A"] * presses
        lines += ["wait 300"]
    lines += ["shot end"]
    return "\n".join(lines) + "\n"


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    gbashot, rom = argv[1], argv[2]
    gyms, presses, seed_shift, difficulty, log_dir = list(range(1, 10)), 9000, 0, "normal", None
    args = argv[3:]
    while args:
        flag = args.pop(0)
        if flag == "--gyms":
            gyms = [int(g) for g in args.pop(0).split(",")]
        elif flag == "--presses":
            presses = int(args.pop(0))
        elif flag == "--seed-shift":
            seed_shift = int(args.pop(0))
        elif flag == "--log-dir":
            log_dir = args.pop(0)
            os.makedirs(log_dir, exist_ok=True)
        elif flag == "--difficulty":
            difficulty = args.pop(0).lower()
            if difficulty not in DIFFICULTY_PRESSES:
                print("difficulty must be easy, normal or hard")
                return 2
        else:
            print(f"unknown option {flag}")
            return 2
    failed = False
    env = dict(os.environ, GBASHOT_GAME_LOG="1")
    with tempfile.TemporaryDirectory() as tmp:
        for gym in gyms:
            path = os.path.join(tmp, f"gym{gym}.shots")
            with open(path, "w") as f:
                f.write(script(gym, presses, seed_shift, difficulty))
            outdir = os.path.join(log_dir or tmp, f"gym{gym}")
            os.makedirs(outdir, exist_ok=True)   # gbashot writes the end screenshot here
            out = subprocess.run([gbashot, rom, path, outdir], env=env,
                                 capture_output=True, text=True).stderr
            if log_dir:
                with open(os.path.join(log_dir, f"gym{gym}.log"), "w") as f:
                    f.write(out)
            results = [l for l in out.splitlines() if l.startswith(("CAMPAIGN", "DIFFICULTY")) or "makes a comeback" in l]
            for line in results:
                print(f"Gym {gym}: {line}")
            expected = LEAGUE_BATTLES if gym == LEAGUE else 1
            if sum(l.startswith("CAMPAIGN end") for l in results) < expected:
                print(f"Gym {gym}: MISSING RESULT (crash, assert or out of presses)")
                failed = True
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))

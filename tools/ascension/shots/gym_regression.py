#!/usr/bin/env python3
"""F034a gym regression: play each gym leader battle headless, AI vs AI, from its checkpoint.

Usage: python3 -I tools/ascension/shots/gym_regression.py GBASHOT ROM [--gyms 1,2,...] [--presses N] [--seed-shift K]

GBASHOT is the gbashot binary (see README.md); ROM is a dev build (the debug menu is needed).
For each gym it loads the checkpoint (R+START -> Checkpoints -> Gym N), then R+START -> Gym leader
(auto), presses A to advance the battle text, and prints the game's CAMPAIGN start/end lines.
Exit status is 1 if any gym produced no CAMPAIGN end line (crash, assert or out of presses).
--seed-shift changes the first wait, which shifts the game's RNG, to try other battle rolls.
"""
import os
import subprocess
import sys
import tempfile

# Debug menu order (src/debug.c): main menu row 0 is Checkpoints..., row 2 is Gym leader (auto).
# The Checkpoints submenu lists Start, Poke Balls, then Gym 1..8.
GYM_LEADER_AUTO_ROW = 2


def script(gym, presses, seed_shift):
    lines = [f"wait {240 + seed_shift}", "press START", "wait 240", "press START", "wait 600",
             "press SELECT", "wait 900", "hold R+START 8", "wait 60", "press A", "wait 40"]
    lines += ["press DOWN", "wait 10"] * (gym + 1)
    lines += ["press A", "wait 600", "hold R+START 8", "wait 60"]
    lines += ["press DOWN", "wait 10"] * GYM_LEADER_AUTO_ROW
    lines += ["press A"]
    lines += ["wait 30", "press A"] * presses
    lines += ["shot end"]
    return "\n".join(lines) + "\n"


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    gbashot, rom = argv[1], argv[2]
    gyms, presses, seed_shift = list(range(1, 9)), 6000, 0
    args = argv[3:]
    while args:
        flag = args.pop(0)
        if flag == "--gyms":
            gyms = [int(g) for g in args.pop(0).split(",")]
        elif flag == "--presses":
            presses = int(args.pop(0))
        elif flag == "--seed-shift":
            seed_shift = int(args.pop(0))
        else:
            print(f"unknown option {flag}")
            return 2
    failed = False
    env = dict(os.environ, GBASHOT_GAME_LOG="1")
    with tempfile.TemporaryDirectory() as tmp:
        for gym in gyms:
            path = os.path.join(tmp, f"gym{gym}.shots")
            with open(path, "w") as f:
                f.write(script(gym, presses, seed_shift))
            out = subprocess.run([gbashot, rom, path, os.path.join(tmp, f"gym{gym}")], env=env,
                                 capture_output=True, text=True).stderr
            results = [l for l in out.splitlines() if l.startswith("CAMPAIGN") or "makes a comeback" in l]
            for line in results:
                print(f"Gym {gym}: {line}")
            if not any(l.startswith("CAMPAIGN end") for l in results):
                print(f"Gym {gym}: NO RESULT (crash, assert or out of presses; see {tmp} while running)")
                failed = True
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))

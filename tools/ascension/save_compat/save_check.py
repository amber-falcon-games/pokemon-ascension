#!/usr/bin/env python3
"""Release save check (F059): does a save made on an earlier build still load on this one?

  save_check.py [--from REF] [--to-rom ROM --to-elf ELF] [--keep]

1. Builds REF (default: the latest release tag) as a dev build in a temporary worktree under
   build/save-check/ (cached by commit).
2. Makes a save on it headlessly: New Game, the Hollow Grove dev checkpoint (a party), save.
   Then continues from that save on the same build and reads the game's save summary
   (gAscSaveCheck: party species, levels, experience, personalities, PC count and hash, money).
3. Continues from a copy of the same save on this build (build/pokemon-ascension.gba) and reads
   the summary again.
4. Passes when this build loads the save into the field and every Pokémon and the money are the
   same. A build from before F059 has no summary: then only this build's side is checked (it loads,
   the party is not empty and there are no Bad Eggs).

Needs libmgba and libpng (gbashot, tools/ascension/shots). Exit codes: 0 pass, 1 fail, 3 skipped
(no harness or no carry-forward release to compare with). Your own saves are never touched: the
check uses its own save files under build/save-check/.
"""
import argparse, os, re, shutil, struct, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
HERE = os.path.dirname(os.path.abspath(__file__))
WORK = os.path.join(ROOT, "build", "save-check")
GBASHOT_SRC = os.path.join(ROOT, "tools", "ascension", "shots", "gbashot.c")
GBASHOT = os.path.join(ROOT, "build", "tools", "gbashot")
# Saves from releases before this one never carry forward (F049, D096-2: start a new game).
FIRST_CARRY_FORWARD = (0, 11, 0)
MAGIC = 0x31435341


def say(msg):
    print(f"[save-check] {msg}", flush=True)


def run(cmd, **kw):
    return subprocess.run(cmd, check=True, text=True, **kw)


def build_harness():
    if os.path.exists(GBASHOT) and os.path.getmtime(GBASHOT) >= os.path.getmtime(GBASHOT_SRC):
        return True
    os.makedirs(os.path.dirname(GBASHOT), exist_ok=True)
    flags = []
    for pkg in ("libmgba", "mgba"):
        r = subprocess.run(["pkg-config", "--cflags", "--libs", pkg], capture_output=True, text=True)
        if r.returncode == 0:
            flags = r.stdout.split()
            break
    cmd = ["cc", "-O2", "-o", GBASHOT, GBASHOT_SRC] + flags + ["-lmgba", "-lpng"]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        say("cannot build the headless emulator (needs libmgba and libpng headers):")
        print(r.stderr.strip()[-800:])
        return False
    return True


def version_of(tag):
    m = re.fullmatch(r"v(\d+)\.(\d+)\.(\d+)", tag)
    return tuple(int(x) for x in m.groups()) if m else None


def too_old(ref):
    """A release from before saves carried forward: its saves are known not to load (D096-2)."""
    v = version_of(ref)
    return v is not None and v < FIRST_CARRY_FORWARD


def latest_release():
    tags = subprocess.run(["git", "-C", ROOT, "tag", "--list", "v*"], capture_output=True, text=True).stdout.split()
    tags = [t for t in tags if version_of(t)]
    return max(tags, key=version_of) if tags else None


def symbols(elf):
    nm = shutil.which("arm-none-eabi-nm") or "nm"
    out = subprocess.run([nm, elf], capture_output=True, text=True, check=True).stdout
    syms = {}
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 3:
            syms[parts[2]] = int(parts[0], 16)
    return syms


def build_ref(ref):
    sha = subprocess.run(["git", "-C", ROOT, "rev-parse", ref + "^{commit}"], capture_output=True, text=True, check=True).stdout.strip()
    out = os.path.join(WORK, sha[:12])
    rom, elf = os.path.join(out, "old.gba"), os.path.join(out, "old.elf")
    if os.path.exists(rom) and os.path.exists(elf):
        say(f"using the cached build of {ref} ({sha[:10]})")
        return rom, elf
    os.makedirs(out, exist_ok=True)
    wt = os.path.join(out, "worktree")
    subprocess.run(["git", "-C", ROOT, "worktree", "remove", "--force", wt], capture_output=True)
    shutil.rmtree(wt, ignore_errors=True)
    run(["git", "-C", ROOT, "worktree", "add", "-q", "--detach", wt, sha])
    try:
        toolchain = os.path.join(ROOT, ".local", "arm-gnu-toolchain")
        if os.path.isdir(toolchain):
            os.makedirs(os.path.join(wt, ".local"), exist_ok=True)
            os.symlink(toolchain, os.path.join(wt, ".local", "arm-gnu-toolchain"))
        say(f"building {ref} ({sha[:10]}) as a dev build: a full build, a few minutes")
        log = os.path.join(out, "build.log")
        with open(log, "w") as f:
            r = subprocess.run([os.path.join(wt, "scripts", "build.sh")], cwd=wt, stdout=f, stderr=subprocess.STDOUT)
        if r.returncode != 0:
            raise SystemExit(f"[save-check] building {ref} failed; see {log}")
        shutil.copy(os.path.join(wt, "build", "pokemon-ascension.gba"), rom)
        shutil.copy(os.path.join(wt, "pokeemerald.elf"), elf)
    finally:
        subprocess.run(["git", "-C", ROOT, "worktree", "remove", "--force", wt], capture_output=True)
    return rom, elf


def gbashot(rom, script, save, outdir):
    os.makedirs(outdir, exist_ok=True)
    env = dict(os.environ, TZ="Asia/Tokyo")
    r = subprocess.run([GBASHOT, "--save", save, rom, script, outdir], capture_output=True, text=True, env=env)
    if r.returncode not in (0, 1):
        raise SystemExit(f"[save-check] gbashot failed: {r.stderr.strip()}")
    return {m.group(1): bytes.fromhex(m.group(2)) for m in re.finditer(r"^peek (\S+) ([0-9a-f]*)$", r.stdout, re.M)}


def continue_and_read(rom, elf, save, outdir):
    syms = symbols(elf)
    if "gAscSaveCheck" not in syms:
        return None, None
    text = open(os.path.join(HERE, "continue.shots.in")).read()
    text = text.replace("@CHECK@", "%x" % syms["gAscSaveCheck"]).replace("@CB2@", "%x" % (syms["gMain"] + 4))
    script = os.path.join(outdir, "continue.shots")
    os.makedirs(outdir, exist_ok=True)
    open(script, "w").write(text)
    peeks = gbashot(rom, script, save, outdir)
    cb2 = struct.unpack("<I", peeks["cb2"])[0] & ~1
    return parse(peeks["check"]), cb2 == syms.get("CB2_Overworld")


def parse(raw):
    magic, ver, party, bad, money, pc, _, pchash = struct.unpack_from("<IHBBIHHI", raw, 0)
    mons = [struct.unpack_from("<III", raw, 20 + 12 * i) for i in range(6)]
    return {"magic": magic, "talent_version": ver, "party_count": party, "bad_eggs": bad, "money": money,
            "pc_count": pc, "pc_hash": pchash,
            "party": [(m[0] & 0xFFFF, m[0] >> 16, m[1], m[2]) for m in mons if m[0] & 0xFFFF]}


def describe(s):
    party = ", ".join(f"species {sp} Lv {lv}" for sp, lv, _, _ in s["party"])
    return f"party {s['party_count']} ({party}); PC {s['pc_count']}; money {s['money']}; bad eggs {s['bad_eggs']}; talent version {s['talent_version']}"


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--from", dest="ref", help="git ref of the earlier build (default: the latest release tag)")
    ap.add_argument("--to-rom", default=os.path.join(ROOT, "build", "pokemon-ascension.gba"))
    ap.add_argument("--to-elf", default=os.path.join(ROOT, "pokeemerald.elf"))
    args = ap.parse_args()

    ref = args.ref or latest_release()
    if ref is None:
        say("skipped: no release tag to compare with")
        return 3
    v = version_of(ref)
    if too_old(ref):
        say(f"skipped: {ref} is older than {'.'.join(map(str, FIRST_CARRY_FORWARD))}, the first release whose saves carry forward (D096-2)")
        return 3
    if not build_harness():
        say("skipped: no headless emulator here (on a Mac, run the 'Save compatibility' workflow on GitHub instead)")
        return 3
    for p in (args.to_rom, args.to_elf):
        if not os.path.exists(p):
            raise SystemExit(f"[save-check] {p} is missing: run ./scripts/build.sh first")

    old_rom, old_elf = build_ref(ref)
    case = os.path.join(WORK, "run")
    shutil.rmtree(case, ignore_errors=True)
    os.makedirs(case)
    save = os.path.join(case, "old.sav")
    say(f"making a save on {ref}")
    gbashot(old_rom, os.path.join(HERE, "make_save.shots"), save, os.path.join(case, "make"))
    if not os.path.exists(save) or os.path.getsize(save) == 0:
        say(f"FAIL: no save was written on {ref} (the input script may not fit that build); screenshots in {case}/make")
        return 1
    before, old_field = continue_and_read(old_rom, old_elf, shutil.copy(save, os.path.join(case, "old-continue.sav")), os.path.join(case, "old"))
    if before is not None:
        if before["magic"] != MAGIC or not old_field or before["party_count"] == 0:
            say(f"FAIL: {ref} does not load its own save into the field with a party; screenshots in {case}/old")
            return 1
        if before["pc_count"] == 0:   # the PC comparison would prove nothing (make_save.shots fills every box)
            say(f"FAIL: the save made on {ref} has no Pokémon in the PC (the input script did not reach the full-storage checkpoint); screenshots in {case}/make")
            return 1
        say(f"{ref}: {describe(before)}")
    else:
        say(f"{ref} is from before F059 (no save summary): checking this build's side only")

    after, new_field = continue_and_read(args.to_rom, args.to_elf, shutil.copy(save, os.path.join(case, "new.sav")), os.path.join(case, "new"))
    if after is None:
        raise SystemExit("[save-check] this build has no gAscSaveCheck: is it from before F059?")
    problems = []
    if after["magic"] != MAGIC or not new_field:
        problems.append("the save did not load into the field (title screen, new game or a crash)")
    else:
        say(f"this build: {describe(after)}")
        if after["party_count"] == 0:
            problems.append("the party is empty")
        if after["pc_count"] == 0:
            problems.append("the PC is empty (the test save fills every box)")
        if after["bad_eggs"]:
            problems.append(f"{after['bad_eggs']} Bad Egg(s): Pokémon data did not survive")
        if before is not None:
            for key in ("party_count", "money", "pc_count", "pc_hash"):
                if before[key] != after[key]:
                    problems.append(f"{key}: {before[key]} before, {after[key]} after")
            if before["party"] != after["party"]:
                problems.append(f"party differs: {before['party']} before, {after['party']} after")
    if problems:
        for p in problems:
            say("FAIL: " + p)
        say(f"screenshots: {case}/new (keep them private: they show the game's graphics)")
        return 1
    if before is None:
        say(f"PASS: a save made on {ref} loads on this build (that build has no save summary, so the Pokémon were not compared)")
    else:
        say(f"PASS: a save made on {ref} loads on this build with the same Pokémon and money")
    return 0


if __name__ == "__main__":
    sys.exit(main())

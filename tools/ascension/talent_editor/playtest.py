"""Playtest in mGBA (F048): build a separate ROM with the saved or draft talent trees, boot it into a
Battle Lab scenario with the chosen Pokémon and talent state, and launch mGBA.

Isolation: everything goes under build/talent-playtest/ (objects, ROM, Lab ROM, scenario, save).
The repo's talent files, the normal build (build/emerald, build/pokemon-ascension.gba) and the normal
save are never written. The draft tree reaches the ROM through ASC_TALENT_HEADER (Makefile hook);
only ascension_moves.o is rebuilt, then the ROM is linked again (about 30 s after a normal build).
"""
import copy
import io
import json
import os
import platform
import shutil
import subprocess
import sys
import threading
import time
import uuid
from contextlib import redirect_stdout

import model as M
from gamedata import tt

ROOT = tt.ROOT
OUT = os.path.join(ROOT, "build", "talent-playtest")          # make's OBJ_DIR (two levels deep, as make expects)
WORK = os.path.join(ROOT, "build", "talent-editor")
CONFIG = os.path.join(WORK, "config.json")
NORMAL_OBJ = os.path.join(ROOT, "build", "emerald")
NORMAL_ROM = os.path.join(ROOT, "build", "pokemon-ascension.gba")
SCENARIO_ID = "TREE-1"
JOBS = {}



def retarget_deps(out_dir):
    """Point the copied make dependency files at the playtest objects.

    Each .d file names its target under build/emerald/. Copied unchanged, make has no header or
    include dependencies for build/talent-playtest/ objects and keeps stale ones when sources
    changed since the normal build (e.g. after a pull): links then fail with missing scripts or
    duplicate symbols. Rewriting the target path restores full dependency tracking."""
    src = os.path.relpath(NORMAL_OBJ, ROOT).replace(os.sep, "/") + "/"
    dst = os.path.relpath(out_dir, ROOT).replace(os.sep, "/") + "/"
    n = 0
    for base, _, files in os.walk(out_dir):
        for f in files:
            if f.endswith(".d"):
                p = os.path.join(base, f)
                with open(p, encoding="utf-8", errors="surrogateescape") as fh:
                    text = fh.read()
                if src in text:
                    st = os.stat(p)
                    with open(p, "w", encoding="utf-8", errors="surrogateescape") as fh:
                        fh.write(text.replace(src, dst))
                    os.utime(p, ns=(st.st_atime_ns, st.st_mtime_ns))
                    n += 1
    return n

def load_config():
    try:
        return json.load(open(CONFIG))
    except (OSError, ValueError):
        return {"mgba": ""}


def save_config(cfg):
    os.makedirs(WORK, exist_ok=True)
    cur = load_config()
    cur.update({k: v for k, v in cfg.items() if k in ("mgba",)})
    with open(CONFIG, "w") as f:
        json.dump(cur, f, indent=1)
    return cur


def mgba_command(rom):
    path = load_config().get("mgba", "").strip()
    if path:
        if path.endswith(".app") and platform.system() == "Darwin":
            return ["open", "-a", path, rom]
        return [path, rom]
    if platform.system() == "Darwin":
        for app in ("/Applications/mGBA.app", os.path.expanduser("~/Applications/mGBA.app")):
            if os.path.isdir(app):
                return ["open", "-a", app, rom]
    for exe in ("mgba-qt", "mgba"):
        if shutil.which(exe):
            return [exe, rom]
    return None


def job_status(jid):
    j = JOBS.get(jid)
    if j is None:
        return {"error": "no such playtest"}
    return {k: v for k, v in j.items() if not k.startswith("_")}


def start(model, req):
    jid = uuid.uuid4().hex[:8]
    JOBS[jid] = {"id": jid, "state": "running", "step": "Starting", "log": [], "rom": None, "error": None, "started": time.time()}
    threading.Thread(target=run, args=(model, req, jid), daemon=True).start()
    return {"id": jid}


def say(jid, step, line=None):
    j = JOBS[jid]
    j["step"] = step
    j["log"].append(f"[{time.time() - j['started']:5.1f}s] {line or step}")


def scenario_for(model, req, trees):
    g = model.game
    sp = req["species"]
    tree = trees["species"].get(sp, {})
    n = len(tree.get("branches", []))
    # The Lab record holds branches 1-8 (F049): later branches take branch 8's pips and their first
    # fork option in the game.
    choices = [int(c) for c in (req.get("choices") or [])][:min(n, 8)]
    mastery = req.get("mastery", 7)
    pips = [int(mastery)] * min(n, 8) if not isinstance(mastery, list) else [int(x) for x in mastery][:min(n, 8)]
    aff = req.get("affinity") or {}
    me = {"species": sp[8:], "level": int(req.get("level", 50)), "ability": req.get("ability", 1),
          "talent": {"choices": choices, "mastery": pips,
                     "affinity": {r: int(aff.get(r, 0)) for r in tt.ROLES}}}
    if req.get("item"):
        me["item"] = req["item"].replace("ITEM_", "")
    opp = req.get("opponent") or "CHANSEY"
    return {"id": SCENARIO_ID, "name": ("Tree " + g.label(sp))[:23],
            "rules": {"format": "trainer_single", "ai": req.get("ai", "scenario"), "seed": int(req.get("seed", 4242)),
                      "moves": "tree", "growth": "fresh"},
            "player": [me],
            "opponent": [{"species": opp.replace("SPECIES_", ""), "level": int(req.get("opponent_level", req.get("level", 50)))}]}


def run(model, req, jid):
    try:
        _run(model, req, jid)
        JOBS[jid]["state"] = "done"
    except Exception as e:   # shown in the editor with the ROM path where there is one
        JOBS[jid]["state"] = "failed"
        JOBS[jid]["error"] = f"{type(e).__name__}: {e}" if not isinstance(e, PlaytestError) else str(e)
        say(jid, "Failed", JOBS[jid]["error"])


class PlaytestError(Exception):
    pass


def _run(model, req, jid):
    os.makedirs(WORK, exist_ok=True)
    sp = req["species"]
    g = model.game
    # 1. The talent trees for this ROM.
    say(jid, "Compiling the talent tree", f"Source: {'current draft' if req.get('source') == 'draft' else 'saved mapping'}")
    data = M.load_data()
    trees_json = tt.normalise_roles(json.load(open(tt.JSON_OUT)))
    if req.get("source") == "draft":
        from server import merge   # noqa: E402 (same package, avoids a cycle at import time)
        data = merge(data, req.get("changes", {}))
        issues = [i for i in model.validate_species(data, sp) if i["level"] == "error"] if sp in data["species"] else []
        if issues:
            raise PlaytestError("The draft has conflicts: " + "; ".join(i["text"] for i in issues))
        trees_json, report = model.compile_all(data, lenient_families=[g.family_of[sp]], trees_json=trees_json, only=[])
        if any(b["family"] == g.family_of[sp] for b in report["blocked"]):
            raise PlaytestError("Cannot compile this family: " + next(b["reason"] for b in report["blocked"] if b["family"] == g.family_of[sp]))
    cand = os.path.join(WORK, "playtest_trees.json")
    tt.write_json(trees_json, cand)
    buf = io.StringIO()
    with redirect_stdout(buf):
        ok = tt.check(cand)
    if not ok:
        raise PlaytestError("Tree check failed:\n" + buf.getvalue())
    header = os.path.join(WORK, "playtest_talent_trees.h")
    with redirect_stdout(io.StringIO()):
        tt.compile_header(cand, header)
    # 2. A normal build to start from (objects are copied, never changed).
    if not os.path.isdir(NORMAL_OBJ) or not os.path.exists(NORMAL_ROM):
        say(jid, "Building the game once (first playtest only, a few minutes)")
        sh(jid, [os.path.join(ROOT, "scripts", "build.sh")])
    say(jid, "Preparing an isolated build", f"Copying objects to {os.path.relpath(OUT, ROOT)}")
    saves = {}   # ROM saves of earlier playtests survive a rebuild
    if os.path.isdir(OUT):
        for f in os.listdir(OUT):
            if f.endswith(".sav"):
                saves[f] = open(os.path.join(OUT, f), "rb").read()
        shutil.rmtree(OUT)
    shutil.copytree(NORMAL_OBJ, OUT, symlinks=True)
    for f, b in saves.items():
        open(os.path.join(OUT, f), "wb").write(b)
    retarget_deps(OUT)
    for f in ("src/ascension_moves.o", "src/ascension_moves.d"):
        p = os.path.join(OUT, f)
        if os.path.exists(p):
            os.unlink(p)
    # 3. Build the ROM with the playtest header.
    say(jid, "Building the playtest ROM")
    name = "build/talent-playtest/ascension-talents"
    make = common_sh("make_bin") or "make"
    jobs = str(os.cpu_count() or 4)
    sh(jid, [make, "-j" + jobs, "rom", f"OBJ_DIR=build/talent-playtest", f"FILE_NAME={name}",
             f"ASC_TALENT_HEADER={header}"] + common_sh("make_toolchain_args").split())
    rom = os.path.join(ROOT, name + ".gba")
    if not os.path.exists(rom):
        raise PlaytestError(f"The build finished but {rom} is missing")
    JOBS[jid]["rom"] = rom
    # 4. The Lab scenario and the Lab ROM.
    say(jid, "Preparing the Battle Lab scenario")
    sc = scenario_for(model, req, trees_json)
    scen = os.path.join(OUT, "playtest-scenario.json")
    json.dump(sc, open(scen, "w"), indent=1)
    lab_rom = os.path.join(OUT, "ascension-talents-lab.gba")
    env = dict(os.environ)
    gcc = shutil.which("arm-none-eabi-gcc")
    if gcc:
        env["ARM_GCC"] = gcc
    sh(jid, [sys.executable, "-I", os.path.join(ROOT, "tools/ascension/lab_scenario.py"), "inject", "--rom", rom,
             "--out", lab_rom, "--open", SCENARIO_ID, scen], env=env)
    JOBS[jid]["rom"] = lab_rom
    JOBS[jid]["scenario"] = sc
    # 5. Launch.
    if req.get("launch", True):
        cmd = mgba_command(lab_rom)
        if cmd is None:
            raise PlaytestError(f"mGBA not found. Set its path in the playtest dialog. The ROM is ready: {lab_rom}")
        say(jid, "Launching mGBA", " ".join(cmd))
        try:
            subprocess.Popen(cmd, cwd=OUT, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        except OSError as e:
            raise PlaytestError(f"Could not launch {cmd[0]}: {e}. The ROM is ready: {lab_rom}")
    say(jid, "Ready", f"ROM: {lab_rom}")


def common_sh(fn):
    """A helper from scripts/lib/common.sh (the same make and toolchain as scripts/build.sh)."""
    try:
        return subprocess.run(["bash", "-c", f"source '{ROOT}/scripts/lib/common.sh' >/dev/null && {fn}"],
                              capture_output=True, text=True, timeout=30).stdout.strip()
    except Exception:
        return ""


def sh(jid, cmd, env=None):
    p = subprocess.Popen(cmd, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, env=env)
    tail = []
    for line in p.stdout:
        line = line.rstrip()
        tail = (tail + [line])[-40:]
        if line:
            JOBS[jid]["log"].append(line)
            JOBS[jid]["log"] = JOBS[jid]["log"][-400:]
    if p.wait() != 0:
        raise PlaytestError(f"{os.path.basename(cmd[0])} failed:\n" + "\n".join(tail[-20:]))

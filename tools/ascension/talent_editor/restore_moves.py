#!/usr/bin/env python3
"""Pokémon Ascension F068 (D119): put back the moves the tools could not read.

The tools' move reader skipped 13 moves whose entry in src/data/moves_info.h it could not parse: a
type or category written as a config choice (Bite, Charm, Curse, Gust, Sand Attack, Growth, Sweet
Kiss, Moonlight, Karate Chop, Snap Trap, Struggle, Water Shuriken) and Stone Axe, which follows an
entry closed at the wrong indent. The F062b clean slate therefore left them off every tree: a
Poochyena never learned Bite. The reader is fixed (talent_trees.py, gamedata.py).

The owner (D119 = A): add each missing move as its own branch at its learnset level on every tree
not edited by hand; on hand-edited families the moves show as undecided, to place in the editor; a
Pokémon that would pass 32 branches has its overflow listed.

A family counts as not edited by hand when its trees are exactly what the clean slate makes from
them with the old reader (the 13 moves left out). Those families are rebuilt by the clean slate with
the fixed reader; every other family is kept as it is.

A one-time migration for editor data from before F070 (independent trees): it was run on that data,
which F070's privatize and F071's role strip then converted (see the F068 spec). Run on later data, it
would read F070's renamed branches as hand edits.

    python3 tools/ascension/talent_editor/restore_moves.py            # report only (dry run)
    python3 tools/ascension/talent_editor/restore_moves.py --write    # write editor data, trees, header
"""
import argparse
import copy
import io
import os
import sys
from contextlib import redirect_stdout

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import gamedata as GD               # noqa: E402
import model as M                   # noqa: E402
from clean_slate import CleanSlate  # noqa: E402
from gamedata import tt             # noqa: E402

UNREAD = {"MOVE_BITE", "MOVE_CHARM", "MOVE_CURSE", "MOVE_GROWTH", "MOVE_GUST", "MOVE_KARATE_CHOP",
          "MOVE_MOONLIGHT", "MOVE_SAND_ATTACK", "MOVE_SNAP_TRAP", "MOVE_STONE_AXE", "MOVE_STRUGGLE",
          "MOVE_SWEET_KISS", "MOVE_WATER_SHURIKEN"}


def old_reader_game():
    """The game data as the old reader saw it: the 13 moves missing."""
    full = GD.parse_moves_full
    GD.parse_moves_full = lambda: {k: v for k, v in full().items() if k not in UNREAD}
    try:
        return GD.GameData()
    finally:
        GD.parse_moves_full = full


def family_view(data, g, fid):
    """A family's mappings and the branches they use, for comparison."""
    specs = {sp: data["species"].get(sp) for sp in g.families[fid] if sp not in g.followers}
    bids = sorted({m["branch"] for s in specs.values() if s for m in s.get("branches", [])})
    return specs, {b: data["branches"].get(b) for b in bids}


def restore(data, new_model=None, old_model=None):
    """Returns (data, report). Families the clean slate would make unchanged from data with the old
    reader are rebuilt with the fixed one; the rest are kept."""
    new_model = new_model or M.Model()
    old_model = old_model or M.Model(old_reader_game())
    g = new_model.game
    before = CleanSlate(old_model, data)
    before.run()
    after = CleanSlate(new_model, data)
    after.run()
    out = {k: copy.deepcopy(v) for k, v in data.items() if k not in ("branches", "species")}
    out["branches"], out["species"] = {}, {}
    report = {"rebuilt": [], "kept": [], "added": {}, "left_off": [], "undecided": {}}
    for fid in sorted(g.families):
        src = after if family_view(before.data, g, fid) == family_view(data, g, fid) else None
        specs, branches = family_view(src.data if src else data, g, fid)
        (report["rebuilt"] if src else report["kept"]).append(fid)
        for sp, spec in specs.items():
            if spec is not None:
                out["species"][sp] = copy.deepcopy(spec)
        for bid, br in branches.items():
            if br is None:
                continue
            if bid in out["branches"] and out["branches"][bid] != br:
                raise SystemExit(f"branch id {bid} clashes between families")
            out["branches"][bid] = copy.deepcopy(br)
    # species no family covers, and branches no mapping uses (drafts), are kept as they are
    for sp, spec in data["species"].items():
        out["species"].setdefault(sp, copy.deepcopy(spec))
    for bid, br in data["branches"].items():
        out["branches"].setdefault(bid, copy.deepcopy(br))
    rebuilt = set(report["rebuilt"])
    for sp in sorted(out["species"], key=lambda s: g.order.get(s, 1 << 30)):
        fid = g.family_of.get(sp)
        moves = {out["branches"][m["branch"]]["nodes"][n]["move"]
                 for m in out["species"][sp].get("branches", []) for n in out["branches"][m["branch"]]["nodes"]}
        got = sorted(moves & UNREAD)
        if fid in rebuilt and got:
            report["added"][sp] = got
        want = sorted({mv for mv in g.pool.get(sp, {}).get("levelup", {}) if mv in UNREAD} - moves)
        if want and fid not in rebuilt:   # rebuilt families list theirs under left_off
            report["undecided"][sp] = want
    was = {x["species"]: x["moves"] for x in before.left_off}
    report["left_off"] = [x for x in after.left_off if g.family_of.get(x["species"]) in rebuilt
                          and x["moves"] != was.get(x["species"])]   # new or longer overflow
    return out, report


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--write", action="store_true")
    ap.add_argument("--base", help="editor data to start from (default: the current data/ascension/talent_editor.json)")
    args = ap.parse_args()
    model = M.Model()
    data = M.load_data(args.base) if args.base else M.load_data()
    out, rep = restore(data, model)
    g = model.game
    print(f"families rebuilt {len(rep['rebuilt'])}, kept as edited {len(rep['kept'])}")
    print(f"species given a restored move: {len(rep['added'])}")
    kept_changes = [fid for fid in rep["kept"] if any(s in rep["undecided"] for s in g.families[fid])]
    print(f"families kept with moves left undecided: {len(kept_changes)}")
    for fid in kept_changes:
        for sp in g.families[fid]:
            if sp in rep["undecided"]:
                print(f"  {g.label(sp)}: {', '.join(mv[5:] for mv in rep['undecided'][sp])}")
    print("moves now left off the game tree (past 32 slots; kept in the editor to place):")
    for x in rep["left_off"]:
        print(f"  {x['label']}: {', '.join(mv[5:] for mv in x['moves'])}")
    fams = {g.family_of[s] for s in out["species"] if s in g.family_of}
    trees, crep = model.compile_all(out, only=fams)
    errors = [(s, i["text"]) for s in out["species"] for i in model.validate_species(out, s) if i["level"] == "error"]
    print(f"species {len(out['species'])}, branches {len(out['branches'])} (was {len(data['branches'])}), "
          f"blocked families {len(crep['blocked'])}, validation errors {len(errors)}")
    for e in errors[:20]:
        print("  error:", e)
    for b in crep["blocked"][:20]:
        print("  blocked:", b)
    build = os.path.join(tt.ROOT, "build", "talent-editor")
    os.makedirs(build, exist_ok=True)
    cand = os.path.join(build, "talent_trees.restore.json")
    tt.write_json(trees, cand)
    buf = io.StringIO()
    with redirect_stdout(buf):
        ok = tt.check(cand)
    print(buf.getvalue()[-1500:])
    if not ok or crep["blocked"] or errors:
        sys.exit("check failed: nothing written")
    if args.write:
        header = os.path.join(build, "talent_trees.restore.h")
        with redirect_stdout(io.StringIO()):
            tt.compile_header(cand, header)
        M.atomic_write_many([(M.EDITOR_JSON, M.dump_data(out)), (tt.JSON_OUT, open(cand).read()),
                             (tt.H_OUT, open(header).read())])
        print("written")


if __name__ == "__main__":
    main()

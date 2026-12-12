#!/usr/bin/env python3
"""Import the game's talent trees into the talent editor (F048).

Every family the editor has not mapped yet gets its trees from data/ascension/talent_trees.json,
converted so that compiling them gives back exactly the same trees (checked by --check and the
tests). Families already mapped in the editor are left alone.

Conversion: each game branch becomes an editor branch, shared by the members of a family whose
branch is the same (moves, forks and order; levels may differ per Pokémon). A node with several
moves is a fork; a later node after a fork joins after it ("join": the options converge, or a new
choice); "follows" nodes continue each option. Imported Pokémon are marked "imported" until the
director saves them in the editor.

  python3 tools/ascension/talent_editor/import_game.py            # import and write the editor file
  python3 tools/ascension/talent_editor/import_game.py --check    # dry run: import and verify only
"""
import argparse
import copy
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import model as M   # noqa: E402


def slug(text):
    return re.sub(r"[^a-z0-9]+", "_", text.lower()).strip("_")


class ImportError_(Exception):
    pass


def signature(b):
    return json.dumps([b["name"], b["role"], b.get("evolves_from"),
                       [[n["moves"], bool(n.get("follows"))] for n in b["nodes"]]])


def build_branch(b):
    """Editor branch for one game branch, plus the node ids at each game node and option."""
    nodes, used, cur, pos = {}, set(), [], []

    def new_id(move):
        base = M.node_id(move)
        k, i = base, 2
        while k in used:
            k, i = f"{base}_{i}", i + 1
        used.add(k)
        return k

    for gn in b["nodes"]:
        if gn.get("rules"):
            raise ImportError_(f"{b['name']}: node rules are only written by the editor")
        moves = gn["moves"]
        if gn.get("follows"):
            if len(moves) != len(cur):
                raise ImportError_(f"{b['name']}: a follows node with {len(moves)} options after {len(cur)}")
            here = []
            for i, mv in enumerate(moves):
                if nodes[cur[i]]["move"] == mv:
                    here.append(None)
                    continue
                nid = new_id(mv)
                nodes[nid] = {"move": mv, "parent": cur[i], "level": gn["level"], "slot": 0}
                cur[i] = nid
                here.append(nid)
            pos.append(here)
            continue
        new = []
        for i, mv in enumerate(moves):
            nid = new_id(mv)
            n = {"move": mv, "parent": cur[0] if cur else None, "level": gn["level"], "slot": i}
            if len(cur) > 1:
                n["join"] = True   # after a fork, whichever option was taken
            nodes[nid] = n
            new.append(nid)
        cur = new
        pos.append(new)
    br = {"name": b["name"], "role": b["role"], "nodes": nodes}
    if "evolves_from" in b:
        br["evolves_from"] = copy.deepcopy(b["evolves_from"])
    return br, pos


def branch_mapping(model, sp, bid, br, b, pos):
    """The species' mapping of editor branch br for game branch b (pos: node ids per game node)."""
    mm = {"branch": bid, "root": None, "skip": [], "eligible": [], "nodes": {}}
    for nid, n in br["nodes"].items():
        if not model.game.can_learn(sp, n["move"]):
            mm["eligible"].append(nid)
    for gi, gn in enumerate(b["nodes"]):
        for nid in pos[gi]:
            if nid is None:
                continue
            ov = {}
            if model.default_level(sp, br, nid) != gn["level"]:
                ov["level"] = gn["level"]
            if "affinity" in gn:
                ov["affinity"] = gn["affinity"]
            if ov:
                mm["nodes"][nid] = ov
    mm["eligible"].sort()
    return mm


def shape(br):
    return {nid: (n["move"], n.get("parent"), n.get("slot", 0), bool(n.get("join"))) for nid, n in br["nodes"].items()}


def game_mapping(model, data, sp):
    """The mapping that gives sp its current game tree with the editor's existing branches (the
    ones its family uses or that were imported for it), or None if a branch has no match (for
    example a tree the editor wrote, with node rules). Used by Reset on an imported Pokémon."""
    g = model.game
    tree = g.trees.get(sp)
    if not tree:
        return None
    fam = g.family_of.get(sp)
    cands = [m["branch"] for s in g.families.get(fam, [sp]) for m in data["species"].get(s, {}).get("branches", [])]
    if fam:
        pre = "br_" + slug(fam[8:]) + "_"
        cands += [bid for bid in data["branches"] if bid.startswith(pre)]
    cands = [bid for bid in dict.fromkeys(cands) if data["branches"].get(bid)]
    mapping = {"branches": [], "decisions": {}, "imported": True, "keep_order": True}
    if "abilities" in tree:
        mapping["abilities"] = copy.deepcopy(tree["abilities"])
    for b in tree["branches"]:
        try:
            want, pos = build_branch(b)
        except ImportError_:
            return None
        bid = next((c for c in cands if data["branches"][c].get("role") == b["role"] and data["branches"][c].get("name") == b["name"]
                    and shape(data["branches"][c]) == shape(want) and data["branches"][c].get("evolves_from") == want.get("evolves_from")), None)
        if bid is None:
            return None
        mapping["branches"].append(branch_mapping(model, sp, bid, data["branches"][bid], b, pos))
    return mapping


def import_trees(model, data, trees, only=None):
    """Add every unmapped family's game trees to data (in place). Returns a report."""
    g = model.game
    report = {"families": 0, "species": 0, "branches": 0, "skipped_mapped": [], "followers_own": []}
    fams = {}
    for sp in trees:
        if sp in g.family_of:
            fams.setdefault(g.family_of[sp], []).append(sp)
    for fid in sorted(fams):
        if only and fid not in only:
            continue
        members = g.families[fid]
        if any(s in data["species"] for s in members):
            report["skipped_mapped"].append(fid)
            continue
        sig_bid = {}
        for sp in sorted((s for s in members if s in trees), key=lambda s: (g.depth(s), g.order.get(s, (0,)))):
            if sp in g.followers:
                base = g.parent(sp)
                while base in g.followers:
                    base = g.parent(base)
                if trees.get(base) == trees[sp]:
                    continue   # a cosmetic form with its base's tree: follows it
                report["followers_own"].append(sp)
            tree = trees[sp]
            mapping = {"branches": [], "decisions": {}, "imported": True, "keep_order": True}
            if "abilities" in tree:
                mapping["abilities"] = copy.deepcopy(tree["abilities"])
            for b in tree["branches"]:
                sig = signature(b)
                if sig not in sig_bid:
                    br, pos = build_branch(b)
                    bid = "br_" + slug(fid[8:]) + "_" + slug(b["name"])
                    k, i = bid, 2
                    while k in data["branches"]:
                        k, i = f"{bid}_{i}", i + 1
                    data["branches"][k] = br
                    sig_bid[sig] = (k, pos)
                    report["branches"] += 1
                bid, pos = sig_bid[sig]
                mapping["branches"].append(branch_mapping(model, sp, bid, data["branches"][bid], b, pos))
            data["species"][sp] = mapping
            report["species"] += 1
        report["families"] += 1
    return report


def round_trip(model, data, trees_json):
    """Species whose compiled tree differs from the game's (should be none), and blocked families."""
    out, rep = model.compile_all(data, trees_json=trees_json)
    diff = [sp for sp in trees_json["species"] if out["species"].get(sp) != trees_json["species"][sp]]
    return diff, rep["blocked"], out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true", help="import in memory and verify; write nothing")
    args = ap.parse_args()
    model = M.Model()
    data = M.load_data()
    trees_json = M.tt.normalise_roles(json.load(open(M.tt.JSON_OUT)))
    rep = import_trees(model, data, trees_json["species"])
    diff, blocked, out = round_trip(model, data, trees_json)
    print(f"imported {rep['species']} Pokémon in {rep['families']} families ({rep['branches']} branches); "
          f"kept {len(rep['skipped_mapped'])} families already mapped in the editor")
    if rep["followers_own"]:
        print(f"cosmetic forms with their own tree: {len(rep['followers_own'])}")
    if blocked:
        print(f"BLOCKED {len(blocked)} families:")
        for b in blocked[:20]:
            print("  ", b["label"], "-", b["reason"][:300])
    if diff:
        print(f"MISMATCH {len(diff)} Pokémon (compiled tree differs from the game's):")
        for sp in diff[:20]:
            print("  ", sp)
    if blocked or diff:
        return 1
    print("round trip ok: compiling the editor data gives the game's trees exactly")
    if not args.check:
        M.atomic_write_many([(M.EDITOR_JSON, M.dump_data(data))])
        print("wrote", os.path.relpath(M.EDITOR_JSON, M.tt.ROOT))
    return 0


if __name__ == "__main__":
    sys.exit(main())

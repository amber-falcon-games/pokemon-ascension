"""Independent trees (F070): every Pokémon owns its branches; nothing is shared or synced.

Before F070 a branch could be used by several Pokémon (an evolution line, regional forms, Megas), so
editing one Pokémon changed the others, and deleting a branch in one broke the rest ("Branch ... no
longer exists"). Now:

- privatize(model, data): the one-time migration. Each branch keeps its id for its first user (in
  dex order); every other user gets its own copy under a new id. Every copy, the first user's too,
  holds only the moves that Pokémon has on its tree (included nodes, joined to the nearest included
  ancestor), so the compiled game trees do not change. Run with --check to prove that.
- isolate(data, changes): applied on every save. A saved Pokémon that still references a branch
  another Pokémon uses (an unsaved projection, an old draft) gets its own copy under a new id; the
  others keep the branch as it was, and a deletion of a branch others still use is not applied.

Evolutions still keep their pre-evolution's branch slots in order, as the game requires (saved
progress is per slot); a slot the evolution lacks is carried into it as its own copy.

Usage: python3 tools/ascension/talent_editor/independent.py [--check] [--write]
"""
import argparse
import copy
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import model as M   # noqa: E402
from gamedata import tt   # noqa: E402


def short(sp):
    return sp[8:].lower() if sp.startswith("SPECIES_") else sp.lower()


def fresh_id(sp, root, taken):
    base = f"br_{short(sp)}_{root}"
    bid, i = base, 2
    while bid in taken:
        bid, i = f"{base}_{i}", i + 1
    taken.add(bid)
    return bid


def users_of(data):
    out = {}
    for sp, spec in data["species"].items():
        for m in spec.get("branches", []):
            out.setdefault(m.get("branch"), []).append(sp)
    return out


def materialize(model, data, sp, index):
    """(branch, mapping) for one of sp's mapped branches: only the moves sp has on it, each under
    its nearest included ancestor, with sp's overrides. Compiles to exactly what the shared branch
    compiled to for sp."""
    m = data["species"][sp]["branches"][index]
    br = data["branches"][m["branch"]]
    rb = model.resolve(data, sp)[index]
    keep = [n for n in rb["nodes"] if n["state"] == "included"]
    ids = {n["id"] for n in keep}
    nodes = {}
    for n in keep:
        src = br["nodes"][n["id"]]
        x = {"move": src["move"], "parent": n["eff_parent"], "level": src.get("level", 1)}
        for k in ("slot", "egg"):
            if k in src:
                x[k] = src[k]
        if n["join"]:
            x["join"] = True
        nodes[n["id"]] = x
    out_br = {k: copy.deepcopy(v) for k, v in br.items() if k != "nodes"}
    out_br["nodes"] = nodes
    roots = [i for i, x in nodes.items() if not x["parent"]]
    mapping = {"branch": m["branch"], "root": None, "skip": [],
               "eligible": [i for i in m.get("eligible", []) if i in ids],
               "nodes": {i: copy.deepcopy(o) for i, o in m.get("nodes", {}).items() if i in ids}}
    if rb["root"] in ids and len(roots) > 1:
        mapping["root"] = rb["root"]   # cannot happen with included nodes only; kept for safety
    return out_br, mapping


def privatize(model, data):
    """In place. Returns {"copies": n, "trimmed": n, "dropped": [unused branch ids]}."""
    g = model.game
    users = users_of(data)
    order = lambda sp: g.order.get(sp, (9999, 99, 99999))   # noqa: E731
    taken = set(data["branches"])
    new_branches, stats = {}, {"copies": 0, "trimmed": 0, "dropped": []}
    plan = []   # (sp, index, new id)
    for bid in sorted(users):
        if bid not in data["branches"]:
            continue
        for k, sp in enumerate(sorted(dict.fromkeys(users[bid]), key=order)):
            for idx, m in enumerate(data["species"][sp]["branches"]):
                if m.get("branch") != bid:
                    continue
                root = model.branch_root(data["branches"][bid]) or "fork"
                nid = bid if k == 0 else fresh_id(sp, root, taken)
                plan.append((sp, idx, nid))
    for sp, idx, nid in plan:   # all from the original (shared) data
        br, mp = materialize(model, data, sp, idx)
        if len(br["nodes"]) < len(data["branches"][data["species"][sp]["branches"][idx]["branch"]]["nodes"]):
            stats["trimmed"] += 1
        mp["branch"] = nid
        new_branches[nid] = (sp, idx, br, mp)
        if nid != data["species"][sp]["branches"][idx]["branch"]:
            stats["copies"] += 1
    for nid, (sp, idx, br, mp) in new_branches.items():
        data["species"][sp]["branches"][idx] = mp
    used = {nid for nid in new_branches}
    stats["dropped"] = sorted(b for b in data["branches"] if b not in used)
    data["branches"] = {nid: M.assign_slots(br) for nid, (sp, idx, br, mp) in sorted(new_branches.items())}
    return stats


def isolate(data, changes):
    """In place on changes (a save request). See the module docstring."""
    users = users_of(data)
    saving = {sp for sp, m in (changes.get("species") or {}).items() if m is not None}
    taken = set(data["branches"]) | set(changes.get("branches") or {})
    branches = changes.setdefault("branches", {})
    renamed = []
    for sp in sorted(saving):
        m = changes["species"][sp]
        for mb in m.get("branches", []):
            bid = mb.get("branch")
            others = [s for s in users.get(bid, []) if s != sp and s not in saving]
            others += [s for s in saving if s != sp and any(x.get("branch") == bid for x in changes["species"][s].get("branches", []))]
            if not others:
                continue
            src = branches.get(bid) if branches.get(bid) is not None else data["branches"].get(bid)
            if src is None:
                continue
            root = next((i for i, n in src["nodes"].items() if not n.get("parent")), "fork")
            nid = fresh_id(sp, root, taken)
            branches[nid] = copy.deepcopy(src)
            mb["branch"] = nid
            renamed.append((sp, bid, nid))
    for sp, bid, nid in renamed:   # the others keep the branch as it was saved
        still = any(x.get("branch") == bid for s in saving for x in changes["species"][s].get("branches", []))
        if bid in branches and not still:
            del branches[bid]
    for bid in [b for b, v in branches.items() if v is None]:   # never delete a branch someone else uses
        if any(s not in saving for s in users.get(bid, [])):
            del branches[bid]
    return renamed


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true", help="compile before and after; they must be identical")
    ap.add_argument("--write", action="store_true", help="write data/ascension/talent_editor.json")
    a = ap.parse_args()
    model = M.Model()
    data = M.load_data()
    before = copy.deepcopy(data)
    stats = privatize(model, data)
    users = users_of(data)
    shared = [b for b, u in users.items() if len(u) > 1]
    print(f"branches: {len(before['branches'])} -> {len(data['branches'])}; copies made {stats['copies']}, "
          f"trimmed to the Pokémon's own moves {stats['trimmed']}, unused dropped {len(stats['dropped'])}; still shared {len(shared)}")
    if a.check:
        base = tt.normalise_roles(json.load(open(tt.JSON_OUT)))
        t1, r1 = model.compile_all(before, trees_json=base)
        t2, r2 = model.compile_all(data, trees_json=base)
        diff = [sp for sp in set(t1["species"]) | set(t2["species"]) if t1["species"].get(sp) != t2["species"].get(sp)]
        print(f"compiled: {len(r1['compiled'])} families before, {len(r2['compiled'])} after; species that differ: {len(diff)}")
        for sp in sorted(diff)[:20]:
            print("  differs:", sp)
        if diff or t1.get("egg_moves") != t2.get("egg_moves") or len(r1["blocked"]) != len(r2["blocked"]):
            sys.exit("check failed")
    if a.write:
        M.atomic_write_many([(M.EDITOR_JSON, M.dump_data(data))])
        print(f"wrote {M.EDITOR_JSON}")


if __name__ == "__main__":
    main()

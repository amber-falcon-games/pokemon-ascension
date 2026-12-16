#!/usr/bin/env python3
"""Pokémon Ascension F062b (D114): the talent trees' clean slate.

The owner (D114): "let's clean the slate and start with no rules. Pokemon learn all moves at the
levels they previously do"; then (D114-7) "Reset them all", hand-made trees included; and (D114-8)
a Pokémon with more moves than the 32 battle slots keeps the rest in the Talent Editor only.

Every Pokémon gets one branch per move, with a single node learned at the level it learns that move
today: its level-up moves (its own learnset level, else the line's) and any other move its current
tree teaches (Protect on a guard path, for example) at the level the tree teaches it now. No chains,
forks, requirements or role gates (bar the one below). Within a family a move has one shared branch, so a later edit to
it reaches every form that uses it (D114-6).

Branch slots follow evolution, as the game requires: an evolution (or a Mega, or another form) starts
with its parent's slots in the same order. A parent's move the evolution does not learn stays in its
slot, skipped. Its own other moves follow, by level. Moves past the 32nd slot stay off the game tree
and remain in the editor's pool to place. Solarush (two pre-evolutions, F044) maps each of its first
slots to both parents' slots by name ("evolves_from").

Abilities are kept, and so are decisions that cite an owner decision (a "D" number) and a move's own
role gate set by the owner (Counter's Defense 60 on Mightyena and Omniyena, D085-1). Other decisions
(F050's "no room" fallbacks, older exclusion rules) are dropped, as there are no rules.

    python3 tools/ascension/talent_editor/clean_slate.py            # report only (dry run)
    python3 tools/ascension/talent_editor/clean_slate.py --write    # write editor data, trees, header
"""
import argparse
import copy
import io
import json
import os
import re
import sys
from contextlib import redirect_stdout

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import model as M          # noqa: E402
from gamedata import tt    # noqa: E402

OWNER_DECISION = re.compile(r"\bD\d{3}\b")


def slug(s):
    return re.sub(r"[^a-z0-9]+", "_", s.lower()).strip("_")


class CleanSlate:
    def __init__(self, model, data):
        self.m, self.g, self.old = model, model.game, data
        self.data = {k: copy.deepcopy(v) for k, v in data.items() if k not in ("branches", "species")}
        self.data["branches"], self.data["species"] = {}, {}
        self.family_branch = {}   # (family, move) -> branch id
        self.left_off = []        # {species, label, moves}: past the slot limit
        self.multi = {}           # evolution -> [pre-evolutions], where there are several
        for sp, info in self.g.species_core.items():
            for evo, _ in info["evolves_to"]:
                self.multi.setdefault(evo, [])
                if sp not in self.multi[evo]:
                    self.multi[evo].append(sp)
        self.multi = {k: v for k, v in self.multi.items() if len(v) > 1}

    # -- what a Pokémon learns today --------------------------------------------------------------
    def moves_of(self, sp):
        """{move: level}: level-up moves at their level, and every other move its current tree
        teaches at the level it does now."""
        g, out = self.g, {}
        for mv, info in g.pool[sp]["levelup"].items():
            out[mv] = g.pool[sp]["own_levels"].get(mv, info["level"])
        if sp in self.old["species"]:
            for rb in self.m.resolve(self.old, sp):
                for n in rb["nodes"]:
                    if n["state"] == "included" and n["move"] not in out:
                        out[n["move"]] = max(1, n["level"])
        return out

    def branch_for(self, fid, mv, level):
        key = (fid, mv)
        if key in self.family_branch:
            return self.family_branch[key]
        fam = slug(self.g.families[fid][0][8:])
        bid = base = f"br_{fam}_{slug(mv[5:])}"
        n = 2
        while bid in self.data["branches"]:
            bid, n = f"{base}_{n}", n + 1
        name = self.g.moves[mv].get("name") or mv[5:].replace("_", " ").title()
        self.data["branches"][bid] = {"name": name, "role": self.g.move_role(mv),
                                      "nodes": {M.node_id(mv): {"level": level, "move": mv, "parent": None, "slot": 0}}}
        self.family_branch[key] = bid
        return bid

    def slot(self, sp, bid, want_level, gates=None):
        """sp's mapping entry for a branch: its level when the branch's default differs, and the
        move's role gate where its old tree had one."""
        br = self.data["branches"][bid]
        nid = next(iter(br["nodes"]))
        entry = {"branch": bid, "eligible": [], "nodes": {}, "root": None, "skip": []}
        if want_level is None:   # a parent's move this form does not learn
            if self.g.can_learn(sp, br["nodes"][nid]["move"]):
                entry["skip"] = [nid]
            return entry
        if not self.g.can_learn(sp, br["nodes"][nid]["move"]):
            entry["eligible"] = [nid]   # the old tree admitted it by an explicit override (Codex, PR #120)
        if self.m.default_level(sp, br, nid) != want_level:
            entry["nodes"][nid] = {"level": want_level}
        aff = (gates or {}).get(br["nodes"][nid]["move"])
        if aff is not None:
            entry["nodes"].setdefault(nid, {})["affinity"] = aff
        return entry

    def gates_of(self, sp):
        """{move: affinity} for nodes the old tree gave their own role gate (D085-1)."""
        out = {}
        if sp in self.old["species"]:
            for rb in self.m.resolve(self.old, sp):
                for n in rb["nodes"]:
                    if n["state"] == "included" and n.get("affinity") is not None:
                        out[n["move"]] = n["affinity"]
        return out

    # -- one family -------------------------------------------------------------------------------
    def run_family(self, fid):
        g = self.g
        members = [s for s in g.families[fid] if s not in g.followers]
        for sp in sorted(members, key=lambda s: (g.depth(s), g.species_index(s))):
            moves = self.moves_of(sp)
            gates = self.gates_of(sp)
            old = self.old["species"].get(sp, {})
            spec = {"branches": [], "decisions": {k: v for k, v in old.get("decisions", {}).items()
                                                  if OWNER_DECISION.search(v.get("reason", ""))},
                    "imported": True, "keep_order": True}
            if "abilities" in old:
                spec["abilities"] = copy.deepcopy(old["abilities"])
            for mv in spec["decisions"]:
                moves.pop(mv, None)
            used = set()
            if sp in self.multi:
                self.bridge_slots(sp, fid, moves, spec, used, gates)
            else:
                par = g.parent(sp)
                while par and par in g.followers:
                    par = g.parent(par)
                if par in self.data["species"]:
                    for pm in self.data["species"][par]["branches"]:
                        mv = self.data["branches"][pm["branch"]]["nodes"][next(iter(self.data["branches"][pm["branch"]]["nodes"]))]["move"]
                        spec["branches"].append(self.slot(sp, pm["branch"], moves.get(mv), gates))
                        used.add(mv)
            rest = sorted((lvl, mv) for mv, lvl in moves.items() if mv not in used)
            room = tt.MAX_BRANCHES - len(spec["branches"])
            for lvl, mv in rest[:max(0, room)]:
                spec["branches"].append(self.slot(sp, self.branch_for(fid, mv, lvl), lvl, gates))
            if len(rest) > room:
                self.left_off.append({"species": sp, "label": g.label(sp), "moves": [mv for _, mv in rest[max(0, room):]]})
            self.data["species"][sp] = spec

    def bridge_slots(self, sp, fid, moves, spec, used, gates):
        """Solarush (F044): its first slots line up with each pre-evolution's slots, by name."""
        pres = [p for p in self.multi[sp] if p in self.data["species"]]
        lists = {p: self.data["species"][p]["branches"] for p in pres}
        width = max(len(v) for v in lists.values())
        for i in range(width):
            names = {p: self.data["branches"][lists[p][i]["branch"]]["name"] for p in pres if i < len(lists[p])}
            pmoves = [self.data["branches"][lists[p][i]["branch"]]["nodes"][next(iter(self.data["branches"][lists[p][i]["branch"]]["nodes"]))]["move"]
                      for p in pres if i < len(lists[p])]
            mv = next((x for x in pmoves if x in moves and x not in used), None)
            if mv is None:
                left = sorted((lvl, x) for x, lvl in moves.items() if x not in used)
                mv = left[0][1] if left else pmoves[0]
            bid = self.branch_for(fid, mv, moves.get(mv, 1))
            own = self.data["branches"][bid]["name"]
            ef = {p: n for p, n in names.items() if n != own}
            if ef:   # this Pokémon's own branch for the move, which takes over the parents' slots
                bid = self.bridge_branch(fid, mv, moves.get(mv, 1), ef)
            spec["branches"].append(self.slot(sp, bid, moves.get(mv), gates))
            used.add(mv)

    def bridge_branch(self, fid, mv, level, ef):
        fam = slug(self.g.families[fid][0][8:])
        bid = base = f"br_{fam}_{slug(mv[5:])}_evo"
        n = 2
        while bid in self.data["branches"]:
            bid, n = f"{base}_{n}", n + 1
        name = self.g.moves[mv].get("name") or mv[5:].replace("_", " ").title()
        self.data["branches"][bid] = {"name": name, "role": self.g.move_role(mv), "evolves_from": ef,
                                      "nodes": {M.node_id(mv): {"level": level, "move": mv, "parent": None, "slot": 0}}}
        return bid

    def run(self):
        for fid in sorted(self.g.families):
            self.run_family(fid)
        # species the editor knows that no family covers (none expected) keep their mapping
        for sp, spec in self.old["species"].items():
            if sp not in self.data["species"] and sp not in self.g.followers:
                print("kept as is (no family):", sp)
                self.data["species"][sp] = copy.deepcopy(spec)
                for m in spec.get("branches", []):
                    self.data["branches"].setdefault(m["branch"], copy.deepcopy(self.old["branches"][m["branch"]]))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--write", action="store_true")
    ap.add_argument("--base", help="editor data to start from (default: the current data/ascension/talent_editor.json)")
    args = ap.parse_args()
    model = M.Model()
    old = M.load_data(args.base) if args.base else M.load_data()
    cs = CleanSlate(model, old)
    cs.run()
    data = cs.data
    fams = {model.game.family_of[s] for s in data["species"] if s in model.game.family_of}
    trees, crep = model.compile_all(data, only=fams)
    errors = [(s, i["text"]) for s in data["species"] for i in model.validate_species(data, s) if i["level"] == "error"]
    print(f"species {len(data['species'])}, branches {len(data['branches'])} (was {len(old['branches'])}), "
          f"blocked families {len(crep['blocked'])}, validation errors {len(errors)}")
    for e in errors[:20]:
        print("  error:", e)
    for b in crep["blocked"][:20]:
        print("  blocked:", b)
    print("left off the game tree (past 32 slots):")
    for x in cs.left_off:
        print(f"  {x['label']}: {', '.join(mv[5:] for mv in x['moves'])}")
    build = os.path.join(tt.ROOT, "build", "talent-editor")
    os.makedirs(build, exist_ok=True)
    cand = os.path.join(build, "talent_trees.clean.json")
    tt.write_json(trees, cand)
    buf = io.StringIO()
    with redirect_stdout(buf):
        ok = tt.check(cand)
    print(buf.getvalue()[-1500:])
    if not ok or crep["blocked"] or errors:
        sys.exit("check failed: nothing written")
    if args.write:
        header = os.path.join(build, "talent_trees.clean.h")
        with redirect_stdout(io.StringIO()):
            tt.compile_header(cand, header)
        M.atomic_write_many([(M.EDITOR_JSON, M.dump_data(data)), (tt.JSON_OUT, open(cand).read()),
                             (tt.H_OUT, open(header).read())])
        print("written")


if __name__ == "__main__":
    main()

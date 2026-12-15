#!/usr/bin/env python3
"""Pokémon Ascension F050: map the full roster's level-up moves onto the talent trees.

Every in-scope species' level-up moves end up on its tree, kept teach-only (a TM, HM, tutor or
egg move) or excluded with a reason. Placement, in evolution order within each family:

  * a damaging move goes at the end of a fork-free branch of the same type and category that only
    this family uses, when it comes no earlier and hits no weaker than that branch's last move (an
    upgrade replaces the move before it, as the trees already do);
  * otherwise, and for every status move (moves a build uses together stay on separate branches),
    it gets a new branch of its own, after the existing ones, so saved branch slots keep their
    identity;
  * an evolution keeps its pre-evolution's slots first, in order (carried as the editor does);
  * a placement that would break any family member's mapping (levels, forks, node or branch
    limits) is backed out, and the move falls back to teach-only, or is excluded and reported.

Hand-authored mappings (not "imported") are never changed: their uncovered moves are reported.
TM, HM, tutor and egg moves that are not on a tree stay source-only: the existing off-tree
teaching (D027-2 global chains) covers them.

    python3 tools/ascension/talent_editor/roster.py            # report only (dry run)
    python3 tools/ascension/talent_editor/roster.py --write    # write editor data, trees, header, report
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

REPORT_JSON = os.path.join(tt.ROOT, "data", "ascension", "roster_report.json")
REPORT_MD = os.path.join(tt.ROOT, "docs", "reports", "F050-roster.md")
GENERATED = "generated"   # species key: moves this tool placed, for review in the editor


def slug(s):
    return re.sub(r"[^a-z0-9]+", "_", s.lower()).strip("_")


class Roster:
    def __init__(self, model, data):
        self.m, self.g, self.data = model, model.game, data
        self.placed, self.appended, self.new_branches = [], [], []
        self.fallback, self.exceptions, self.hand = [], [], []

    # -- helpers ---------------------------------------------------------------------------------
    def users(self, bid):
        return [s for s, spec in self.data["species"].items() if any(m["branch"] == bid for m in spec.get("branches", []))]

    def errors(self, members):
        out = []
        for s in members:
            if s in self.data["species"]:
                out += [f"{self.g.label(s)}: {i['text']}" for i in self.m.validate_species(self.data, s) if i["level"] == "error"]
        return out

    def level(self, sp, mv):
        return self.g.pool[sp]["levelup"][mv]["level"]

    def is_linear(self, br):
        kids = {}
        for nid, n in br["nodes"].items():
            kids.setdefault(n.get("parent"), []).append(nid)
        return all(len(v) == 1 for v in kids.values())

    def tail(self, br):
        cur = next(nid for nid, n in br["nodes"].items() if n.get("parent") is None)
        while True:
            nxt = [nid for nid, n in br["nodes"].items() if n.get("parent") == cur]
            if not nxt:
                return cur
            cur = nxt[0]

    def chain_key(self, mv):
        info = self.g.moves[mv]
        return None if info["category"] == "Status" or not info.get("power") else (info["type"], info["category"])

    # -- placement -------------------------------------------------------------------------------
    def append_candidates(self, sp, mv, family):
        key = self.chain_key(mv)
        if key is None:
            return []
        out = []
        lvl = self.level(sp, mv)
        for m in self.data["species"][sp]["branches"]:
            bid = m["branch"]
            br = self.data["branches"].get(bid)
            if not br or not br["nodes"] or not self.is_linear(br) or len(br["nodes"]) >= tt.MAX_NODES:
                continue
            if not set(self.users(bid)) <= set(family):
                continue   # shared outside the family: changing it would change other Pokémon
            t = br["nodes"][self.tail(br)]
            tmv = t["move"]
            if self.chain_key(tmv) != key:
                continue
            tl = self.g.pool[sp]["levelup"].get(tmv, {}).get("level", t.get("level", 1))
            if tl > lvl or self.g.moves[tmv]["power"] > self.g.moves[mv]["power"]:
                continue
            out.append(bid)
        return out

    def try_append(self, sp, mv, bid, family):
        br = self.data["branches"][bid]
        nid = M.node_id(mv)
        if nid in br["nodes"]:
            return False
        saved = {s: copy.deepcopy(self.data["species"][s]["branches"]) for s in self.users(bid)}
        tl = self.tail(br)
        br["nodes"][nid] = {"level": self.level(sp, mv), "move": mv, "parent": tl, "slot": br["nodes"][tl].get("slot", 0)}
        # family members that cannot learn it by level-up skip it (a TM-only move stays off their tree)
        for s in self.users(bid):
            if mv not in self.g.pool[s]["levelup"]:
                m = next(x for x in self.data["species"][s]["branches"] if x["branch"] == bid)
                if self.g.can_learn(s, mv):
                    m["skip"] = sorted(set(m.get("skip", [])) | {nid})
        if self.errors(family):
            del br["nodes"][nid]
            for s, b in saved.items():
                self.data["species"][s]["branches"] = b
            return False
        self.appended.append({"species": sp, "move": mv, "branch": bid, "after": br["nodes"][tl]["move"]})
        return True

    def try_new_branch(self, sp, mv, family):
        if len(self.data["species"][sp]["branches"]) >= tt.MAX_BRANCHES:
            return "branch limit"
        # an evolution with several pre-evolutions (Solarush) maps each one's slots by hand (F044):
        # a new slot on the other pre-evolution would need a hand-made "evolves_from" line
        todo, seen = [sp], set()
        while todo:
            cur = todo.pop()
            for evo, _ in self.g.species_core[cur]["evolves_to"]:
                if evo in seen or evo not in self.data["species"]:
                    continue
                seen.add(evo)
                if self.g.pre.get(evo, (None,))[0] != cur:
                    return f"{self.g.label(evo)} also evolves from another Pokémon and maps its slots by hand"
                todo.append(evo)
        fam = slug(self.g.families[self.g.family_of[sp]][0][8:])
        bid = base = f"br_{fam}_{slug(mv[5:])}"
        n = 2
        while bid in self.data["branches"]:
            bid, n = f"{base}_{n}", n + 1
        key = self.chain_key(mv)   # a damaging branch can grow into a line of upgrades: name it by kind
        name = f"{key[0]} {key[1]}" if key else (self.g.moves[mv].get("name") or mv[5:].replace("_", " ").title())
        names = {self.data["branches"].get(m["branch"], {}).get("name") for s in family for m in self.data["species"].get(s, {}).get("branches", [])}
        nm, n = name, 2
        while nm in names:
            nm, n = f"{name} {n}", n + 1
        nid = M.node_id(mv)
        self.data["branches"][bid] = {"name": nm, "role": self.g.move_role(mv),
                                      "nodes": {nid: {"level": self.level(sp, mv), "move": mv, "parent": None, "slot": 0}}}
        self.data["species"][sp]["branches"].append({"branch": bid, "eligible": [], "nodes": {}, "root": None, "skip": []})
        errs = self.errors(family)
        if errs:
            del self.data["branches"][bid]
            self.data["species"][sp]["branches"].pop()
            return errs[0]
        self.new_branches.append({"species": sp, "move": mv, "branch": bid, "name": nm})
        return None

    def carry(self, sp):
        par = self.g.pre.get(sp, (None,))[0]
        if par and par in self.data["species"] and self.data["species"][sp].get("keep_order"):
            c = []
            self.m._keep_parent_slots(self.data, sp, par, c)
            return c
        return []

    def run_family(self, fid):
        g = self.g
        family = g.families[fid]
        members = [s for s in family if s not in g.followers and s in self.data["species"]]
        hand = [s for s in family if s in self.data["species"] and not self.data["species"][s].get("imported")]
        for sp in sorted(members, key=g.depth):
            if hand:
                missing = self.missing(sp)
                if missing:
                    self.hand.append({"species": sp, "label": g.label(sp), "moves": missing})
                continue
            self.carry(sp)
            spec = self.data["species"][sp]
            for mv in sorted(self.missing(sp), key=lambda x: (self.level(sp, x), x)):
                done = False
                for bid in self.append_candidates(sp, mv, family):
                    if self.try_append(sp, mv, bid, family):
                        done = True
                        break
                why = None
                if not done:
                    why = self.try_new_branch(sp, mv, family)
                    done = why is None
                if done:
                    spec = self.data["species"][sp]
                    spec.setdefault(GENERATED, [])
                    if mv not in spec[GENERATED]:
                        spec[GENERATED].append(mv)
                    self.placed.append((sp, mv))
                    continue
                spec = self.data["species"][sp]
                if g.teachable(sp, mv):
                    spec.setdefault("decisions", {})[mv] = {"kind": "teach", "reason": f"F050: no room on the tree ({why}); taught by TM, HM, tutor or egg"}
                    self.fallback.append({"species": sp, "move": mv, "kind": "teach", "why": why})
                else:
                    spec.setdefault("decisions", {})[mv] = {"kind": "exclude", "reason": f"F050: no room on the tree ({why}) and no other source"}
                    self.exceptions.append({"species": sp, "label": g.label(sp), "move": mv, "why": why})

    def missing(self, sp):
        mapped = self.m.mapped_moves(self.data, sp)
        dec = self.data["species"][sp].get("decisions", {})
        return [mv for mv in self.g.scope_moves(sp) if mv not in mapped and mv not in dec]

    def run(self):
        for fid in sorted(self.g.families):
            self.run_family(fid)


def report(model, before, after, r, compile_report):
    g = model.game
    rows, totals = [], {"scope": 0, "tree": 0, "teach": 0, "exclude": 0, "missing": 0}
    src_totals = {k: {"tree": 0, "source_only": 0} for k in ("tm", "hm", "tutor", "egg")}
    over16, shifted = [], []
    for sp in sorted(g.in_scope(), key=lambda s: g.order[s]):
        cov = model.coverage(after, sp)
        for k in ("scope", "tree", "teach", "exclude"):
            totals[k] += cov[k]
        totals["missing"] += len(cov["missing"])
        mapped = model.mapped_moves(after, sp) if sp in after["species"] else set()
        for k in src_totals:
            for mv in g.pool[sp][k]:
                src_totals[k]["tree" if mv in mapped else "source_only"] += 1
        nb = len(after["species"].get(sp, {}).get("branches", []))
        if nb > tt.DESIGN_BRANCHES:
            over16.append({"species": sp, "label": g.label(sp), "branches": nb})
        old = [m["branch"] for m in before["species"].get(sp, {}).get("branches", [])]
        new = [m["branch"] for m in after["species"].get(sp, {}).get("branches", [])]
        if new[:len(old)] != old:
            shifted.append({"species": sp, "label": g.label(sp)})
        rows.append({"species": sp, "label": g.label(sp), "branches": nb, **{k: cov[k] for k in ("scope", "tree", "teach", "exclude")},
                     "missing": cov["missing"]})
    warnings = {}
    for sp in after["species"]:
        for i in model.validate_species(after, sp):
            if i["level"] == "warning":
                warnings[i["code"]] = warnings.get(i["code"], 0) + 1
    return {"totals": totals, "sources": src_totals, "placed": len(r.placed), "appended": r.appended,
            "new_branches": len(r.new_branches), "fallback": r.fallback, "exceptions": r.exceptions,
            "hand_authored_uncovered": r.hand, "over_design_branches": over16, "branch_order_shifted": shifted,
            "warnings": warnings, "blocked": compile_report.get("blocked", []), "carried": len(compile_report.get("carried", [])),
            "species": rows}


def markdown(rep):
    t, src = rep["totals"], rep["sources"]
    hist = {}
    for row in rep["species"]:
        hist[row["branches"]] = hist.get(row["branches"], 0) + 1
    L = ["# F050 roster coverage and exceptions", "",
         "Generated by `tools/ascension/talent_editor/roster.py --write` (machine-readable: `data/ascension/roster_report.json`).", "",
         "## Level-up moves (in-scope species and forms)", "",
         "| In scope | On a tree | Teach-only | Excluded | Unaccounted |", "|---|---|---|---|---|",
         f"| {t['scope']} | {t['tree']} | {t['teach']} | {t['exclude']} | {t['missing']} |", "",
         f"Placed by this tool: {rep['placed']} ({len(rep['appended'])} appended to a same-kind branch as an upgrade, "
         f"{rep['new_branches']} on a new branch of their own).", "",
         "## Other sources (species × move)", "",
         "Source-only: taught through its existing route (D027-2 global chain); on a tree: the grant jumps to its node (F050 A).", "",
         "| Source | On the species' tree | Source-only |", "|---|---|---|"]
    L += [f"| {k.upper()} | {v['tree']} | {v['source_only']} |" for k, v in src.items()]
    L += ["", "## Branches per species", "", "| Branches | Species |", "|---|---|"]
    L += [f"| {k} | {v} |" for k, v in sorted(hist.items())]
    L += ["", f"Over the 16-branch design target (D096-1): " + (", ".join(f"{x['label']} ({x['branches']})" for x in rep["over_design_branches"]) or "none") + ".", ""]
    L += ["## Exceptions (for owner review)", ""]
    if rep["exceptions"]:
        L += [f"- {x['label']}: {x['move']} excluded ({x['why']})." for x in rep["exceptions"]]
    else:
        L += ["- None."]
    if rep["hand_authored_uncovered"]:
        L += [f"- Hand-authored {x['label']}: not covered {', '.join(x['moves'])} (left for the owner)." for x in rep["hand_authored_uncovered"]]
    L += ["", "## Branch order", "",
          f"{len(rep['branch_order_shifted'])} species no longer start with their earlier branch order: an evolution keeps its "
          "pre-evolution's branches first, so a branch added to the pre-evolution moves the evolution's own later branches back "
          "one place. In-game evolving remaps by branch name; only Pokémon in a save from before F050 are affected (D096-2: new game).", "",
          ", ".join(x["label"] for x in rep["branch_order_shifted"]), "",
          "## Editor warnings (whole roster, by kind)", "", "| Kind | Count |", "|---|---|"]
    L += [f"| {k} | {v} |" for k, v in sorted(rep["warnings"].items())]
    L += ["", "Runtime limits checked: no fork after a fork, at most 6 game nodes per branch, at most 32 branches, at most 10 "
          "tracked requirement moves per species (`talent_trees.py check`: 0 errors). Every generated branch is fork-free, so no "
          "generated fork can fail to open.", "",
          "## Placements to review", "", "Damaging moves appended as upgrades (species: move after previous move):", ""]
    L += [f"- {a['species'][8:].title()}: {a['move'][5:].title()} after {a['after'][5:].title()}" for a in rep["appended"]]
    return "\n".join(L) + "\n"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--write", action="store_true")
    ap.add_argument("--markdown", action="store_true", help="only rewrite the Markdown report from the JSON one")
    args = ap.parse_args()
    if args.markdown:
        os.makedirs(os.path.dirname(REPORT_MD), exist_ok=True)
        open(REPORT_MD, "w").write(markdown(json.load(open(REPORT_JSON))))
        return
    model = M.Model()
    data = M.load_data()
    before = copy.deepcopy(data)
    r = Roster(model, data)
    r.run()
    fams = {model.game.family_of[s] for s in data["species"] if s in model.game.family_of}
    model.carry_parent_slots(data, fams)
    trees, crep = model.compile_all(data, only=fams)
    rep = report(model, before, data, r, crep)
    json.dump(rep, open(os.path.join(tt.ROOT, "build", "roster_report.preview.json"), "w"), indent=1)
    print(json.dumps({"totals": rep["totals"], "placed": rep["placed"], "new_branches": rep["new_branches"],
                      "appended": len(rep["appended"]), "exceptions": rep["exceptions"], "hand": len(rep["hand_authored_uncovered"]),
                      "over_design": len(rep["over_design_branches"]), "max_branches": max(x["branches"] for x in rep["species"]),
                      "shifted": len(rep["branch_order_shifted"]), "warnings": rep["warnings"], "blocked": rep["blocked"]}, indent=1))
    print("placed", rep["placed"], "appended", len(rep["appended"]), "fallback", len(rep["fallback"]))
    build = os.path.join(tt.ROOT, "build", "talent-editor")
    os.makedirs(build, exist_ok=True)
    cand = os.path.join(build, "talent_trees.candidate.json")
    tt.write_json(trees, cand)
    buf = io.StringIO()
    with redirect_stdout(buf):
        ok = tt.check(cand)
    print(buf.getvalue()[-2000:])
    if not ok:
        sys.exit("tree check failed: nothing written")
    if rep["blocked"]:
        sys.exit("families blocked: nothing written")
    if args.write:
        header = os.path.join(build, "talent_trees.candidate.h")
        with redirect_stdout(io.StringIO()):
            tt.compile_header(cand, header)
        os.makedirs(os.path.dirname(REPORT_MD), exist_ok=True)
        M.atomic_write_many([(M.EDITOR_JSON, M.dump_data(data)), (tt.JSON_OUT, open(cand).read()),
                             (tt.H_OUT, open(header).read()), (REPORT_JSON, json.dumps(rep, indent=1, ensure_ascii=False) + "\n"),
                             (REPORT_MD, markdown(rep))])
        print("written")


if __name__ == "__main__":
    main()

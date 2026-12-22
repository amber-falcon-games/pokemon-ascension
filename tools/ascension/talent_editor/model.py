"""Talent editor model (F048, D097): authoring format v1, resolution, validation and compilation.

Authoring data lives in data/ascension/talent_editor.json:

  branches: {branch id: {name, role, nodes: {node id: {move, parent (node id or null), level}}}}
      A move branch of one Pokémon (F070: every Pokémon owns its branches; ids name it, e.g.
      br_ponyta_ember; tools/ascension/talent_editor/independent.py made the shared ones private): one role, a tree of moves (at most 4 options at a fork). Up to 4 roots
      make a fork at the start. "join": true on a node whose parent is a fork option means it follows
      the fork whichever option was taken (the options converge; several joining nodes are a new
      choice). Node ids are stable (the move's name in lower case, "_2"... when a move repeats on
      another path). Optional "evolves_from" (branch) and "affinity" (node) pass through to the game.
  species: {SPECIES_X: {branches: [mapping...], decisions: {MOVE: {kind: teach|exclude, reason}},
            abilities: [{ability, level, role}], reviewed: true,
            imported: true (from the game's trees, until saved here),
            keep_order: true (branches stay in the listed order; otherwise a pre-evolution's come first)}}
      mapping = {branch, root (effective root node id), skip: [node ids], eligible: [node ids],
                 nodes: {node id: {level, role, points, prereqs: [MOVE...], match: all|any}}}
      A species uses the branch's subtree from its effective root: every node it can learn
      (level-up, TM, HM, tutor or egg) or holds an explicit eligibility override for, minus skips.

Compilation writes each fully mapped family into data/ascension/talent_trees.json (the game's
existing source), which tools/ascension/talent_trees.py turns into ROM tables. A family is compiled
only when every member that is not a cosmetic form has a saved mapping; otherwise the game keeps the
family's existing trees and the blocker is reported. Source data is never changed by compiling.
"""
import copy
import hashlib
import json
import os
import re
import tempfile

from gamedata import GameData, tt

EDITOR_JSON = os.path.join(tt.ROOT, "data/ascension/talent_editor.json")
FORMAT = "ascension-talent-editor"
VERSION = 1
ROLES = tt.ROLES


def empty_data():
    return {"format": FORMAT, "version": VERSION,
            "note": "Talent editor source (F048). Edit with tools/ascension/talent_editor (scripts/talent_editor.sh).",
            "branches": {}, "species": {}}


def node_id(move):
    return move[5:].lower() if move.startswith("MOVE_") else move.lower()


def file_token(paths):
    h = hashlib.sha1()
    for p in paths:
        h.update(p.encode())
        h.update(open(p, "rb").read() if os.path.exists(p) else b"<missing>")
    return h.hexdigest()


def assign_slots(branch):
    """Fork options keep their order for good (a saved choice is an option index): each node gets a
    "slot" among its siblings when it is added, after the ones already there. Idempotent."""
    nodes = branch.get("nodes", {})
    sibs = {}
    for nid, n in nodes.items():
        sibs.setdefault(n.get("parent"), []).append(nid)
    for ids in sibs.values():
        taken = [nodes[i]["slot"] for i in ids if isinstance(nodes[i].get("slot"), int)]
        nxt = max(taken) + 1 if taken else 0
        for nid in sorted((i for i in ids if not isinstance(nodes[i].get("slot"), int)),
                          key=lambda i: (int(nodes[i].get("level", 1)), i)):
            nodes[nid]["slot"] = nxt
            nxt += 1
    return branch


def load_data(path=None):
    path = path or EDITOR_JSON   # read at call time, so tests can point it at a copy
    if not os.path.exists(path):
        return empty_data()
    data = json.load(open(path))
    if data.get("format") != FORMAT:
        raise ValueError(f"{path}: not a talent editor file")
    if data.get("version", 0) > VERSION:
        raise ValueError(f"{path}: format version {data['version']} is newer than this editor ({VERSION})")
    data.setdefault("branches", {})
    data.setdefault("species", {})
    for br in data["branches"].values():
        assign_slots(br)
    return data


def dump_data(data):
    """Stable, diff-friendly layout: sorted keys, one branch / one species per block."""
    data = copy.deepcopy(data)
    data["version"] = VERSION
    return json.dumps(data, indent=1, sort_keys=True, ensure_ascii=False) + "\n"


def atomic_write_many(files):
    """files: [(path, text)]. Writes temp files next to each target, then replaces them all."""
    temps = []
    try:
        for path, text in files:
            fd, tmp = tempfile.mkstemp(dir=os.path.dirname(path), prefix=".tmp-", suffix=os.path.basename(path))
            with os.fdopen(fd, "w") as f:
                f.write(text)
            temps.append((tmp, path))
        for tmp, path in temps:
            os.replace(tmp, path)
    finally:
        for tmp, _ in temps:
            if os.path.exists(tmp):
                os.unlink(tmp)


class Issue(dict):
    def __init__(self, level, code, text, species=None, branch=None, node=None):
        super().__init__(level=level, code=code, text=text, species=species, branch=branch, node=node)


class Model:
    def __init__(self, game=None):
        self.game = game or GameData()

    # -- resolution -----------------------------------------------------------------------------
    def children(self, branch):
        kids = {nid: [] for nid in branch["nodes"]}
        for nid, n in branch["nodes"].items():
            if n.get("parent") in kids:
                kids[n["parent"]].append(nid)
        for k in kids.values():
            k.sort(key=lambda x: (branch["nodes"][x].get("slot", 99), x))
        return kids

    def roots(self, branch):
        r = [nid for nid, n in branch["nodes"].items() if not n.get("parent")]
        return sorted(r, key=lambda x: (branch["nodes"][x].get("slot", 99), x))

    def branch_root(self, branch):
        roots = self.roots(branch)
        return roots[0] if len(roots) == 1 else None

    def subtree(self, branch, root):
        kids, out, stack = self.children(branch), [], [root]
        while stack:
            cur = stack.pop(0)
            if cur in branch["nodes"] and cur not in out:
                out.append(cur)
                stack[0:0] = kids.get(cur, [])
        return out

    def default_level(self, sp, branch, nid):
        mv = branch["nodes"][nid]["move"]
        own = self.game.pool[sp]["own_levels"].get(mv)
        if own is not None:
            return own
        lu = self.game.pool[sp]["levelup"].get(mv)
        return lu["level"] if lu else max(1, int(branch["nodes"][nid].get("level", 1)))

    def resolve(self, data, sp):
        """The species' view of each mapped branch: every node from its effective root, with state
        included / skipped / ineligible, its effective parent, level and requirements."""
        g, out = self.game, []
        spec = data["species"].get(sp, {})
        for mi, m in enumerate(spec.get("branches", [])):
            br = data["branches"].get(m.get("branch"))
            if br is None:
                out.append({"branch": m.get("branch"), "missing": True, "nodes": []})
                continue
            root = m.get("root") or self.branch_root(br)
            if root in br["nodes"]:
                sub = self.subtree(br, root)
            else:   # a fork at the start: every root
                root, sub = None, [x for r in self.roots(br) for x in self.subtree(br, r)]
            skip, elig = set(m.get("skip", [])), set(m.get("eligible", []))
            nodes, included = [], set()
            for nid in sub:
                n = br["nodes"][nid]
                mv = n["move"]
                learn = g.can_learn(sp, mv)
                state = "skipped" if nid in skip else ("included" if learn or nid in elig else "ineligible")
                if state == "included":
                    included.add(nid)
                ov = m.get("nodes", {}).get(nid, {})
                nodes.append({"id": nid, "move": mv, "parent": n.get("parent") if nid != root else None, "slot": n.get("slot", 99),
                              "state": state, "override": nid in elig and not learn,
                              "level": int(ov.get("level", self.default_level(sp, br, nid))),
                              "role": ov.get("role"), "points": ov.get("points"),
                              "prereqs": list(ov.get("prereqs", [])), "match": ov.get("match", "all"),
                              "join": bool(n.get("join")) and nid != root, "affinity": ov.get("affinity"),
                              "egg": n.get("egg"),   # F065 (D115-3): "also" | "only" | "off"
                              "sources": g.move_sources(sp, mv)})
            by = {n["id"]: n for n in nodes}
            for n in nodes:   # effective parent: nearest included ancestor
                p = n["parent"]
                while p is not None and p not in included:
                    p = by[p]["parent"] if p in by else None
                n["eff_parent"] = p
            out.append({"branch": m["branch"], "name": br["name"], "role": br["role"], "root": root,
                        "index": mi, "nodes": nodes, "evolves_from": br.get("evolves_from")})
        return out

    def mapped_moves(self, data, sp):
        moves = set()
        for rb in self.resolve(data, sp):
            moves |= {n["move"] for n in rb["nodes"] if n["state"] == "included"}
        return moves

    # -- projection and inheritance --------------------------------------------------------------
    def project(self, data, sp):
        """A draft mapping for a species without one: its current game tree where the editor's
        branches can express it (Reset on an imported Pokémon); otherwise its parent's mapping where it has one (keeps
        slots and progress), plus other branches of its family that fit its level-up moves."""
        g = self.game
        import import_game   # imported lazily: it builds on this module
        mapping = import_game.game_mapping(self, data, sp)
        if mapping is not None:   # its current game tree, as imported
            return mapping
        mapping = {"branches": [], "decisions": {}, "abilities": copy.deepcopy(g.trees.get(sp, {}).get("abilities", []))}
        used = set()
        par = g.parent(sp)
        while par and par not in data["species"]:
            par = g.parent(par)
        if par:
            for m in data["species"][par].get("branches", []):
                mm = {"branch": m["branch"], "root": m.get("root"), "skip": list(m.get("skip", [])),
                      "eligible": list(m.get("eligible", [])), "nodes": {}}
                br = data["branches"].get(m["branch"])
                for nid, ov in m.get("nodes", {}).items():
                    keep = dict(ov)
                    # its own learnset level is its natural gate; otherwise the parent's
                    if br and nid in br["nodes"] and br["nodes"][nid]["move"] in g.pool[sp]["own_levels"]:
                        keep.pop("level", None)
                    if keep:
                        mm["nodes"][nid] = keep
                mapping["branches"].append(mm)
                used.add(m["branch"])
            mapping["decisions"] = copy.deepcopy(data["species"][par].get("decisions", {}))
        # Other branches its family already uses that fit its level-up moves, up to the game's limit
        # (only the family's: with every game tree imported there are thousands of shared branches).
        levelup = set(g.pool[sp]["levelup"])
        family = [m["branch"] for s in g.families.get(g.family_of.get(sp), [sp]) if s != sp
                  for m in data["species"].get(s, {}).get("branches", [])]
        for bid in dict.fromkeys(family):
            br = data["branches"].get(bid)
            if bid in used or br is None or len(mapping["branches"]) >= tt.MAX_BRANCHES:
                continue
            used.add(bid)
            fits = [nid for nid, n in br["nodes"].items() if n["move"] in levelup]
            if fits:
                root = self.branch_root(br)
                # effective root: the shallowest node it learns natively
                sub = self.subtree(br, root) if root else []
                first = next((nid for nid in sub if g.can_learn(sp, br["nodes"][nid]["move"])), root)
                mapping["branches"].append({"branch": bid, "root": first, "skip": [], "eligible": [], "nodes": {}})
        return mapping

    # -- validation ------------------------------------------------------------------------------
    def validate_branch(self, bid, br):
        issues = []
        if br.get("role") not in ROLES:
            issues.append(Issue("error", "role", f"Branch {br.get('name', bid)} needs a role ({', '.join(ROLES)})", branch=bid))
        roots = self.roots(br)
        if br["nodes"] and not 1 <= len(roots) <= tt.MAX_CHOICES:
            issues.append(Issue("error", "root", f"Branch {br.get('name', bid)} needs 1 to {tt.MAX_CHOICES} starting moves (has {len(roots)})", branch=bid))
        seen_moves = {}
        for nid, n in br["nodes"].items():
            if n["move"] not in self.game.moves:
                issues.append(Issue("error", "move", f"Unknown move {n['move']}", branch=bid, node=nid))
            if n["move"] in seen_moves:
                issues.append(Issue("warning", "duplicate", f"{self.mname(n['move'])} appears twice in {br['name']} (on different paths)", branch=bid, node=nid))
            seen_moves[n["move"]] = nid
            if n.get("parent") and n["parent"] not in br["nodes"]:
                issues.append(Issue("error", "parent", f"{self.mname(n['move'])}: parent {n['parent']} is not in the branch", branch=bid, node=nid))
        # F065 (D115-3): an Egg only node is its own one-node branch (levelling never reaches it)
        kids_of = self.children(br)
        for nid, n in br["nodes"].items():
            if n.get("egg") not in (None, "also", "only", "off"):
                issues.append(Issue("error", "egg", f"{self.mname(n['move'])}: unknown egg flag {n['egg']}", branch=bid, node=nid))
            if n.get("egg") == "only" and (n.get("parent") or kids_of.get(nid) or len(br["nodes"]) != 1):
                issues.append(Issue("error", "egg", f"{self.mname(n['move'])} is Egg only: it must be a branch of its own (no moves before or after it)", branch=bid, node=nid))
        # cycles in parent links
        for nid in br["nodes"]:
            cur, seen = nid, set()
            while cur and cur in br["nodes"]:
                if cur in seen:
                    issues.append(Issue("error", "cycle", f"Branch {br['name']}: progression loops back through {self.mname(br['nodes'][nid]['move'])}", branch=bid, node=nid))
                    break
                seen.add(cur)
                cur = br["nodes"][cur].get("parent")
        for nid, kids in self.children(br).items():
            kids = [k for k in kids if not br["nodes"][k].get("join")]
            if len(kids) > tt.MAX_CHOICES:
                issues.append(Issue("error", "fork", f"{self.mname(br['nodes'][nid]['move'])} forks into {len(kids)} moves (max {tt.MAX_CHOICES})", branch=bid, node=nid))
        return issues

    def mname(self, mv):
        return self.game.moves.get(mv, {}).get("name", mv)

    def validate_species(self, data, sp, resolved=None):
        """Issues for one species' mapping: structure, levels, prerequisites, capacity."""
        g = self.game
        issues = []
        spec = data["species"].get(sp)
        if spec is None:
            return issues
        resolved = resolved if resolved is not None else self.resolve(data, sp)
        ids = [m.get("branch") for m in spec.get("branches", [])]
        if len(ids) != len(set(ids)):
            issues.append(Issue("error", "duplicate", "A branch is mapped twice", species=sp))
        if len(resolved) > tt.MAX_BRANCHES:
            issues.append(Issue("error", "capacity", f"{len(resolved)} branches: the game holds {tt.MAX_BRANCHES}", species=sp))
        elif len(resolved) == tt.MAX_BRANCHES:
            issues.append(Issue("warning", "capacity", f"{tt.MAX_BRANCHES} branches fill the battle list: a taught (TM/tutor) move will have to replace a branch", species=sp))
        elif len(resolved) > tt.DESIGN_BRANCHES:   # D096-1
            issues.append(Issue("warning", "capacity", f"{len(resolved)} branches: trees aim for about {tt.DESIGN_BRANCHES}, so taught moves keep room in the battle list (D096)", species=sp))
        where = {}   # move -> (branch, node)
        for rb in resolved:
            if rb.get("missing"):
                issues.append(Issue("error", "missing", f"Branch {rb['branch']} no longer exists", species=sp, branch=rb["branch"]))
                continue
            inc = [n for n in rb["nodes"] if n["state"] == "included"]
            if not inc:
                issues.append(Issue("warning", "empty", f"{rb['name']}: no move this Pokémon can learn", species=sp, branch=rb["branch"]))
            for n in inc:
                if n["move"] in where and where[n["move"]][0] is not rb:
                    issues.append(Issue("warning", "duplicate", f"{self.mname(n['move'])} is on two branches (the battle list shows it once)", species=sp, branch=rb["branch"], node=n["id"]))
                if n["move"] not in where:
                    where[n["move"]] = (rb, n)
        off_tree = {n["move"] for rb in resolved for n in rb.get("nodes", []) if n["state"] != "included"}
        for rb in resolved:
            if rb.get("missing"):
                continue
            by = {n["id"]: n for n in rb["nodes"]}
            inc = [n for n in rb["nodes"] if n["state"] == "included"]
            kids = {}
            for n in inc:
                if not n["join"]:
                    kids.setdefault(n["eff_parent"], []).append(n)
            roots = kids.get(None, [])
            if len(roots) > tt.MAX_CHOICES:
                issues.append(Issue("error", "root", f"{rb['name']}: {len(roots)} starting moves (max {tt.MAX_CHOICES} at a fork)", species=sp, branch=rb["branch"], node=roots[1]["id"]))
            elif len(roots) > 1 and any(n["parent"] is not None for n in roots):
                issues.append(Issue("warning", "ambiguous", f"{rb['name']}: skipped moves make {', '.join(self.mname(n['move']) for n in roots)} a fork at the start", species=sp, branch=rb["branch"], node=roots[0]["id"]))
            for pid, ks in kids.items():
                if pid is None:
                    continue
                if len(ks) > tt.MAX_CHOICES:
                    issues.append(Issue("error", "fork", f"{self.mname(by[pid]['move'])}: {len(ks)} options (max {tt.MAX_CHOICES})", species=sp, branch=rb["branch"], node=pid))
                real = [n for n in ks if n["parent"] == pid]
                if len(ks) > 1 and len(real) != len(ks):
                    issues.append(Issue("warning", "ambiguous", f"Skipping moves under {self.mname(by[pid]['move'])} makes {', '.join(self.mname(n['move']) for n in ks)} a fork", species=sp, branch=rb["branch"], node=pid))
            # forks: a fork inside a fork's option is reported by compiling (one choice at a time);
            # forks after a fork (joining nodes) are a new choice
            forks = [pid for pid, ks in kids.items() if pid is not None and len(ks) > 1]
            for f in forks:
                ks = kids[f]
                levels = sorted({n["level"] for n in ks})
                if len(levels) > 1:
                    issues.append(Issue("warning", "fork-level", f"Options of {self.mname(by[f]['move'])} unlock together in game, at Lv {levels[-1]} (the latest)", species=sp, branch=rb["branch"], node=f))
                reqs = {(n.get("role"), n.get("points"), tuple(n["prereqs"])) for n in ks}
                if len(reqs) > 1:
                    issues.append(Issue("warning", "fork-req", f"Options of {self.mname(by[f]['move'])} are gated together in game: the fork needs every option's requirements", species=sp, branch=rb["branch"], node=f))
            for n in inc:
                p = n["eff_parent"]
                if p is not None and by[p]["level"] > n["level"]:
                    issues.append(Issue("error", "level", f"{self.mname(n['move'])} (Lv {n['level']}) comes before its parent {self.mname(by[p]['move'])} (Lv {by[p]['level']})", species=sp, branch=rb["branch"], node=n["id"]))
                if not 1 <= n["level"] <= 100:
                    issues.append(Issue("error", "level", f"{self.mname(n['move'])}: level must be 1-100", species=sp, branch=rb["branch"], node=n["id"]))
                if n.get("points") is not None and (n.get("role") not in ROLES or not 0 <= int(n["points"]) <= 255):
                    issues.append(Issue("error", "points", f"{self.mname(n['move'])}: role points need a role and 0-255", species=sp, branch=rb["branch"], node=n["id"]))
                if len(n["prereqs"]) > tt.MAX_RULE_PREREQS:
                    issues.append(Issue("error", "prereq", f"{self.mname(n['move'])}: at most {tt.MAX_RULE_PREREQS} prerequisite moves", species=sp, branch=rb["branch"], node=n["id"]))
                for pm in n["prereqs"]:
                    if pm not in where and pm in off_tree:
                        continue   # reported below, with the reason it is off the tree
                    if pm not in where:
                        issues.append(Issue("error", "unreachable", f"{self.mname(n['move'])} needs {self.mname(pm)}, which is not on this Pokémon's tree", species=sp, branch=rb["branch"], node=n["id"]))
                        continue
                    prb, pn = where[pm]
                    if prb is rb:
                        anc, cur = set(), n["eff_parent"]
                        while cur:
                            anc.add(cur)
                            cur = by[cur]["eff_parent"]
                        if pn["id"] not in anc:
                            issues.append(Issue("error", "unreachable", f"{self.mname(n['move'])} needs {self.mname(pm)}, but that is on another path of the same fork", species=sp, branch=rb["branch"], node=n["id"]))
                    elif pn["level"] > n["level"]:
                        issues.append(Issue("warning", "level", f"{self.mname(n['move'])} (Lv {n['level']}) needs {self.mname(pm)}, which comes later (Lv {pn['level']})", species=sp, branch=rb["branch"], node=n["id"]))
                    # an early fork closing a later option
                    if prb is not rb:
                        pby = {x["id"]: x for x in prb["nodes"]}
                        pk = {}
                        for x in prb["nodes"]:
                            if x["state"] == "included":
                                pk.setdefault(x["eff_parent"], []).append(x)
                        cur = pn
                        while cur is not None:
                            sibs = pk.get(cur["eff_parent"], [])
                            if cur["eff_parent"] is not None and len(sibs) > 1 and max(s["level"] for s in sibs) < n["level"]:
                                issues.append(Issue("warning", "fork-closes", f"Choosing at {self.mname(pby[cur['eff_parent']]['move'])} (Lv {max(s['level'] for s in sibs)}) decides whether {self.mname(n['move'])} (Lv {n['level']}) can ever unlock", species=sp, branch=prb["branch"], node=cur["eff_parent"]))
                            cur = pby.get(cur["eff_parent"])
            # skipped nodes that other nodes need
            for n in rb["nodes"]:
                if n["state"] != "included":
                    for other in where.values():
                        if n["move"] in other[1]["prereqs"]:
                            why = "skips" if n["state"] == "skipped" else "cannot learn (use + to add it)"
                            issues.append(Issue("error", "unreachable", f"{self.mname(other[1]['move'])} needs {self.mname(n['move'])}, which this Pokémon {why}", species=sp, branch=rb["branch"], node=n["id"]))
        # prerequisite cycles across branches
        graph = {}
        for rb, n in where.values():
            deps = set(n["prereqs"])
            if n["eff_parent"]:
                deps.add({x["id"]: x for x in rb["nodes"]}[n["eff_parent"]]["move"])
            graph[n["move"]] = deps
        state = {}
        def visit(v, stack):
            state[v] = 1
            for w in graph.get(v, ()):
                if state.get(w) == 1:
                    issues.append(Issue("error", "cycle", f"Prerequisites loop: {' → '.join(self.mname(x) for x in stack + [w])}", species=sp, branch=where[v][0]["branch"], node=where[v][1]["id"]))
                elif w in graph and not state.get(w):
                    visit(w, stack + [w])
            state[v] = 2
        for v in sorted(graph):
            if not state.get(v):
                visit(v, [v])
        for d, dec in spec.get("decisions", {}).items():
            if dec.get("kind") == "exclude" and not dec.get("reason", "").strip():
                issues.append(Issue("error", "decision", f"Excluding {self.mname(d)} needs a reason", species=sp))
            if dec.get("kind") == "teach" and not g.teachable(sp, d):
                issues.append(Issue("error", "decision", f"{self.mname(d)} is kept teach-only but {g.label(sp)} cannot be taught it", species=sp))
        own_abilities = [x for x in g.species_core.get(sp, {}).get("abilities", []) if x != "ABILITY_NONE"]
        for a in spec.get("abilities", []):
            if a.get("role") not in ROLES or not 1 <= int(a.get("level", 0)) <= 100 or a.get("ability") not in g.abilities:
                issues.append(Issue("error", "ability", f"Bad ability node {a}", species=sp))
            # F066 (D116): a growth line comes from one of its own abilities or an earlier ability node
            src = a.get("from")
            earlier = [b["ability"] for b in spec.get("abilities", []) if int(b.get("level", 0)) < int(a.get("level", 0))]
            if src and src not in own_abilities and src not in earlier:
                issues.append(Issue("error", "ability", f"{a.get('ability')} grows from {src}, which this Pokémon can't have by then", species=sp))
        try:
            compiled = self.compile_species(data, sp, resolved)
            for b in compiled["branches"]:
                if len(b["nodes"]) > tt.MAX_NODES:
                    issues.append(Issue("error", "nodes", f"{b['name']} needs {len(b['nodes'])} game nodes (max {tt.MAX_NODES}): fewer levels or split it", species=sp))
            # A saved choice is an option index and is kept on evolving: the pre-evolution's options
            # at a shared fork must come first, in the same order.
            par = g.parent(sp)
            if par and par in data["species"]:
                mine = self.fork_options(resolved, compiled)
                theirs = self.fork_options(self.resolve(data, par))
                for bid, opts in theirs.items():
                    if bid in mine and mine[bid][:len(opts)] != opts:
                        issues.append(Issue("error", "fork-order",
                                            f"{data['branches'][bid]['name']}: the fork offers {', '.join(map(self.mname, mine[bid]))} but "
                                            f"{g.label(par)} offers {', '.join(map(self.mname, opts))}: a choice would change move on evolving "
                                            f"(make the same options eligible, or add new ones last)", species=sp, branch=bid))
        except CompileError as e:
            issues.append(Issue("error", "compile", str(e), species=sp))
        return dedupe(issues)

    def fork_options(self, resolved, compiled=None):
        """{branch id: the moves offered at its fork} (branches with a fork only)."""
        out = {}
        for rb in resolved:
            if rb.get("missing"):
                continue
            try:
                cb = self.compile_branch(rb) if compiled is None else compiled["branches"][rb["index"]]
            except CompileError:
                continue
            for n in cb["nodes"]:
                if len(n["moves"]) > 1 and not n.get("follows"):
                    out[rb["branch"]] = list(n["moves"])
                    break
        return out

    # -- compilation ----------------------------------------------------------------------------
    def compile_species(self, data, sp, resolved=None):
        """Talent-tree JSON for one species (branches in its mapping's order, abilities)."""
        resolved = resolved if resolved is not None else self.resolve(data, sp)
        branches = []
        for rb in resolved:
            if rb.get("missing"):
                raise CompileError(f"branch {rb['branch']} does not exist")
            branches.append(self.compile_branch(rb))
        spec = data["species"].get(sp, {})
        out = {"branches": branches}
        ab = sorted(spec.get("abilities", []), key=lambda a: (a["level"], a["ability"]))
        if ab or ("abilities" in spec and spec.get("keep_order")):   # imported: as the game had it
            out["abilities"] = [dict({"level": int(a["level"]), "role": a["role"], "ability": a["ability"]},
                                     **({"from": a["from"]} if a.get("from") else {})) for a in ab]
        return out

    def node_rules(self, n, ancestors, option=None):
        rules = []
        prereqs = [p for p in n["prereqs"] if p not in ancestors]
        if n.get("match") == "any" and len(prereqs) < len(n["prereqs"]):
            prereqs = []   # an ancestor on its own path already meets "any one of these"
        r = {}
        if option is not None:
            r["option"] = option
        if n.get("points") is not None and n.get("role"):
            r["role"], r["points"] = n["role"], int(n["points"])
        if prereqs:
            r["moves"] = prereqs
            if n.get("match") == "any" and len(prereqs) > 1:
                r["match"] = "any"
        if "points" in r or "moves" in r:
            rules.append(r)
        return rules

    def compile_branch(self, rb):
        """Game nodes for one resolved branch. A step is one move or a fork (its options); after a
        fork, each option's straight chain becomes aligned "follows" nodes, then the nodes joining
        after the fork are the next step (one move: the options converge; several: a new choice)."""
        inc = [n for n in rb["nodes"] if n["state"] == "included"]
        kids = {}
        for n in inc:
            kids.setdefault(n["eff_parent"], []).append(n)
        for v in kids.values():
            v.sort(key=lambda x: (x["slot"], x["id"]))   # stable option order (assign_slots)
        out = {"name": rb["name"], "role": rb["role"], "nodes": []}
        nodes = out["nodes"]
        current = [n for n in kids.get(None, []) if not n["join"]]
        path = []

        def plain(cur, rules_anc):
            node = {"level": tt.TALENT_LEVEL_EGG if cur.get("egg") == "only" else cur["level"], "moves": [cur["move"]]}
            rules = self.node_rules(cur, rules_anc)
            if rules:
                node["rules"] = rules
            if cur.get("affinity") is not None:
                node["affinity"] = cur["affinity"]
            return node

        while current:
            if len(current) == 1:
                cur = current[0]
                path.append(cur["move"])
                nodes.append(plain(cur, set(path[:-1])))
                current = kids.get(cur["id"], [])
                continue
            # a fork: each option's chain (non-joining descendants) must be straight
            chains = []
            for k in current:
                chain, c = [k], k
                while True:
                    nxt = [x for x in kids.get(c["id"], []) if not x["join"]]
                    if not nxt:
                        break
                    if len(nxt) > 1:
                        raise CompileError(f"{rb['name']}: a second fork under {c['move']} (one choice at a time: make the later options join after the fork)")
                    c = nxt[0]
                    chain.append(c)
                chains.append(chain)
            fork = {"level": max(ch[0]["level"] for ch in chains), "moves": [ch[0]["move"] for ch in chains]}
            rules = []
            for ch in chains:   # options are gated together: every option's requirements
                for r in self.node_rules(ch[0], set(path)):
                    if r not in rules:
                        rules.append(r)
            if rules:
                fork["rules"] = rules
            aff = [ch[0]["affinity"] for ch in chains if ch[0].get("affinity") is not None]
            if aff:
                fork["affinity"] = max(aff)
            nodes.append(fork)
            moves_now = [ch[0]["move"] for ch in chains]
            events = sorted(((n["level"], i, n) for i, ch in enumerate(chains) for n in ch[1:]), key=lambda e: (e[0], e[1]))
            group = []

            def flush(group):
                if not group:
                    return
                node = {"level": group[0][0], "moves": None, "follows": True}
                rules = []
                for lvl, i, n in group:
                    moves_now[i] = n["move"]
                    anc = set(path) | {c["move"] for c in chains[i] if c["level"] <= n["level"] and c is not n}
                    rules += self.node_rules(n, anc, option=i)
                node["moves"] = list(moves_now)
                if rules:
                    node["rules"] = rules
                nodes.append(node)
            for e in events:
                if group and (e[0] != group[0][0] or any(g[1] == e[1] for g in group)):
                    flush(group)
                    group = []
                group.append(e)
            flush(group)
            joiners, seen = [], set()
            for ch in chains:
                for c in ch:
                    for x in kids.get(c["id"], []):
                        if x["join"] and x["id"] not in seen:
                            seen.add(x["id"])
                            joiners.append(x)
            joiners.sort(key=lambda x: (x["slot"], x["id"]))
            current = joiners
        if rb.get("evolves_from") is not None:
            out["evolves_from"] = rb["evolves_from"]
        return out

    def family_status(self, data, fid):
        g = self.game
        members = g.families[fid]
        need = [s for s in members if s not in g.followers]
        missing = [s for s in need if s not in data["species"]]
        return members, need, missing

    def _keep_parent_slots(self, work, sp, par, carried, own_copy=False):
        """An evolution keeps its pre-evolution's branch slots, in order, matched by name as the game
        does (or by "evolves_from", F042). A slot the evolution lacks (the owner added a branch to the
        pre-evolution) is carried into it; its own other branches follow, in its order."""
        def name(m, pre=None):
            br = work["branches"].get(m["branch"], {})
            ef = br.get("evolves_from")
            if pre is not None and isinstance(ef, dict):
                return ef.get(pre, br.get("name"))
            if pre is not None and ef is not None and not isinstance(ef, dict):
                return ef
            return br.get("name")
        spec, pspec = work["species"][sp], work["species"][par]
        want = [name(m) for m in pspec.get("branches", [])]
        own = spec.get("branches", [])
        if [name(m, par) for m in own][:len(want)] == want:
            return
        used, ordered = set(), []
        for i, w in enumerate(want):
            j = next((k for k, m in enumerate(own) if k not in used and name(m, par) == w), None)
            if j is None:
                m = copy.deepcopy(pspec["branches"][i])
                if own_copy and m.get("branch") in work["branches"]:   # F070: the evolution's own copy
                    import independent
                    br = work["branches"][m["branch"]]
                    root = self.branch_root(br) or "fork"
                    m["branch"] = independent.fresh_id(sp, root, set(work["branches"]))
                    work["branches"][m["branch"]] = copy.deepcopy(br)
                ordered.append(m)
                carried.append((sp, w))
            else:
                used.add(j)
                ordered.append(own[j])
        spec["branches"] = ordered + [m for k, m in enumerate(own) if k not in used]

    def carry_parent_slots(self, data, fams):
        """In place, for saving: each mapped evolution with the imported (kept) order gets the branch
        slots its pre-evolution gained, so the editor's data shows what the game will have.
        Returns [{species, label, branch}]."""
        g, carried = self.game, []
        for fid in sorted(fams):
            for sp in sorted(g.families.get(fid, []), key=g.depth):
                par = g.pre.get(sp, (None,))[0]
                if par and sp in data["species"] and par in data["species"] and data["species"][sp].get("keep_order"):
                    self._keep_parent_slots(data, sp, par, c := [], own_copy=True)
                    carried += [{"species": s, "label": g.label(s), "branch": nm} for s, nm in c]
        return carried

    def _pair_other_parents(self, sp, tree, used, others):
        """F044/F070: a species with several pre-evolutions (Solarush: Rapidash and Zebstrika) keeps
        each one's progress by slot, so its "evolves_from" names are positional: slot i takes over
        pre-evolution P's slot i. Its order follows `used`; the others' names are re-paired by slot
        (the game ignores the names; the tree check reads them)."""
        pres = self.game.pres.get(sp, [])
        if len(pres) < 2:
            return
        for P in pres:
            if P == used:
                continue
            ptree = others.get(P)
            if not ptree:
                continue
            plist = [b["name"] for b in ptree.get("branches", [])]
            for i, b in enumerate(tree["branches"]):
                ef = b.get("evolves_from")
                ef = dict(ef) if isinstance(ef, dict) else ({used: ef} if ef is not None else {})
                if i < len(plist) and plist[i] != b["name"]:
                    ef[P] = plist[i]
                else:
                    ef.pop(P, None)
                if ef:
                    b["evolves_from"] = ef
                else:
                    b.pop("evolves_from", None)

    def compile_family(self, data, fid, lenient=False, carried=None, others=None):
        """{species: tree} for a family, slots kept along evolutions. Raises CompileError with the
        exact blocker. lenient (playtest): unmapped members get their projected draft."""
        g = self.game
        members, need, missing = self.family_status(data, fid)
        if missing and not lenient:
            raise CompileError("family not fully mapped yet: " + ", ".join(g.label(s) for s in missing))
        work = copy.deepcopy(data)
        for s in missing:
            work["species"][s] = self.project(work, s)
        trees, problems = {}, []
        carried = carried if carried is not None else []
        order = sorted(need, key=lambda s: g.depth(s))
        for sp in order:
            par = g.parent(sp)
            while par and par in g.followers:
                par = g.parent(par)
            spec = work["species"][sp]
            if par in trees and not spec.get("keep_order"):   # keep the parent's slots first, in order, matched by name (F070: ids are each Pokémon's own)
                self._keep_parent_slots(work, sp, par, carried)
            elif par in trees and sp in g.pre:   # imported order: an evolution still starts with every slot of its pre-evolution (the game's check; forms and Megas are not checked)
                self._keep_parent_slots(work, sp, par, carried)
            issues = [i for i in self.validate_species(work, sp) if i["level"] == "error"]
            if issues:
                problems.append(f"{g.label(sp)}: " + "; ".join(i["text"] for i in issues))
                continue
            trees[sp] = self.compile_species(work, sp)
            self._pair_other_parents(sp, trees[sp], par, dict(others or self.game.trees, **trees))
        if problems:
            raise CompileError(" | ".join(problems))
        for sp in members:
            if sp in g.followers and sp in work["species"] and sp in data["species"]:
                issues = [i for i in self.validate_species(work, sp) if i["level"] == "error"]
                if issues:
                    raise CompileError(f"{g.label(sp)}: " + "; ".join(i["text"] for i in issues))
                trees[sp] = self.compile_species(work, sp)   # a cosmetic form with its own tree
            elif sp in g.followers:
                base = g.parent(sp)
                while base in g.followers:
                    base = g.parent(base)
                if base in trees:
                    trees[sp] = copy.deepcopy(trees[base])
        return trees

    def family_egg_moves(self, data, fid, root=None):
        """F065 (D115-3): egg moves the editor changed, per egg species of the family (a regional
        form hatches from its own root): {root: list}. Each list is the upstream list, minus moves
        turned off, plus moves flagged Egg or Egg only on the branches of the Pokémon hatching from
        that root; an explicit flag beats a removal. A root left as the game has it is not listed."""
        g = self.game
        members = g.families.get(fid, [fid])
        out = {}
        for r in dict.fromkeys(g.egg_root(sp) for sp in members):
            if root is not None and r != root:
                continue
            line = [sp for sp in members if g.egg_root(sp) == r]
            upstream = list(g.egg_upstream.get(r, []))
            on, off = [], set()
            for sp in line:
                off |= set(data["species"].get(sp, {}).get("egg_off", []))   # removed in the Egg moves card
                for m in data["species"].get(sp, {}).get("branches", []):
                    br = data["branches"].get(m.get("branch"))
                    for n in (br or {}).get("nodes", {}).values():
                        if n.get("egg") in ("also", "only"):
                            on.append(n["move"])
                        elif n.get("egg") == "off":
                            off.add(n["move"])
            off -= set(on)
            eggs = [mv for mv in upstream if mv not in off] + [mv for mv in dict.fromkeys(on) if mv not in upstream]
            if eggs != upstream:
                out[r] = eggs
        return out

    def egg_view(self, data, sp):
        """F065: the editor's Egg moves card for the egg species sp hatches from."""
        g = self.game
        root = g.egg_root(sp)
        upstream = list(g.egg_upstream.get(root, []))
        eggs = self.family_egg_moves(data, g.family_of.get(sp, sp), root=root).get(root)
        return {"upstream": upstream, "list": upstream if eggs is None else eggs, "changed": eggs is not None,
                "names": {mv: self.mname(mv) for mv in set(upstream) | set(eggs or [])}}

    def compile_all(self, data, lenient_families=(), trees_json=None, only=None):
        """talent_trees.json content with every compilable family replaced (only: just these families;
        the others keep the game's trees, which the editor data already matches). Returns (json, report)."""
        g = self.game
        base = copy.deepcopy(trees_json if trees_json is not None else tt.normalise_roles(json.load(open(tt.JSON_OUT))))
        report = {"compiled": [], "blocked": [], "carried": []}
        fams = sorted({g.family_of[s] for s in data["species"] if s in g.family_of} | set(lenient_families))
        if only is not None:
            fams = sorted(set(only) | set(lenient_families))
        for fid in fams:
            carried = []
            try:
                trees = self.compile_family(data, fid, lenient=fid in lenient_families, carried=carried, others=base["species"])
            except CompileError as e:
                report["blocked"].append({"family": fid, "label": g.label(fid), "reason": str(e)})
                continue
            for sp, tree in trees.items():
                base["species"][sp] = tree
            eggs = self.family_egg_moves(data, fid)   # F065
            for sp in g.families.get(fid, [fid]):   # the egg species' own list (GetSpeciesEggMoves)
                if sp in eggs:
                    base.setdefault("egg_moves", {})[sp] = eggs[sp]
                elif sp in base.get("egg_moves", {}):
                    del base["egg_moves"][sp]
            if base.get("egg_moves") == {}:
                del base["egg_moves"]
            report["compiled"].append({"family": fid, "label": g.label(fid), "species": sorted(trees)})
            report["carried"] += [{"species": sp, "label": g.label(sp), "branch": nm} for sp, nm in carried]
        return base, report

    # -- dashboard -------------------------------------------------------------------------------
    def coverage(self, data, sp):
        g = self.game
        scope = g.scope_moves(sp)
        spec = data["species"].get(sp)
        if spec is None:
            return {"scope": len(scope), "tree": 0, "teach": 0, "exclude": 0, "decided": 0, "missing": scope}
        mapped = self.mapped_moves(data, sp)
        dec = spec.get("decisions", {})
        tree = [m for m in scope if m in mapped]
        teach = [m for m in scope if m not in mapped and dec.get(m, {}).get("kind") == "teach" and g.teachable(sp, m)]
        excl = [m for m in scope if m not in mapped and dec.get(m, {}).get("kind") == "exclude" and dec[m].get("reason")]
        decided = set(tree) | set(teach) | set(excl)
        return {"scope": len(scope), "tree": len(tree), "teach": len(teach), "exclude": len(excl),
                "decided": len(decided), "missing": [m for m in scope if m not in decided]}

    def dashboard(self, data):
        g = self.game
        rows = []
        complete = progress = unreviewed = 0
        for sp in sorted(g.in_scope(), key=lambda s: g.order[s]):
            cov = self.coverage(data, sp)
            if sp not in data["species"]:
                status = "Unmapped"
            elif data["species"][sp].get("imported"):
                status = "Imported"   # the game's tree, not reviewed in the editor yet
            elif cov["missing"]:
                status = "In progress"
            else:
                errs = [i for i in self.validate_species(data, sp) if i["level"] == "error"]
                status = "Needs review" if errs else "Complete"
            complete += status == "Complete"
            progress += status in ("In progress", "Needs review")
            unreviewed += status in ("Unmapped", "Imported")
            rows.append({"id": sp, "label": g.label(sp), "family": g.family_of[sp], "status": status,
                         "coverage": cov["decided"] / cov["scope"] if cov["scope"] else 1.0,
                         "tree": cov["tree"], "teach": cov["teach"], "exclude": cov["exclude"], "scope": cov["scope"],
                         "icon": g.species_info.get(sp, {}).get("icon"), "types": g.species_info.get(sp, {}).get("types", [])})
        return {"pokemon_complete": complete, "pokemon_in_progress": progress, "pokemon_unreviewed": unreviewed,
                "pokemon_remaining": len(rows) - complete, "pokemon_total": len(rows), "rows": rows}


class CompileError(Exception):
    pass


def dedupe(issues):
    seen, out = set(), []
    for i in issues:
        k = (i["level"], i["code"], i["text"], i["branch"], i["node"])
        if k not in seen:
            seen.add(k)
            out.append(i)
    return out

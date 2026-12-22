"""Auto-populate (F048): a reviewable draft for one Pokémon.

Order of preference: its saved decisions (never changed), its parent's mapping (keeps branch slots
and learned progress across evolutions and forms), authored shared branches that hold its moves
(exact matches, with an eligibility check), then new branches for what is left, grouped by battle
purpose. Each suggestion says why; moves that fit nowhere cleanly are left for review.
"""
import copy

from gamedata import tt
from model import node_id

GUARD_EFFECTS = ("PROTECT", "ENDURE", "DETECT", "SUBSTITUTE", "KINGS_SHIELD", "SPIKY_SHIELD", "BANEFUL_BUNKER",
                 "MAT_BLOCK", "QUICK_GUARD", "WIDE_GUARD", "CRAFTY_SHIELD", "OBSTRUCT", "SILK_TRAP", "BURNING_BULWARK")
HEAL_EFFECTS = ("RESTORE_HP", "REST", "SOFTBOILED", "MOONLIGHT", "MORNING_SUN", "SYNTHESIS", "ROOST", "WISH",
                "HEAL_PULSE", "AQUA_RING", "INGRAIN", "SHORE_UP", "STRENGTH_SAP", "LIFE_DEW", "JUNGLE_HEALING")
FIELD_EFFECTS = ("RAIN_DANCE", "SUNNY_DAY", "SANDSTORM", "HAIL", "SNOWSCAPE", "TERRAIN", "SPIKES", "STEALTH_ROCK",
                 "STICKY_WEB", "REFLECT", "LIGHT_SCREEN", "AURORA_VEIL", "SAFEGUARD", "MIST", "TAILWIND", "TRICK_ROOM",
                 "GRAVITY", "WONDER_ROOM", "MAGIC_ROOM")
AFFLICT_EFFECTS = ("PARALYZE", "SLEEP", "POISON", "TOXIC", "WILL_O_WISP", "CONFUSE", "ATTRACT", "YAWN", "NIGHTMARE",
                   "LEECH_SEED", "CURSE", "TAUNT", "TORMENT", "ENCORE", "DISABLE", "EMBARGO", "HEAL_BLOCK")
PURPOSE_TEXT = {
    "Guard": "protects this Pokémon (Defense)",
    "Recover": "restores HP (Defense)",
    "Boost": "raises its own stats",
    "Debuff": "lowers the foe's stats",
    "Afflict": "inflicts a status or a lasting effect",
    "Field": "changes the field (weather, terrain, screens, hazards)",
    "Utility": "other support",
}


def purpose(game, mv):
    info = game.moves[mv]
    eff = info["effect"]
    role = game.move_role(mv)
    if info["category"] != "Status":
        return ("%s %s" % (info["type"], info["category"]), role,
                f"a {info['type']} {info['category'].lower()} attack ({info['power'] or '—'} power)")
    def has(keys):
        return any(k in eff for k in keys)
    if has(GUARD_EFFECTS) or mv in game.role_lists.get("sAscGuardMoves", ()):
        key = "Guard"
    elif has(HEAL_EFFECTS):
        key = "Recover"
    elif has(FIELD_EFFECTS):
        key = "Field"
    elif eff == "EFFECT_STAT_CHANGE":   # one effect for all stat moves: its target tells which
        key = "Boost" if info["target"] in ("TARGET_USER", "TARGET_USER_AND_ALLY", "TARGET_ALL_BATTLERS") else "Debuff"
    elif eff == "EFFECT_NON_VOLATILE_STATUS":
        key = "Afflict"
    elif "_UP" in eff or "DRAGON_DANCE" in eff or "SHELL_SMASH" in eff or "BULK_UP" in eff or "CALM_MIND" in eff:
        key = "Boost"
    elif "_DOWN" in eff:
        key = "Debuff"
    elif has(AFFLICT_EFFECTS):
        key = "Afflict"
    else:
        key = "Utility"
    role = "Defense" if key in ("Guard", "Recover") else role
    return (key, role, PURPOSE_TEXT[key])


def propose(model, data, sp):
    g = model.game
    work = copy.deepcopy(data)
    saved = sp in data["species"]
    mapping = copy.deepcopy(data["species"][sp]) if saved else model.project(work, sp)
    mapping.setdefault("decisions", {})
    mapping.setdefault("abilities", copy.deepcopy(g.trees.get(sp, {}).get("abilities", [])))
    work["species"][sp] = mapping
    explain, review, new_branches = [], [], {}
    par = g.parent(sp)
    for m in mapping["branches"]:
        br = work["branches"][m["branch"]]
        src = "inherited from " + g.label(par) if par in data["species"] and any(x["branch"] == m["branch"] for x in data["species"][par]["branches"]) else "shared branch fits its moves"
        if not saved or m not in data["species"][sp].get("branches", []):
            explain.append({"branch": m["branch"], "text": f"{br['name']}: {src}."})
    covered = model.mapped_moves(work, sp)
    decided = set(mapping["decisions"])
    remaining = [mv for mv in g.scope_moves(sp) if mv not in covered and mv not in decided]
    # moves an authored branch holds that this Pokémon cannot reach yet: already offered by project()
    groups = {}
    for mv in remaining:
        if mv in tt.ROLE_SKIP:
            if g.teachable(sp, mv):
                mapping["decisions"][mv] = {"kind": "teach", "reason": "Auto: general-purpose move with no role identity; kept teach-only."}
                explain.append({"move": mv, "text": f"{g.moves[mv]['name']}: kept teach-only (no role identity)."})
            else:
                review.append({"move": mv, "why": "general-purpose move with no role identity and no TM/tutor: map or exclude it"})
            continue
        key, role, why = purpose(g, mv)
        groups.setdefault((key, role), []).append((g.pool[sp]["levelup"][mv]["level"], g.moves[mv]["power"], mv, why))
    slots = tt.DESIGN_BRANCHES - len(mapping["branches"])   # D096-1: fill to about 16
    ordered = sorted(groups.items(), key=lambda kv: (0 if kv[0][1] == "Assault" else 1, -len(kv[1]), min(x[0] for x in kv[1])))
    for (key, role), items in ordered:
        items.sort()
        if slots <= 0:
            for _, _, mv, why in items:
                review.append({"move": mv, "why": f"no branch slot left ({tt.DESIGN_BRANCHES} branches, the design size): {why}"})
            continue
        chain = items[:tt.MAX_NODES]
        for _, _, mv, why in items[tt.MAX_NODES:]:
            review.append({"move": mv, "why": f"{key} line is full ({tt.MAX_NODES} levels): {why}"})
        root_mv = chain[0][2]
        bid = f"br_{sp[8:].lower()}_{node_id(root_mv)}"   # F070: the Pokémon's own branch
        while bid in work["branches"] or bid in new_branches:
            bid += "_2"
        nodes, prev, fork_at = {}, None, None
        for i, (lvl, pw, mv, why) in enumerate(chain):
            parent = prev
            if prev is not None and fork_at is None and nodes[prev]["parent"] is not None \
                    and lvl - nodes[prev]["level"] <= tt.CHOICE_WINDOW:
                parent = nodes[prev]["parent"]       # close in level: a choice between them
                fork_at = parent
                explain.append({"branch": bid, "move": mv, "text": f"{g.moves[mv]['name']} is an alternative to {g.moves[nodes[prev]['move']]['name']} (Lv {lvl} vs {nodes[prev]['level']}): a fork."})
            elif prev is not None:
                if fork_at is not None:   # after the fork, extend the option closest in power
                    opts = [k for k, n in nodes.items() if n["parent"] == fork_at]
                    parent = min(opts, key=lambda k: (abs(g.moves[nodes[k]["move"]]["power"] - pw), k))
                    while any(n["parent"] == parent for n in nodes.values()):
                        parent = next(k for k, n in nodes.items() if n["parent"] == parent)
                explain.append({"branch": bid, "move": mv, "text": f"{g.moves[mv]['name']} upgrades {g.moves[nodes[parent]['move']]['name']}: {why}, learned later (Lv {lvl})."})
            else:
                explain.append({"branch": bid, "move": mv, "text": f"{g.moves[mv]['name']} starts a {role} branch: {why}."})
            nid = node_id(mv)
            nodes[nid] = {"move": mv, "parent": parent, "level": lvl}
            prev = nid
        new_branches[bid] = {"name": g.moves[root_mv]["name"] + " line", "role": role, "nodes": nodes}
        mapping["branches"].append({"branch": bid, "root": node_id(root_mv), "skip": [], "eligible": [], "nodes": {}})
        slots -= 1
    return {"changes": {"branches": new_branches, "species": {sp: mapping}},
            "explanations": explain, "review": review,
            "summary": f"{len(new_branches)} new branch(es), {len(mapping['branches'])} in all; {len(review)} move(s) left for review."}

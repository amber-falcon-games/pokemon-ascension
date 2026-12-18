#!/usr/bin/env python3
"""Talent trees (F015, D027): generate, check and compile.

  talent_trees.py generate   writes data/ascension/talent_trees.json from upstream level-up learnsets
  talent_trees.py check      validates the JSON (owner edits welcome)
  talent_trees.py compile    writes src/data/ascension/talent_trees.h (ROM tables) from the JSON
  talent_trees.py roles      fills in each branch's missing "role" (F027), keeping hand edits
  talent_trees.py snapshot   records the trees as a new version in data/ascension/talent_history/ (F058)

Roles (F027, D039): every branch belongs to Assault, Defense or Tactics. Its nodes unlock with the
Pokémon's affinity in that role (the C side gates them by node level). A branch's role is the
majority role of its moves: damaging moves are Assault, unless they are on the Guard or Counter list
(Defense) or the Trap list (Tactics); status moves are Defense on the Guard/Counter lists, else Tactics.

Model: each species has up to 8 branches. A branch is a chain of nodes; a node unlocks at a level
and holds one move, or 2-4 moves to choose from (a branch point). A later node replaces the
earlier one. "global" chains (one per type and category) hold every move, for taught moves.
"""
import json, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
LEARNSETS = os.path.join(ROOT, "src/data/pokemon/level_up_learnsets/gen_9.h")
TEACHABLE = os.path.join(ROOT, "src/data/pokemon/teachable_learnsets.h")
EGG_MOVES = os.path.join(ROOT, "src/data/pokemon/egg_moves.h")
ABILITY_LEVELS = (25, 40)   # F027: the second and hidden ability become role nodes at these levels
# Ability role by keyword (D039-2); anything else is Assault. Hand-tune per species in the JSON.
ABILITY_DEFENCE = ("STURDY", "SHELL", "ARMOR", "THICK", "GUARD", "FILTER", "SOLID", "MULTISCALE",
                   "REGENERATOR", "INTIMIDATE", "BULLETPROOF", "FUR", "HEATPROOF", "LEVITATE", "IMMUNITY",
                   "INSOMNIA", "OWN_TEMPO", "OBLIVIOUS", "LIMBER", "WATER_VEIL", "VITAL_SPIRIT", "MAGMA_ARMOR",
                   "SAP_SIPPER", "STORM_DRAIN", "LIGHTNING_ROD", "VOLT_ABSORB", "WATER_ABSORB", "FLASH_FIRE",
                   "DRY_SKIN", "MOTOR_DRIVE", "UNAWARE", "CLEAR_BODY", "WHITE_SMOKE", "HYPER_CUTTER", "BIG_PECKS",
                   "KEEN_EYE", "SHIELD", "STAMINA", "WATER_BUBBLE", "FLUFFY", "ICE_SCALES", "PURIFYING_SALT",
                   "WELL_BAKED", "BATTLE_ARMOR", "SHELL_ARMOR", "MARVEL_SCALE", "RAIN_DISH", "ICE_BODY",
                   "SHED_SKIN", "HYDRATION", "NATURAL_CURE", "LEAF_GUARD", "OVERCOAT", "SUCTION_CUPS", "STICKY_HOLD")
ABILITY_TACTICS = ("DRIZZLE", "DROUGHT", "SAND_STREAM", "SNOW_WARNING", "PRANKSTER", "STATIC", "FLAME_BODY",
                   "POISON_POINT", "EFFECT_SPORE", "CUTE_CHARM", "SPEED_BOOST", "SWIFT_SWIM", "CHLOROPHYLL",
                   "SAND_RUSH", "SLUSH_RUSH", "UNBURDEN", "FRISK", "FOREWARN", "ANTICIPATION", "SHADOW_TAG",
                   "ARENA_TRAP", "MAGNET_PULL", "STENCH", "SYNCHRONIZE", "TRACE", "PICKPOCKET", "MAGICIAN",
                   "ROUGH_SKIN", "IRON_BARBS", "AFTERMATH", "POISON_TOUCH", "CURSED_BODY", "MUMMY", "GOOEY",
                   "TANGLING_HAIR", "COMPOUND_EYES", "NO_GUARD", "SERENE_GRACE", "PRESSURE", "MAGIC_BOUNCE",
                   "TELEPATHY", "HARVEST", "PICKUP", "RUN_AWAY", "INFILTRATOR", "QUICK_FEET", "SNIPER",
                   "SUPER_LUCK", "TINTED_LENS", "ELECTRIC_SURGE", "PSYCHIC_SURGE", "GRASSY_SURGE", "MISTY_SURGE",
                   "HEALER", "DAMP", "FRIEND_GUARD", "SWEET_VEIL", "FLOWER_VEIL", "AROMA_VEIL", "CORROSION", "MOODY")
ROLE_BRANCH_MOVES = 3        # F027: moves in a generated Defense or Tactics path
ROLE_BRANCH_MIN_LEVEL = 12   # its first move unlocks no earlier (early game stays as it was)
# Taught moves that make poor role paths (no tactical identity).
ROLE_SKIP = {"MOVE_ATTRACT", "MOVE_MIMIC", "MOVE_FRUSTRATION", "MOVE_RETURN", "MOVE_HIDDEN_POWER",
             "MOVE_SECRET_POWER", "MOVE_SNORE", "MOVE_SLEEP_TALK", "MOVE_CONFIDE", "MOVE_NATURAL_GIFT",
             "MOVE_REST", "MOVE_CAPTIVATE", "MOVE_ROUND", "MOVE_ECHOED_VOICE", "MOVE_SWAGGER",
             "MOVE_HELPING_HAND", "MOVE_ALLY_SWITCH", "MOVE_ENDEAVOR", "MOVE_FLING", "MOVE_SUBSTITUTE",
             "MOVE_UNAVAILABLE", "MOVE_NONE", "MOVE_CURSE", "MOVE_DOUBLE_TEAM", "MOVE_MINIMIZE"}
SPECIES_DIR = os.path.join(ROOT, "src/data/pokemon/species_info")
MOVES = os.path.join(ROOT, "src/data/moves_info.h")
ROLE_LISTS = os.path.join(ROOT, "src/data/ascension_move_roles.h")
ROLES = ["Assault", "Defense", "Tactics"]   # US spelling (owner, 2026-11-30); the older "Defence" is still read


def normalise_roles(data):
    """Accept the older spelling "Defence" in hand-edited JSON."""
    for tree in data.get("species", {}).values() if isinstance(data.get("species"), dict) else []:
        for item in tree.get("branches", []) + tree.get("abilities", []):
            if item.get("role") == "Defence":
                item["role"] = "Defense"
    return data


def role_enum(role):
    return "ASC_ROLE_" + ("DEFENCE" if role in ("Defense", "Defence") else role.upper())


JSON_OUT = os.path.join(ROOT, "data/ascension/talent_trees.json")
H_OUT = os.path.join(ROOT, "src/data/ascension/talent_trees.h")
HISTORY_DIR = os.path.join(ROOT, "data/ascension/talent_history")      # F058 (D109)
HISTORY_OUT = os.path.join(ROOT, "src/data/ascension/talent_history.h")
MAX_BRANCHES = 32      # F049 (D096-1): the battle list holds one move per branch, up to 32
DESIGN_BRANCHES = 16   # D096-1: hand-made trees aim for about 16, leaving room for taught moves
GENERATED_BRANCHES = 8 # the generator keeps its F015 size (generated trees are unchanged)
MAX_NODES = 6
MAX_TRACKED = 10   # F050: requirement moves per species with a saved "skipped" bit (ASC_MAX_TRACKED)
MAX_CHOICES = 4
CHOICE_WINDOW = 3   # moves of one chain unlocking within this many levels become a choice


def parse_learnsets():
    text = open(LEARNSETS).read()
    sets = {}
    for m in re.finditer(r"static const struct LevelUpMove (\w+)\[\] = \{(.*?)LEVEL_UP_END", text, re.S):
        sets[m.group(1)] = [(int(l), mv) for l, mv in re.findall(r"LEVEL_UP_MOVE\(\s*(\d+),\s*(MOVE_\w+)\)", m.group(2))]
    return sets


def parse_move_lists(path):
    text = open(path).read()
    return {m.group(1): re.findall(r"MOVE_\w+", m.group(2))
            for m in re.finditer(r"static const u16 (\w+)\[\] = \{(.*?)\};", text, re.S)}


def parse_species():
    species = {}
    for fn in sorted(os.listdir(SPECIES_DIR)):
        if not fn.endswith(".h"):
            continue
        text = open(os.path.join(SPECIES_DIR, fn)).read()
        blocks = re.split(r"\n    \[(SPECIES_\w+)\]\s*=", text)
        for i in range(1, len(blocks), 2):
            name, body = blocks[i], blocks[i + 1]
            ls = re.search(r"\.levelUpLearnset\s*=\s*(\w+)", body)
            tl = re.search(r"\.teachableLearnset\s*=\s*(\w+)", body)
            el = re.search(r"\.eggMoveLearnset\s*=\s*(\w+)", body)
            ab = re.search(r"\.abilities\s*=\s*\{([^}]*)\}", body)
            evo = re.search(r"\.evolutions\s*=\s*EVOLUTION\((.*?)\),\n", body, re.S)
            evos = []   # (target, level or None)
            if evo:
                for method, param, target in re.findall(r"\{\s*(EVO_\w+)\s*,\s*([^,]+?)\s*,\s*(SPECIES_\w+)", evo.group(1)):
                    lvl = int(param) if method == "EVO_LEVEL" and param.strip().isdigit() else None
                    evos.append((target, lvl))
            if ls:
                species[name] = {"learnset": ls.group(1), "evolves_to": evos,
                                 "teachable": tl.group(1) if tl else None, "egg": el.group(1) if el else None,
                                 "abilities": re.findall(r"ABILITY_\w+", ab.group(1)) if ab else []}
    return species



def _config_defines():
    """#define NAME value from the general and battle configs, for move-data conditions."""
    out = {}
    for rel in ("include/config/general.h", "include/config/battle.h"):
        for name, val in re.findall(r"^#define\s+(\w+)\s+([^/\n]+)", open(os.path.join(ROOT, rel)).read(), re.M):
            out[name] = val.strip()
    return out


def _config_value(expr, defs, depth=0):
    """An integer config expression such as GEN_9 + 1 or GEN_LATEST."""
    total = 0
    for sign, tok in re.findall(r"([+-]?)\s*(\w+)", expr):
        v = int(tok) if tok.isdigit() else _config_value(defs[tok], defs, depth + 1) if depth < 8 else 0
        total += -v if sign == "-" else v
    return total


_OPS = {">=": int.__ge__, "<=": int.__le__, ">": int.__gt__, "<": int.__lt__, "==": int.__eq__, "!=": int.__ne__}


def move_field(body, field, prefix, defs=None):
    """A move entry's field value: a plain constant, or a config choice (B_UPDATED_MOVE_TYPES >=
    GEN_6 ? TYPE_FAIRY : TYPE_NORMAL) evaluated against this build's config (D119, F068)."""
    m = re.search(r"\.%s\s*=\s*([^,;\n]+)" % field, body)
    if not m:
        return None
    v = m.group(1).strip()
    c = re.match(r"(\w+)\s*(>=|<=|==|!=|>|<)\s*([\w\s+-]+?)\s*\?\s*(%s\w+)\s*:\s*(%s\w+)$" % (prefix, prefix), v)
    if c:
        defs = defs if defs is not None else _config_defines()
        ok = _OPS[c.group(2)](_config_value(c.group(1), defs), _config_value(c.group(3), defs))
        return c.group(4) if ok else c.group(5)
    return v if re.fullmatch(r"%s\w+" % prefix, v) else None


def parse_moves():
    text = open(MOVES).read()
    moves, defs = {}, _config_defines()
    for m in re.finditer(r"\n    \[(MOVE_\w+)\] =\s*\{(.*?)\n {0,4}\},", text, re.S):
        body = m.group(2)
        t = move_field(body, "type", "TYPE_", defs)
        c = move_field(body, "category", "DAMAGE_CATEGORY_", defs)
        p = re.search(r"\.power\s*=\s*([^,\n]+)", body)
        power = 0
        if p:
            nums = re.findall(r"\d+", p.group(1).split("?")[1] if "?" in p.group(1) else p.group(1))
            power = int(nums[0]) if nums else 0
        if t and c:
            moves[m.group(1)] = {"type": t, "category": c, "power": power}
    return moves


def parse_role_lists():
    text = open(ROLE_LISTS).read()
    lists = {}
    for name, body in re.findall(r"static const u16 (sAsc\w+Moves)\[\] =\s*\{(.*?)\};", text, re.S):
        lists[name] = set(re.findall(r"MOVE_\w+", body)) - {"MOVE_NONE"}
    return lists


def move_role(move, moves, lists):
    status = moves[move]["category"] == "DAMAGE_CATEGORY_STATUS"
    if move in lists.get("sAscGuardMoves", ()) or move in lists.get("sAscCounterMoves", ()):
        return "Defense"
    if move in lists.get("sAscTrapMoves", ()):
        return "Tactics"
    return "Tactics" if status else "Assault"


def branch_role(branch, moves, lists):
    counts = {r: 0 for r in ROLES}
    for n in branch["nodes"]:
        for mv in n["moves"]:
            if mv in moves:
                counts[move_role(mv, moves, lists)] += 1
    return max(ROLES, key=lambda r: (counts[r], -ROLES.index(r)))


def fill_roles(data, moves, lists):
    added = 0
    for tree in data["species"].values():
        for b in tree["branches"]:
            if "role" not in b:
                b["role"] = branch_role(b, moves, lists)
                added += 1
    return added


def chain_key(move, moves):
    info = moves[move]
    cat = {"DAMAGE_CATEGORY_PHYSICAL": "PHYSICAL", "DAMAGE_CATEGORY_SPECIAL": "SPECIAL"}.get(info["category"], "STATUS")
    return info["type"][5:] + "_" + cat


def ability_role(ability):
    name = ability[len("ABILITY_"):]
    if name in ABILITY_DEFENCE or any(k in name for k in ("ARMOR", "SHELL", "SHIELD")):
        return "Defense"
    if name in ABILITY_TACTICS or name.endswith("_SURGE"):
        return "Tactics"
    return "Assault"


def ability_nodes(info):
    """F027 (D039-2): the species' second and hidden abilities as role nodes. A Pokémon starts with
    its first ability and only ever has the latest unlocked node's."""
    abil = info.get("abilities", []) + ["ABILITY_NONE"] * 3
    base, out = abil[0], []
    for ability, level in zip((abil[1], abil[2]), ABILITY_LEVELS):
        if ability not in ("ABILITY_NONE", base) and ability not in [a["ability"] for a in out]:
            out.append({"level": level, "role": ability_role(ability), "ability": ability})
    return out


def role_paths(root_info, learned_moves, moves, lists, typical, taught):
    """F027 (D039): Defense and Tactics paths for a line whose level-up moves lack them, from the
    moves its root species can be taught or inherit. [(level, move, role)]."""
    pool = [m for m in taught.get(root_info["teachable"], []) + taught.get(root_info["egg"], [])
            if m in moves and m not in ROLE_SKIP and m not in learned_moves]
    have = {move_role(m, moves, lists) for m in learned_moves if m in moves}
    out = []
    for role in ("Defense", "Tactics"):
        cands = sorted({m for m in pool if move_role(m, moves, lists) == role},
                       key=lambda m: (0 if m in lists.get("sAscTrapMoves", ()) or m in lists.get("sAscGuardMoves", ()) else 1,
                                      typical(m), m))
        if not cands or sum(1 for m in learned_moves if m in moves and move_role(m, moves, lists) == role) >= 2:
            continue
        picked = sorted(cands[:ROLE_BRANCH_MOVES], key=lambda m: (typical(m), m))
        last = ROLE_BRANCH_MIN_LEVEL - 1
        for m in picked:
            last = min(100, max(last + 1, typical(m), ROLE_BRANCH_MIN_LEVEL))
            out.append((last, m, role))
    return out


def build_branches(learned, moves, keep=(), forced=None):
    """learned: [(level, move)] for one species including its pre-evolutions (earliest level kept).
    keep: the pre-evolution's branch names, kept first and in the same slots (saved choices, TM
    jumps and joins are stored per slot, so evolving must not move a branch)."""
    first = {}
    for lvl, mv in learned:
        if mv in moves and mv != "MOVE_NONE":
            first[mv] = min(first.get(mv, 999), max(lvl, 1))
    forced = forced or {}
    groups = {}
    for mv, lvl in first.items():
        groups.setdefault(forced.get(mv) or chain_key(mv, moves), []).append((lvl, mv))
    branches = []
    for key, items in groups.items():
        items.sort(key=lambda x: (x[0], moves[x[1]]["power"]))
        nodes = []
        for lvl, mv in items:
            if nodes and lvl - nodes[-1]["level"] <= CHOICE_WINDOW and len(nodes[-1]["moves"]) < MAX_CHOICES:
                nodes[-1]["moves"].append(mv)
            else:
                nodes.append({"level": lvl, "moves": [mv]})
        nodes = nodes[-MAX_NODES:] if len(nodes) > MAX_NODES else nodes
        nodes[0]["level"] = min(nodes[0]["level"], items[0][0])
        damaging = not key.endswith("STATUS")
        score = (damaging, len(nodes), max(moves[m]["power"] for n in nodes for m in n["moves"]))
        if key.startswith("PATH_"):   # F027 role path: always kept, named and tagged by its role
            branches.append(((2, 0, 0), {"name": key[5:].title() + " Path", "role": key[5:].title(), "nodes": nodes}))
            continue
        branches.append((score, {"name": key.replace("_", " ").title(), "nodes": nodes}))
    branches.sort(key=lambda b: b[0], reverse=True)
    by_name = {b["name"]: b for _, b in branches}
    kept = [by_name[n] for n in keep if n in by_name]
    if len(kept) != len(keep):
        raise SystemExit(f"pre-evolution branches {list(keep)} missing from an evolution")
    rest = [(s, b) for s, b in branches if b["name"] not in keep]
    if kept:   # an evolution: the pre-evolution's slots, then its best new branches (status cap kept)
        room_status = max(0, 2 - sum(1 for b in kept if b["name"].endswith("Status")))
        new = [b for sc, b in rest if sc[0] == 2] + [b for sc, b in rest if sc[0] == 1] + [b for sc, b in rest if not sc[0]][:room_status]
        return kept + new[:GENERATED_BRANCHES - len(kept)]
    # role paths, at most 2 status branches, then the best damaging ones, up to GENERATED_BRANCHES
    paths = [b for s, b in rest if s[0] == 2]
    status = [b for s, b in rest if not s[0]][:2]
    damaging = [b for s, b in rest if s[0] == 1][:GENERATED_BRANCHES - len(status) - len(paths)]
    return damaging + status + paths


BRANCH_KEY_ORDER = ["name", "role", "evolves_from", "nodes"]   # one layout, so editor saves give clean diffs


def write_json(data, path):
    """Readable layout for hand edits: one line per branch and per global chain."""
    out = ['{', f' "version": {data["version"]},', f' "note": {json.dumps(data["note"])},', ' "global": {']
    g = list(data["global"].items())
    for i, (k, v) in enumerate(g):
        out.append(f'  {json.dumps(k)}: {json.dumps(v)}' + (',' if i < len(g) - 1 else ''))
    out += [' },', ' "species": {']
    sp = list(data["species"].items())
    for i, (k, tree) in enumerate(sp):
        out.append(f'  {json.dumps(k)}: {{"branches": [')
        br = tree["branches"]
        for j, b in enumerate(br):
            b = {k: b[k] for k in sorted(b, key=lambda k: (BRANCH_KEY_ORDER.index(k) if k in BRANCH_KEY_ORDER else 99, k))}
            out.append('   ' + json.dumps(b, separators=(", ", ": ")) + (',' if j < len(br) - 1 else ''))
        if "abilities" in tree:
            out.append('  ], "abilities": ' + json.dumps(tree["abilities"], separators=(", ", ": ")) + '}' + (',' if i < len(sp) - 1 else ''))
        else:
            out.append('  ]}' + (',' if i < len(sp) - 1 else ''))
    out += [' }', '}']
    with open(path, "w") as f:
        f.write("\n".join(out) + "\n")


def generate():
    sets, species, moves = parse_learnsets(), parse_species(), parse_moves()
    pre = {}   # species -> (pre-evolution, evolution level or None)
    for sp, info in species.items():
        for evo, lvl in info["evolves_to"]:
            pre.setdefault(evo, (sp, lvl))
    lines = {}
    def depth(sp):
        d, cur, seen = 0, sp, set()
        while cur in pre and cur not in seen:
            seen.add(cur); cur = pre[cur][0]; d += 1
        return d
    # Typical level of each move: the median level at which species learn it naturally (level 2+).
    learned_at = {}
    for entries in sets.values():
        for lvl, mv in entries:
            if lvl > 1:
                learned_at.setdefault(mv, []).append(lvl)
    def typical(mv):
        lv = sorted(learned_at.get(mv, []))
        if lv:
            return lv[len(lv) // 2]
        return max(1, min(100, moves[mv]["power"] // 2))   # never learned by level: guess from power
    taught = parse_move_lists(TEACHABLE)
    taught.update(parse_move_lists(EGG_MOVES))
    lists = parse_role_lists()
    for sp in sorted(species, key=depth):   # pre-evolutions first, so evolutions can keep their slots
        info = species[sp]
        chain, cur, seen = [], sp, set()
        while cur and cur not in seen and cur in species:
            seen.add(cur); chain.append(cur); cur = pre.get(cur, (None, None))[0]
        chain.reverse()   # root first
        learned, known = [], set()
        for idx, member in enumerate(chain):
            evo_level = pre.get(member, (None, None))[1] if idx > 0 else None
            for lvl, mv in sets.get(species[member]["learnset"], []):
                # An evolved stage's level-0/1 moves are its relearn list: new ones unlock when it
                # evolves (at the evolution level, where there is one), not from level 1.
                if idx > 0 and lvl <= 1 and mv not in known:
                    lvl = evo_level or 1
                learned.append((lvl, mv))
            known |= {mv for _, mv in sets.get(species[member]["learnset"], [])}
        if learned:
            # F027: the line's role paths come from its root species, so every stage has the same ones.
            root_learned = {mv for _, mv in sets.get(species[chain[0]]["learnset"], [])}
            paths = role_paths(species[chain[0]], root_learned, moves, lists, typical, taught)
            forced = {mv: "PATH_" + role.upper() for _, mv, role in paths}
            learned += [(lvl, mv) for lvl, mv, _ in paths]
            parent = pre.get(sp, (None, None))[0]
            keep = [b["name"] for b in lines[parent]["branches"]] if parent in lines else []
            lines[sp] = {"branches": build_branches(learned, moves, keep, forced)}
            ab = ability_nodes(info)
            if ab:
                lines[sp]["abilities"] = ab
    glob = {}
    for mv, info in moves.items():
        if mv == "MOVE_NONE" or (info["power"] == 0 and info["category"] != "DAMAGE_CATEGORY_STATUS"):
            continue
        glob.setdefault(chain_key(mv, moves), []).append([mv, typical(mv)])
    for key in glob:
        glob[key].sort(key=lambda e: (e[1], moves[e[0]]["power"], e[0]))   # by typical level
    fill_roles({"species": lines}, moves, parse_role_lists())
    data = {"version": 1,
            "note": "Talent trees (F015, D027). Generated by tools/ascension/talent_trees.py generate; edit freely, then run check.",
            "global": dict(sorted(glob.items())), "species": dict(sorted(lines.items()))}
    os.makedirs(os.path.dirname(JSON_OUT), exist_ok=True)
    write_json(data, JSON_OUT)
    print(f"wrote {JSON_OUT}: {len(lines)} species, {len(glob)} global chains")


MAX_RULE_PREREQS = 4


def check_node_rules(n, moves):
    """F048 (D097): editor node rules. "follows": the node continues the branch's fork (aligned
    options). "rules": [{"option": i or absent, "role", "points", "moves": [...], "match": all|any}]."""
    errors = []
    if "follows" in n and not isinstance(n["follows"], bool):
        errors.append("follows must be true or false")
    for r in n.get("rules", []):
        if "option" in r and not (isinstance(r["option"], int) and 0 <= r["option"] < len(n["moves"])):
            errors.append(f"rule option {r.get('option')} is not one of the node's options")
        if ("role" in r) != ("points" in r):
            errors.append("a rule's role and points go together")
        if "role" in r and (r["role"] not in ROLES or not isinstance(r["points"], int) or not 0 <= r["points"] <= 255):
            errors.append(f"rule role {r.get('role')} / points {r.get('points')} (roles {ROLES}, points 0-255)")
        mv = r.get("moves", [])
        if len(mv) > MAX_RULE_PREREQS:
            errors.append(f"a rule has {len(mv)} prerequisite moves (max {MAX_RULE_PREREQS})")
        for m in mv:
            if m not in moves:
                errors.append(f"unknown prerequisite move {m}")
        if r.get("match", "all") not in ("all", "any"):
            errors.append("rule match must be all or any")
    return errors


def node_rules_c(branch_index, node_index, n):
    """C initialisers for one node's rules (struct TalentNodeRule)."""
    out = []
    if n.get("follows"):
        out.append("{%d, %d, TALENT_RULE_ALL_OPTIONS, TALENT_RULE_FOLLOWS, 0, 0, {MOVE_NONE}}" % (branch_index, node_index))
    for r in n.get("rules", []):
        flags = []
        if r.get("match") == "any":
            flags.append("TALENT_RULE_ANY")
        if "points" in r:
            flags.append("TALENT_RULE_POINTS")
        prereqs = r.get("moves", []) or ["MOVE_NONE"]
        out.append("{%d, %d, %s, %s, %s, %d, {%s}}" % (
            branch_index, node_index, r["option"] if "option" in r else "TALENT_RULE_ALL_OPTIONS",
            " | ".join(flags) or "0", role_enum(r["role"]) if "role" in r else "0", r.get("points", 0), ", ".join(prereqs)))
    return out


def check(path=JSON_OUT):
    moves = parse_moves()
    data = normalise_roles(json.load(open(path)))
    errors = []
    for sp, tree in data["species"].items():
        br = tree["branches"]
        if len(br) > MAX_BRANCHES:
            errors.append(f"{sp}: {len(br)} branches (max {MAX_BRANCHES})")
        for b in br:
            last = 0
            if b.get("role") not in ROLES:
                errors.append(f"{sp} {b['name']}: role must be one of {ROLES} (run: talent_trees.py roles)")
            if len(b["nodes"]) > MAX_NODES:
                errors.append(f"{sp} {b['name']}: {len(b['nodes'])} nodes (max {MAX_NODES})")
            for n in b["nodes"]:
                if n["level"] == TALENT_LEVEL_EGG:   # F065: an Egg only node is its own one-node branch
                    if len(b["nodes"]) != 1 or len(n["moves"]) != 1:
                        errors.append(f"{sp} {b['name']}: an Egg only node must be a branch of its own")
                elif not 1 <= n["level"] <= 100 or n["level"] < last:
                    errors.append(f"{sp} {b['name']}: level {n['level']} out of order")
                last = n["level"]
                if "affinity" in n and not (isinstance(n["affinity"], int) and 0 <= n["affinity"] <= 255):
                    errors.append(f"{sp} {b['name']}: a node's own affinity gate must be 0-255")
                if not 1 <= len(n["moves"]) <= MAX_CHOICES:
                    errors.append(f"{sp} {b['name']}: a node needs 1-{MAX_CHOICES} moves")
                for mv in n["moves"]:
                    if mv not in moves:
                        errors.append(f"{sp} {b['name']}: unknown move {mv}")
                errors += [f"{sp} {b['name']}: {e}" for e in check_node_rules(n, moves)]
        for a in tree.get("abilities", []):
            if a.get("role") not in ROLES or not 1 <= a.get("level", 0) <= 100 or not a.get("ability", "").startswith("ABILITY_"):
                errors.append(f"{sp}: bad ability node {a}")
            if a.get("from") is not None and not str(a["from"]).startswith("ABILITY_"):   # F066
                errors.append(f"{sp}: ability node {a['ability']} grows from {a['from']}, not an ability")
        # F050 (D098): requirement moves are tracked for "learned vs skipped" in 10 saved bits.
        tracked = list(dict.fromkeys(m for b in br for n in b["nodes"] for r in n.get("rules", []) for m in r.get("moves", [])))
        if len(tracked) > MAX_TRACKED:
            errors.append(f"{sp}: its requirements name {len(tracked)} different moves (max {MAX_TRACKED})")
    # Evolving keeps branch slots: an evolution's tree starts with its pre-evolution's branches
    # (or, with "evolves_from", a new line that takes over that slot on evolving, F042).
    for sp, info in parse_species().items():
        for evo, _ in info["evolves_to"]:
            if sp in data["species"] and evo in data["species"]:
                a = [b["name"] for b in data["species"][sp]["branches"]]
                # F042: an evolution's branch may take over a slot from another line ("evolves_from").
                # F044: with several pre-evolutions (Solarush), a map from pre-evolution to that line.
                def slot_name(x, pre=sp):
                    ef = x.get("evolves_from")
                    if isinstance(ef, dict):
                        return ef.get(pre, x["name"])
                    return ef if ef is not None else x["name"]
                b = [slot_name(x) for x in data["species"][evo]["branches"]]
                if b[:len(a)] != a:
                    errors.append(f"{evo}: branches must start with {sp}'s, in order ({a})")
    for key, chain in data["global"].items():
        last = 0
        if len(chain) > 127:
            errors.append(f"global {key}: {len(chain)} moves (max 127)")
        for mv, lvl in chain:
            if mv not in moves:
                errors.append(f"global {key}: unknown move {mv}")
            if not 1 <= lvl <= 100 or lvl < last:
                errors.append(f"global {key}: {mv} level {lvl} out of order")
            last = lvl
    if len(data["global"]) > 62:
        errors.append(f"{len(data['global'])} global chains (max 62)")
    for sp, mvs in data.get("egg_moves", {}).items():   # F065 (D115-3)
        if not sp.startswith("SPECIES_"):
            errors.append(f"egg moves: {sp} is not a species")
        for mv in mvs:
            if mv not in moves:
                errors.append(f"{sp} egg moves: unknown move {mv}")
    for e in errors[:50]:
        print("error:", e)
    print(f"{'FAIL' if errors else 'ok'}: {len(data['species'])} species, {len(errors)} error(s)")
    return not errors


TALENT_LEVEL_EGG = 255   # F065 (D115-3): an Egg only node (include/ascension_moves.h)


def ability_node_c(a):
    """C initialiser for one ability node (struct TalentAbilityNode); F066 (D116): "from"."""
    return "{%s, %d, %s, %s}" % (a["ability"], a["level"], role_enum(a["role"]), a.get("from") or "ABILITY_NONE")


def compile_header(path=JSON_OUT, out=H_OUT):
    """ROM tables: per species, its branches; per branch, its nodes (level, up to 4 moves)."""
    data = normalise_roles(json.load(open(path)))
    lines = ["// Generated by tools/ascension/talent_trees.py compile from data/ascension/talent_trees.json.",
             "// Do not edit: edit the JSON and rebuild (F015, D027).", ""]
    tables = []
    for sp, tree in data["species"].items():
        sym = "sTalent_" + sp[len("SPECIES_"):]
        for bi, b in enumerate(tree["branches"]):
            nodes = ", ".join("{%d, %d, {%s}}" % (n["level"], len(n["moves"]), ", ".join(n["moves"])) for n in b["nodes"])
            lines.append("static const struct TalentNode %s_%d[] = {%s};" % (sym, bi, nodes))
        branches = ", ".join("{%d, %s_%d, %s}" % (len(b["nodes"]), sym, bi, role_enum(b.get("role", "Assault")))
                             for bi, b in enumerate(tree["branches"]))
        lines.append("static const struct TalentBranch %s[] = {%s};" % (sym, branches))
        ab = tree.get("abilities", [])
        if ab:
            lines.append("static const struct TalentAbilityNode %sAbilities[] = {%s};" % (sym, ", ".join(
                ability_node_c(a) for a in ab)))
        rules = [r for bi, b in enumerate(tree["branches"]) for ni, n in enumerate(b["nodes"]) for r in node_rules_c(bi, ni, n)]
        if rules:   # F048 (D097): editor node rules
            lines.append("static const struct TalentNodeRule %sRules[] = {%s};" % (sym, ", ".join(rules)))
            tables.append("    [%s] = {%d, %s, %d, %s, %d, %sRules}," % (sp, len(tree["branches"]), sym, len(ab), sym + "Abilities" if ab else "NULL", len(rules), sym))
        else:
            tables.append("    [%s] = {%d, %s, %d, %s}," % (sp, len(tree["branches"]), sym, len(ab), sym + "Abilities" if ab else "NULL"))
    lines += ["", "const struct TalentTree gTalentTrees[NUM_SPECIES] =", "{"] + tables + ["};", ""]
    # F065 (D115-3): egg-move lists the talent editor changed (others keep their upstream list).
    eggs = data.get("egg_moves", {})
    for sp, mvs in eggs.items():
        lines.append("static const u16 sAscEgg_%s[] = {%s};" % (sp[len("SPECIES_"):], ", ".join(list(mvs) + ["MOVE_UNAVAILABLE"])))
    lines += ["const u16 *const gAscEggMoves[NUM_SPECIES] =", "{", "    [SPECIES_NONE] = NULL,"]
    lines += ["    [%s] = sAscEgg_%s," % (sp, sp[len("SPECIES_"):]) for sp in eggs]
    lines += ["};", ""]
    # F042 (D085-1): nodes with their own gate ("affinity": role affinity needed, no mastery pips).
    overrides = ["    {%s, %d, %d, %d}," % (sp, bi, ni, n["affinity"])
                 for sp, tree in data["species"].items() for bi, b in enumerate(tree["branches"])
                 for ni, n in enumerate(b["nodes"]) if "affinity" in n]
    lines += ["const struct TalentGateOverride gTalentGateOverrides[] =", "{"] + overrides + ["    {SPECIES_NONE, 0, 0, 0},", "};",
              "const u8 gTalentGateOverrideCount = %d;" % len(overrides), ""]
    for key, chain in data["global"].items():
        lines.append("static const struct TalentGlobalMove sTalentGlobal_%s[] = {%s, {MOVE_NONE, 0}};" % (key, ", ".join("{%s, %d}" % (m, l) for m, l in chain)))
    lines += ["", "const struct TalentGlobalMove *const gTalentGlobalChains[] =", "{"]
    lines += ["    sTalentGlobal_%s," % key for key in data["global"]]
    lines += ["    NULL,", "};", ""]
    os.makedirs(os.path.dirname(out), exist_ok=True)
    text = "\n".join(lines)
    if not os.path.exists(out) or open(out).read() != text:
        open(out, "w").write(text)
    print(f"wrote {out}: {len(tables)} species, {len(data['global'])} global chains")


# ---- F058 (D109): tree versions, so a save made with older trees can be remapped on load ----
# Every change to the trees that reaches main is recorded as a numbered snapshot in
# data/ascension/talent_history/NNNN.json: the first holds every species, later ones only the
# species whose tree changed (and those removed). A save is stamped with the tree version it was
# made with; for each species whose tree differs from that version, the ROM keeps the older tree
# (talent_history.h) so the game can see where the Pokémon was and carry it over.

def tree_semantics(tree):
    """What the ROM sees of one species' tree: branch roles and nodes (level, moves, own gate,
    fork continuation, rules) and ability nodes. Names and editor-only keys are left out."""
    def node(n):
        out = {"level": n["level"], "moves": list(n["moves"])}
        for k in ("affinity", "follows", "rules"):
            if k in n:
                out[k] = n[k]
        return out
    out = {"branches": [{"role": "Defense" if b.get("role") in ("Defense", "Defence") else b.get("role", "Assault"),
                         "nodes": [node(n) for n in b["nodes"]]} for b in tree["branches"]]}
    if tree.get("abilities"):
        out["abilities"] = tree["abilities"]
    return out


def load_history(directory=HISTORY_DIR):
    """[(version, label, {species: tree})] with each version's full set of trees, oldest first."""
    if not os.path.isdir(directory):
        return []
    files = sorted(f for f in os.listdir(directory) if re.fullmatch(r"\d{4}\.json", f))
    versions, trees = [], {}
    for i, f in enumerate(files):
        snap = json.load(open(os.path.join(directory, f)))
        if snap["version"] != i + 1:
            raise SystemExit(f"{f}: version {snap['version']}, expected {i + 1} (versions are numbered from 1 in order)")
        trees = dict(trees)
        for sp in snap.get("removed", []):
            trees.pop(sp, None)
        trees.update(snap["species"])
        versions.append((snap["version"], snap.get("label", ""), trees))
    return versions


def current_semantics(path=JSON_OUT):
    data = normalise_roles(json.load(open(path)))
    return {sp: tree_semantics(t) for sp, t in data["species"].items()}


def tree_version(history, current):
    """The version a save made with `current` is stamped with: the latest snapshot when the trees
    match it, otherwise the next (unrecorded) one."""
    if history and history[-1][2] == current:
        return history[-1][0]
    return (history[-1][0] if history else 0) + 1


def snapshot(label="", path=JSON_OUT, directory=HISTORY_DIR):
    history = load_history(directory)
    current = current_semantics(path)
    last = history[-1][2] if history else {}
    if history and last == current:
        print(f"unchanged: the trees are version {history[-1][0]}")
        return history[-1][0]
    version = (history[-1][0] if history else 0) + 1
    changed = {sp: t for sp, t in current.items() if last.get(sp) != t}
    removed = sorted(sp for sp in last if sp not in current)
    os.makedirs(directory, exist_ok=True)
    lines = ["{", f' "version": {version},', f' "label": {json.dumps(label)},', f' "removed": {json.dumps(removed)},', ' "species": {']
    items = sorted(changed.items())
    for i, (sp, t) in enumerate(items):
        lines.append(f"  {json.dumps(sp)}: {json.dumps(t, separators=(',', ':'), sort_keys=True)}" + ("," if i < len(items) - 1 else ""))
    lines += [" }", "}"]
    out = os.path.join(directory, "%04d.json" % version)
    with open(out, "w") as f:
        f.write("\n".join(lines) + "\n")
    print(f"wrote {out}: version {version}, {len(changed)} species changed, {len(removed)} removed")
    return version


def compile_history(path=JSON_OUT, out=HISTORY_OUT, directory=HISTORY_DIR):
    """ROM tables: the tree version, and each older tree a save might hold (per species, the run of
    versions it was used in) where it differs from today's."""
    history = load_history(directory)
    current = current_semantics(path)
    version = tree_version(history, current)
    runs = []   # (species, first, last, tree)
    for sp, now in current.items():
        for v, _, trees in history:
            old = trees.get(sp)
            if old is None or old == now:
                continue
            if runs and runs[-1][0] == sp and runs[-1][2] == v - 1 and runs[-1][3] == old:
                runs[-1] = (sp, runs[-1][1], v, old)
            else:
                runs.append((sp, v, v, old))
    lines = ["// Generated by tools/ascension/talent_trees.py compile from data/ascension/talent_history/.",
             "// Do not edit (F058, D109): record a tree change with talent_trees.py snapshot.", "",
             "#define ASC_TALENT_TREE_VERSION %d" % version, ""]
    entries = []
    for i, (sp, first, last, tree) in enumerate(runs):
        sym = "sTalentHist%d" % i
        for bi, b in enumerate(tree["branches"]):
            nodes = ", ".join("{%d, %d, {%s}}" % (n["level"], len(n["moves"]), ", ".join(n["moves"])) for n in b["nodes"])
            lines.append("static const struct TalentNode %s_%d[] = {%s};" % (sym, bi, nodes))
        branches = ", ".join("{%d, %s_%d, %s}" % (len(b["nodes"]), sym, bi, role_enum(b["role"])) for bi, b in enumerate(tree["branches"]))
        lines.append("static const struct TalentBranch %sBranches[] = {%s};" % (sym, branches))
        ab = tree.get("abilities", [])
        if ab:
            lines.append("static const struct TalentAbilityNode %sAbilities[] = {%s};" % (sym, ", ".join(
                ability_node_c(a) for a in ab)))
        rules = [r for bi, b in enumerate(tree["branches"]) for ni, n in enumerate(b["nodes"]) for r in node_rules_c(bi, ni, n)]
        if rules:
            lines.append("static const struct TalentNodeRule %sRules[] = {%s};" % (sym, ", ".join(rules)))
        lines.append("static const struct TalentTree %s = {%d, %sBranches, %d, %s, %d, %s};" % (
            sym, len(tree["branches"]), sym, len(ab), sym + "Abilities" if ab else "NULL", len(rules), sym + "Rules" if rules else "NULL"))
        entries.append("    {%s, %d, %d, &%s}," % (sp, first, last, sym))
    lines += ["", "const struct TalentTreeHistory gTalentTreeHistory[] =", "{"] + entries + ["    {SPECIES_NONE, 0, 0, NULL},", "};",
              "const u16 gTalentTreeHistoryCount = %d;" % len(entries), ""]
    text = "\n".join(lines)
    if not os.path.exists(out) or open(out).read() != text:
        open(out, "w").write(text)
    print(f"wrote {out}: tree version {version}, {len(entries)} older tree(s)")
    return version


if __name__ == "__main__":
    cmd = sys.argv[1] if len(sys.argv) > 1 else "check"
    if cmd == "generate":
        generate()
    elif cmd == "compile":
        compile_header(*(sys.argv[2:4]))
        if len(sys.argv) <= 2:   # F058: the repository's trees (a draft compile has no history)
            compile_history()
    elif cmd == "snapshot":
        snapshot(sys.argv[2] if len(sys.argv) > 2 else "")
    elif cmd == "roles":
        data = normalise_roles(json.load(open(JSON_OUT)))
        n = fill_roles(data, parse_moves(), parse_role_lists())
        write_json(data, JSON_OUT)
        print(f"filled {n} branch role(s) in {JSON_OUT}")
    elif cmd == "check":
        sys.exit(0 if check(sys.argv[2] if len(sys.argv) > 2 else JSON_OUT) else 1)
    else:
        sys.exit("usage: talent_trees.py generate|roles|check [file]|compile [json] [header]|snapshot [label]")

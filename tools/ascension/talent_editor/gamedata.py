"""Game data for the talent editor (F048): species, forms, families, learnsets, moves, abilities.

Everything is read from the repo's own sources (no ROM needed), reusing the talent-tree tool's
parsers where they exist. Loading takes about a second; the server caches one instance.
"""
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import talent_trees as tt  # noqa: E402

ROOT = tt.ROOT
FORM_TABLES = os.path.join(ROOT, "src/data/pokemon/form_species_tables.h")
GFX = os.path.join(ROOT, "src/data/graphics/pokemon.h")
ABILITIES = os.path.join(ROOT, "src/data/abilities.h")
TMS_HMS = os.path.join(ROOT, "include/constants/tms_hms.h")
TRAINER_MOVES = {"MOVE_NONE", "MOVE_UNAVAILABLE"}


def _str_value(body, field):
    m = re.search(r"\.%s\s*=\s*(?:COMPOUND_STRING|_)\((.*?)\)\s*,\n" % field, body, re.S)
    if not m:
        return ""
    return "".join(re.findall(r'"((?:[^"\\]|\\.)*)"', m.group(1))).replace("\\n", " ").replace("\\'", "'")


def _int_value(body, field, default=0):
    m = re.search(r"\.%s\s*=\s*([^,\n]+)" % field, body)
    if not m:
        return default
    v = m.group(1)
    if "?" in v:   # B_UPDATED_MOVE_DATA >= GEN_6 ? 90 : 95 -> the updated value
        v = v.split("?")[1].split(":")[0]
    nums = re.findall(r"-?\d+", v)
    return int(nums[0]) if nums else default


STAT_FIELDS = (("attack", "Atk"), ("defense", "Def"), ("spAtk", "Sp. Atk"), ("spDef", "Sp. Def"),
               ("speed", "Spe"), ("accuracy", "Acc"), ("evasion", "Eva"))


def _effect_label(name):
    return name.replace("MOVE_EFFECT_", "").replace("_", " ").title().replace("Stat Minus", "Lowers a stat").replace("Stat Plus", "Raises a stat")


def _config_int(name, default):
    try:
        m = re.search(r"#define\s+%s\s+(\d+)" % name, open(os.path.join(tt.ROOT, "include/config/ascension.h")).read())
        return int(m.group(1)) if m else default
    except OSError:
        return default


COST_DIVISOR = _config_int("ASCENSION_MOVE_COST_DIVISOR", 3)
STATUS_COST = _config_int("ASCENSION_STATUS_COST_PERCENT", 10)


def energy_cost(mv):
    """Percent of max energy, as BattleLab_EnergyCost in src/battle_lab.c (healing, Protect,
    Endure and Mat Block are free; status moves a flat percent; others power / divisor)."""
    if mv["healing"] or mv["effect"] in ("EFFECT_PROTECT", "EFFECT_ENDURE", "EFFECT_MAT_BLOCK"):
        return 0
    pct = STATUS_COST if mv["category"] == "Status" else mv["power"] // COST_DIVISOR
    return pct or 3   # variable-power moves: a light cost


def parse_moves_full():
    text = open(tt.MOVES).read()
    moves = {}
    for m in re.finditer(r"\n    \[(MOVE_\w+)\] =\s*\{(.*?)\n    \},", text, re.S):
        body = m.group(2)
        t = re.search(r"\.type\s*=\s*(TYPE_\w+)", body)
        c = re.search(r"\.category\s*=\s*(DAMAGE_CATEGORY_\w+)", body)
        e = re.search(r"\.effect\s*=\s*(EFFECT_\w+)", body)
        if not (t and c):
            continue
        effects = re.findall(r"\.moveEffect\s*=\s*(MOVE_EFFECT_\w+)", body)
        extra = []   # side effects with their chance, as shown in the inspector
        for blk in re.findall(r"\{([^{}]*\.moveEffect\s*=[^{}]*)\}", body):
            me = re.search(r"\.moveEffect\s*=\s*((?:MOVE_EFFECT|STAT_CHANGE_EFFECT)_\w+)", blk)
            if not me:   # a moveEffect written as an expression (config-dependent): skipped
                continue
            me = me.group(1)
            label = _effect_label(me)
            if me in ("MOVE_EFFECT_STAT_MINUS", "MOVE_EFFECT_STAT_PLUS") or me.startswith("STAT_CHANGE_EFFECT_"):
                sign = "-" if "MINUS" in me else "+"
                stats = [f"{nm} {sign}{_int_value(blk, f)}" for f, nm in STAT_FIELDS if _int_value(blk, f)]
                label = ", ".join(stats) or label
            on_user = me.startswith("STAT_CHANGE_EFFECT_") and "TARGET_USER" in body
            extra.append({"effect": label, "chance": _int_value(blk + ",", "chance"),
                          "self": on_user or bool(re.search(r"\.self\s*=\s*TRUE", blk))})
        nv = re.search(r"\.nonVolatileStatus\s*=\s*(MOVE_EFFECT_\w+)", body)
        if nv:
            extra.append({"effect": _effect_label(nv.group(1)), "chance": 0, "self": False})
        moves[m.group(1)] = {
            "name": _str_value(body, "name") or m.group(1)[5:].replace("_", " ").title(),
            "description": _str_value(body, "description"),
            "type": t.group(1)[5:].title(),
            "category": {"DAMAGE_CATEGORY_PHYSICAL": "Physical", "DAMAGE_CATEGORY_SPECIAL": "Special"}.get(c.group(1), "Status"),
            "power": _int_value(body, "power"),
            "accuracy": _int_value(body, "accuracy"),
            "priority": _int_value(body, "priority"),
            "effect": e.group(1) if e else "EFFECT_HIT",
            "secondary": effects,
            "target": (re.search(r"\.target\s*=\s*(\w+)", body) or [None, ""])[1],
            "pp": _int_value(body, "pp"),
            "effects": extra,
            "healing": bool(re.search(r"\.healingMove\s*=\s*TRUE", body)),
        }
        mv = moves[m.group(1)]
        mv["energy"] = energy_cost(mv)
    return moves


def parse_abilities():
    text = open(ABILITIES).read()
    out = {}
    for m in re.finditer(r"\n    \[(ABILITY_\w+)\] =\s*\{(.*?)\n    \},", text, re.S):
        out[m.group(1)] = {"name": _str_value(m.group(2), "name") or m.group(1)[8:].title(),
                           "description": _str_value(m.group(2), "description")}
    return out


def parse_tm_hm():
    text = open(TMS_HMS).read()
    def block(name):
        m = re.search(r"#define %s\(F\)(.*?)\n\n" % name, text + "\n\n", re.S)
        return ["MOVE_" + x for x in re.findall(r"F\((\w+)\)", m.group(1))] if m else []
    return block("FOREACH_TM"), block("FOREACH_HM")


def parse_form_tables():
    text = open(FORM_TABLES).read()
    return [re.findall(r"SPECIES_\w+", body) for body in
            re.findall(r"static const u16 s\w+FormSpeciesIdTable\[\] = \{(.*?)\};", text, re.S)]


def parse_gfx():
    text = open(GFX).read()
    out = {}
    for sym, path in re.findall(r"(gMon(?:Icon|FrontPic)_\w+)\[\]\s*=\s*INC\w+\(\"([^\"]+)\"", text):
        if sym not in out or "_gba" in out[sym]:   # updated (non-GBA-style) art, as the game is configured
            out[sym] = path
    return out


def parse_species_full():
    """species -> details (name, types, stats, flags, graphics, learnset symbols, evolutions)."""
    gfx = parse_gfx()
    out = {}
    for fn in sorted(os.listdir(tt.SPECIES_DIR)):
        if not fn.endswith(".h"):
            continue
        text = open(os.path.join(tt.SPECIES_DIR, fn)).read()
        blocks = re.split(r"\n    \[(SPECIES_\w+)\]\s*=", text)
        for i in range(1, len(blocks), 2):
            name, body = blocks[i], blocks[i + 1].split("\n    },")[0]
            if name in out:
                continue
            types = re.search(r"\.types\s*=\s*MON_TYPES\(([^)]*)\)", body)
            stats = {k: _int_value(body, "base" + k) for k in ("HP", "Attack", "Defense", "Speed", "SpAttack", "SpDefense")}
            icon = re.search(r"\.iconSprite\s*=\s*(gMonIcon_\w+)", body)
            front = re.search(r"\.frontPic\s*=\s*(gMonFrontPic_\w+)", body)
            dex = re.search(r"\.natDexNum\s*=\s*(\w+)", body)
            ipal = re.search(r"\.iconPalIndex\s*=\s*([^,\n]+)", body)
            ipal = (ipal.group(1).split(":")[-1] if ipal else "0").strip()   # GBA-style icons off: the value after ':'
            ipal = int(ipal) if ipal.isdigit() else 0
            out[name] = {
                "display": _str_value(body, "speciesName") or name[8:].title(),
                "types": [t[5:].title() for t in re.findall(r"TYPE_\w+", types.group(1))] if types else [],
                "stats": stats,
                "mega": ".isMegaEvolution = TRUE" in body,
                "gmax": ".isGigantamax = TRUE" in body,
                "totem": ".isTotem = TRUE" in body,
                "icon": gfx.get(icon.group(1)) if icon else None,
                "front": gfx.get(front.group(1)) if front else None,
                "dex": dex.group(1) if dex else "",
                "icon_pal": ipal,
            }
    return out


def form_label(sp, base_display):
    """SPECIES_RAICHU_ALOLA -> 'Alolan Raichu'; SPECIES_CHARIZARD_MEGA_X -> 'Mega Charizard X'."""
    words = sp[8:].split("_")
    regional = {"ALOLA": "Alolan", "GALAR": "Galarian", "HISUI": "Hisuian", "PALDEA": "Paldean"}
    if "MEGA" in words:
        i = words.index("MEGA")
        suffix = " ".join(words[i + 1:])
        return ("Mega " + base_display + (" " + suffix if suffix else "")).strip()
    for k, v in regional.items():
        if k in words:
            return v + " " + base_display
    if "GMAX" in words:
        return "Gigantamax " + base_display
    return base_display + (" (" + " ".join(w.title() for w in words[1:]) + ")" if len(words) > 1 and base_display.upper().replace(" ", "_").replace("-", "_").replace(".", "") == words[0] else "")


class GameData:
    def __init__(self):
        self.moves = parse_moves_full()
        self.abilities = parse_abilities()
        self.tms, self.hms = parse_tm_hm()
        self.tm_set, self.hm_set = set(self.tms), set(self.hms)
        self.learnsets = tt.parse_learnsets()
        self.species_core = tt.parse_species()          # learnset symbols, evolutions, abilities
        self.species_info = parse_species_full()
        taught = tt.parse_move_lists(tt.TEACHABLE)
        eggs = tt.parse_move_lists(tt.EGG_MOVES)
        self.egg_upstream = {}   # F065 (D115-3): root species -> its upstream egg-move list
        self.role_lists = tt.parse_role_lists()
        self.trees = tt.normalise_roles(json.load(open(tt.JSON_OUT)))["species"]
        self.species = sorted(sp for sp in self.species_core if sp in self.trees)
        sset = set(self.species)
        # Families: evolutions and form tables joined into connected groups.
        parent, self.pre, self.pres = {}, {}, {}
        for sp, info in self.species_core.items():
            for evo, lvl in info["evolves_to"]:
                if evo in self.species_core:
                    self.pre.setdefault(evo, (sp, lvl))
                    self.pres.setdefault(evo, []).append(sp)   # F070: every pre-evolution (Solarush has two)
        self.form_base = {}
        for table in parse_form_tables():
            table = [s for s in table if s in self.species_core]
            for s in table[1:]:
                self.form_base.setdefault(s, table[0])
        def find(x):
            while parent.get(x, x) != x:
                parent[x] = parent.get(parent[x], parent[x])
                x = parent[x]
            return x
        def union(a, b):
            ra, rb = find(a), find(b)
            if ra != rb:
                parent[max(ra, rb)] = min(ra, rb)
        for sp in self.species_core:
            parent.setdefault(sp, sp)
        for evo, (sp, _) in self.pre.items():
            union(evo, sp)
        for s, b in self.form_base.items():
            union(s, b)
        groups = {}
        for sp in self.species:
            groups.setdefault(find(sp), []).append(sp)
        self.family_of, self.families = {}, {}
        for members in groups.values():
            ordered = sorted(members, key=lambda s: (self.depth(s), self.species_index(s)))
            fid = ordered[0]
            self.families[fid] = ordered
            for s in ordered:
                self.family_of[s] = fid
        # Per-species move pools.
        self.pool = {}
        for sp in sorted(self.species, key=self.depth):
            core = self.species_core[sp]
            lineage = self.lineage(sp)
            levelup = {}
            for idx, member in enumerate(lineage):
                evo_level = self.pre.get(member, (None, None))[1] if idx > 0 else None
                for lvl, mv in self.learnsets.get(self.species_core[member]["learnset"], []):
                    if mv in TRAINER_MOVES or mv not in self.moves:
                        continue
                    own = member == sp or (self.form_base.get(sp) == member)
                    if idx > 0 and lvl <= 1 and mv not in levelup:
                        lvl = evo_level or 1
                    lvl = max(lvl, 1)
                    if mv not in levelup or lvl < levelup[mv]["level"]:
                        levelup[mv] = {"level": lvl, "own": own or levelup.get(mv, {}).get("own", False)}
                    elif own:
                        levelup[mv]["own"] = True
            teach = [m for m in taught.get(core["teachable"], []) if m in self.moves and m not in TRAINER_MOVES]
            root = lineage[0]
            egg = [m for m in eggs.get(self.species_core[root]["egg"] or "", []) if m in self.moves and m not in TRAINER_MOVES]
            if core.get("egg"):   # F065: its own egg list, as the game has it (without the end marker)
                self.egg_upstream[sp] = [m for m in eggs.get(core["egg"], []) if m != "MOVE_UNAVAILABLE"]
            own_levels, evo_level = {}, self.pre.get(sp, (None, None))[1]
            for lvl, mv in self.learnsets.get(core["learnset"], []):
                if mv in self.moves and mv not in TRAINER_MOVES:
                    if lvl <= 1 and sp in self.pre:
                        par = self.pre[sp][0]
                        if mv in self.pool.get(par, {}).get("levelup", {}):
                            continue   # known before evolving: the line's level stands
                        lvl = evo_level or 1
                    own_levels[mv] = min(own_levels.get(mv, 999), max(lvl, 1))
            base = self.form_base.get(sp)
            if sp not in self.pre and base in self.pool and core["learnset"] == self.species_core[base]["learnset"]:
                own_levels = dict(self.pool[base]["own_levels"])   # a form with its base's learnset: same gates
            self.pool[sp] = {
                "levelup": levelup,
                "own_levels": own_levels,
                "own_levelup": sorted({mv for _, mv in self.learnsets.get(core["learnset"], []) if mv in self.moves and mv not in TRAINER_MOVES}),
                "tm": sorted(m for m in teach if m in self.tm_set),
                "hm": sorted(m for m in teach if m in self.hm_set),
                "tutor": sorted(m for m in teach if m not in self.tm_set and m not in self.hm_set),
                "egg": sorted(set(egg)),
            }
        self.followers = {sp for sp in self.species if self._is_follower(sp)}
        dex = re.search(r"enum\s+NationalDexOrder\s*\{(.*?)\}", open(os.path.join(ROOT, "include/constants/pokedex.h")).read(), re.S)
        dex_ids = {n: i for i, n in enumerate(re.findall(r"(NATIONAL_DEX_\w+)", dex.group(1)))} if dex else {}
        self.order = {sp: (dex_ids.get(self.species_info.get(self.lineage(sp)[0], {}).get("dex"), 9999),
                           self.depth(sp), self.species_index(sp)) for sp in self.species}

    # -- relations ---------------------------------------------------------------------------
    def species_index(self, sp):
        return self.species.index(sp) if sp in self.species else 99999

    def depth(self, sp):
        d, cur, seen = 0, sp, set()
        while cur not in seen:
            seen.add(cur)
            if cur in self.pre:
                cur = self.pre[cur][0]
            elif cur in self.form_base:
                cur = self.form_base[cur]
            else:
                break
            d += 1
        return d

    def parent(self, sp):
        """The species whose branch slots this one keeps: its pre-evolution, else its base form."""
        if sp in self.pre:
            return self.pre[sp][0]
        return self.form_base.get(sp)

    def egg_root(self, sp):
        """F065: the species whose egg-move list sp hatches with: the earliest pre-evolution with its
        own list, which is what breeding produces (Azumarill -> Azurill, as P_INCENSE_BREEDING is
        GEN_LATEST). Only evolution links are followed, so a regional form keeps its own line; a form
        with no line of its own (a Mega) uses its base form's root."""
        chain, cur, seen = [], sp, set()
        while cur and cur not in seen:
            seen.add(cur)
            chain.append(cur)
            cur = self.pre[cur][0] if cur in self.pre else None
        for x in reversed(chain):
            if x in self.egg_upstream:
                return x
        if sp in self.form_base and self.form_base[sp] != sp:
            return self.egg_root(self.form_base[sp])
        return self.lineage(sp)[0]

    def lineage(self, sp):
        chain, cur, seen = [], sp, set()
        while cur and cur not in seen:
            seen.add(cur)
            chain.append(cur)
            cur = self.parent(cur)
        return list(reversed(chain))

    def _is_follower(self, sp):
        """A cosmetic form (same learnset and types as its base, not a Mega): it follows its base."""
        base = self.form_base.get(sp)
        if not base or sp in self.pre or base not in self.species_core:
            return False
        a, b = self.species_info.get(sp, {}), self.species_info.get(base, {})
        if a.get("mega"):
            return False
        if a.get("gmax") or a.get("totem"):
            return True
        return (self.species_core[sp]["learnset"] == self.species_core[base]["learnset"]
                and a.get("types") == b.get("types"))

    def in_scope(self):
        return [sp for sp in self.species if sp not in self.followers]

    def label(self, sp):
        base = self.form_base.get(sp)
        info = self.species_info.get(sp, {})
        if base:
            return form_label(sp, self.species_info.get(base, {}).get("display", base[8:].title()))
        return info.get("display", sp[8:].title())

    # -- moves --------------------------------------------------------------------------------
    def move_role(self, mv):
        if mv not in self.moves:
            return "Assault"
        lists = self.role_lists
        status = self.moves[mv]["category"] == "Status"
        if mv in lists.get("sAscGuardMoves", ()) or mv in lists.get("sAscCounterMoves", ()):
            return "Defense"
        if mv in lists.get("sAscTrapMoves", ()):
            return "Tactics"
        return "Tactics" if status else "Assault"

    def move_sources(self, sp, mv):
        p = self.pool[sp]
        src = []
        if mv in p["levelup"]:
            src.append("Lv %d" % p["levelup"][mv]["level"])
        if mv in self.hm_set and mv in p["hm"]:
            src.append("HM")
        if mv in p["tm"]:
            src.append("TM")
        if mv in p["tutor"]:
            src.append("Tutor")
        if mv in p["egg"]:
            src.append("Egg")
        return src

    def can_learn(self, sp, mv):
        p = self.pool[sp]
        return mv in p["levelup"] or mv in p["tm"] or mv in p["hm"] or mv in p["tutor"] or mv in p["egg"]

    def teachable(self, sp, mv):
        p = self.pool[sp]
        return mv in p["tm"] or mv in p["hm"] or mv in p["tutor"] or mv in p["egg"]

    def scope_moves(self, sp):
        """In-scope learnset moves: the species' own level-up moves (with the line's, for evolutions)."""
        return sorted(self.pool[sp]["levelup"])

    def summary(self):
        return {
            "moves": self.moves,
            "abilities": {k: v for k, v in self.abilities.items()},
            "roles": tt.ROLES,
            "limits": {"branches": tt.MAX_BRANCHES, "nodes": tt.MAX_NODES, "choices": tt.MAX_CHOICES,
                       "battle_moves": tt.MAX_BRANCHES, "design_branches": tt.DESIGN_BRANCHES, "prereqs": tt.MAX_RULE_PREREQS},
        }

    def species_card(self, sp):
        info = self.species_info.get(sp, {})
        fam = self.families[self.family_of[sp]]
        return {
            "id": sp, "label": self.label(sp), "types": info.get("types", []), "stats": info.get("stats", {}),
            "mega": info.get("mega", False), "follower": sp in self.followers,
            "base": self.form_base.get(sp), "parent": self.parent(sp),
            "evolves_to": [e for e, _ in self.species_core[sp]["evolves_to"] if e in self.trees],
            "family": self.family_of[sp],
            "relatives": [{"id": s, "label": self.label(s), "follower": s in self.followers} for s in fam],
            "icon": info.get("icon"), "front": info.get("front"),
            "abilities": [a for a in self.species_core[sp]["abilities"] if a != "ABILITY_NONE"],
            "pool": self.pool[sp],
        }

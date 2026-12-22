"""Tests for the talent tree editor's core (F048): tools/ascension/talent_editor/{model,autopop,server}.py.
Run: python3 -I test/ascension/test_talent_editor.py

They read the repository's game sources and data/ascension/talent_editor.json, never write them
(the save test works on a temporary copy of the three talent files).
"""
import contextlib
import copy
import io
import json
import os
import shutil
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
EDITOR = os.path.join(HERE, "..", "..", "tools", "ascension", "talent_editor")
sys.path.insert(0, EDITOR)
sys.path.insert(0, os.path.join(EDITOR, ".."))
import model as M     # noqa: E402
import autopop        # noqa: E402
import server         # noqa: E402
import import_game    # noqa: E402
import independent    # noqa: E402
import roster         # noqa: E402

MODEL = M.Model()
DATA = M.load_data()
FIXTURE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "fixtures", "talent_editor_v2_families.json")


def legacy_data():
    """F062b: the clean slate (D114-7) left no shared branches, forks or rules in the repository's
    trees, so tests of those mechanics use the Charmander, Pichu, Bulbasaur and Galarian Articuno
    families as they were in tree version 2, laid over the current data."""
    data = copy.deepcopy(DATA)
    old = M.strip_editor_roles(json.load(open(FIXTURE)))   # F071 (D121): the fixture predates it
    data["species"].update(old["species"])
    data["branches"].update(old["branches"])
    return data


LEGACY = legacy_data()


def codes(sp, data):
    return {i["code"] for i in MODEL.validate_species(data, sp) if i["level"] == "error"}


def node(move, parent, level):
    return {"move": move, "parent": parent, "level": level}


class TalentEditor(unittest.TestCase):
    def test_saved_acceptance_families_compile_and_match_the_game_data(self):
        fam = MODEL.game.family_of
        trees, report = MODEL.compile_all(DATA, only=[fam["SPECIES_PICHU"], fam["SPECIES_CHARMANDER"]])
        compiled = {c["label"] for c in report["compiled"]}
        self.assertIn("Pichu", compiled)
        self.assertIn("Charmander", compiled)
        with open(os.path.join(HERE, "..", "..", "data", "ascension", "talent_trees.json")) as f:
            game = json.load(f)
        for sp in ("SPECIES_PIKACHU", "SPECIES_RAICHU_ALOLA", "SPECIES_GOROCHU", "SPECIES_CHARIZARD", "SPECIES_CHARIZARD_MEGA_X"):
            self.assertEqual(trees["species"][sp], game["species"][sp], sp)   # saving is deterministic

    def test_move_details_for_the_inspector(self):
        mv = MODEL.game.moves
        self.assertEqual((mv["MOVE_THUNDERBOLT"]["pp"], mv["MOVE_THUNDERBOLT"]["energy"]), (15, 30))   # 90 / 3
        self.assertIn({"effect": "Paralysis", "chance": 10, "self": False}, mv["MOVE_THUNDERBOLT"]["effects"])
        self.assertEqual(mv["MOVE_PROTECT"]["energy"], 0)                    # free, as in battle
        self.assertEqual(mv["MOVE_GROWL"]["energy"], 10)                     # status moves: flat
        self.assertEqual(mv["MOVE_QUICK_ATTACK"]["priority"], 1)
        self.assertIn({"effect": "Def -1, Sp. Def -1", "chance": 0, "self": True}, mv["MOVE_CLOSE_COMBAT"]["effects"])
        self.assertIn({"effect": "Atk +2", "chance": 0, "self": True}, mv["MOVE_SWORDS_DANCE"]["effects"])

    def test_dump_is_stable(self):
        self.assertEqual(M.dump_data(M.load_data()), M.dump_data(json.loads(M.dump_data(DATA))))

    def test_shared_branch_once_applies_to_both_families(self):
        for sp in ("SPECIES_CHARMANDER", "SPECIES_PIKACHU"):
            rb = [m for m in LEGACY["species"][sp]["branches"] if m["branch"] == "br_defense_curl"]
            self.assertEqual(len(rb), 1, sp)
            self.assertEqual(rb[0]["nodes"]["protect"], {"level": 17,
                                                          "prereqs": ["MOVE_DEFENSE_CURL"], "match": "all"})

    def test_conflicts_are_reported(self):
        data = copy.deepcopy(LEGACY)
        br = data["branches"]["br_defense_curl"]["nodes"]
        # A fork of five options.
        for mv in ("MOVE_LIGHT_SCREEN", "MOVE_REFLECT", "MOVE_SUBSTITUTE"):
            br[M.node_id(mv)] = node(mv, "defense_curl", 17)
        self.assertIn("fork", {i["code"] for i in MODEL.validate_branch("br_defense_curl", data["branches"]["br_defense_curl"])})
        data = copy.deepcopy(LEGACY)
        nodes = data["species"]["SPECIES_PIKACHU"]["branches"][0]["nodes"]
        # Thunder Punch needs Discharge; make Discharge need Thunder Punch: a cycle.
        bid = data["species"]["SPECIES_PIKACHU"]["branches"][0]["branch"]
        self.assertEqual(bid, "br_electro_ball")
        nodes["discharge"] = {"level": 32, "prereqs": ["MOVE_THUNDER_PUNCH"], "match": "all"}
        self.assertIn("cycle", codes("SPECIES_PIKACHU", data))
        # Decreasing levels along a branch.
        data = copy.deepcopy(LEGACY)
        data["species"]["SPECIES_PIKACHU"]["branches"][0]["nodes"]["thunderbolt"] = {"level": 5}
        self.assertIn("level", codes("SPECIES_PIKACHU", data))
        # The same branch twice.
        data = copy.deepcopy(LEGACY)
        spec = data["species"]["SPECIES_RAICHU_ALOLA"]
        spec["branches"].append(copy.deepcopy(spec["branches"][0]))
        self.assertIn("duplicate", codes("SPECIES_RAICHU_ALOLA", data))

    def test_a_branch_added_to_a_pre_evolution_is_carried_into_its_evolutions(self):
        # Owner report 2026-12-13: new branches on Bulbasaur (imported family, kept order) failed the
        # game's check "Ivysaur: branches must start with Bulbasaur's". Saving now carries them over.
        data = copy.deepcopy(DATA)
        bulb = data["species"]["SPECIES_BULBASAUR"]
        extra = next(b for b in data["branches"] if b not in [m["branch"] for m in bulb["branches"]])
        bulb["branches"].append({"branch": extra, "nodes": {}, "skip": [], "eligible": []})
        name = data["branches"][extra]["name"]
        fam = MODEL.game.family_of["SPECIES_BULBASAUR"]
        carried = MODEL.carry_parent_slots(data, {fam})
        self.assertEqual({(c["species"], c["branch"]) for c in carried}, {("SPECIES_IVYSAUR", name), ("SPECIES_VENUSAUR", name)})
        self.assertEqual(MODEL.carry_parent_slots(data, {fam}), [])   # idempotent
        trees, report = MODEL.compile_all(data, only=[fam])
        self.assertEqual(report["blocked"], [])
        names = lambda sp: [b["name"] for b in trees["species"][sp]["branches"]]
        self.assertEqual(names("SPECIES_IVYSAUR")[:len(names("SPECIES_BULBASAUR"))], names("SPECIES_BULBASAUR"))
        self.assertEqual(names("SPECIES_VENUSAUR")[:len(names("SPECIES_IVYSAUR"))], names("SPECIES_IVYSAUR"))
        mega = DATA["species"]["SPECIES_VENUSAUR_MEGA"]["branches"]
        self.assertEqual([m["branch"] for m in data["species"]["SPECIES_VENUSAUR_MEGA"]["branches"]], [m["branch"] for m in mega])   # a Mega is not an evolution
        with tempfile.TemporaryDirectory() as d:
            path = os.path.join(d, "trees.json")
            M.tt.write_json(trees, path)
            with contextlib.redirect_stdout(io.StringIO()):
                self.assertTrue(M.tt.check(path))
        # The compiler alone (playtest) also carries it when the evolution's mapping lacks it.
        data = copy.deepcopy(DATA)
        data["species"]["SPECIES_BULBASAUR"]["branches"].append({"branch": extra, "nodes": {}, "skip": [], "eligible": []})
        trees, report = MODEL.compile_all(data, only=[fam])
        self.assertIn(("SPECIES_IVYSAUR", name), {(c["species"], c["branch"]) for c in report["carried"]})

    def test_capacity_is_32_branches_and_trees_aim_for_16(self):
        # F049 (D096-1): the battle list holds 32 moves; above 16 branches is a warning, above 32 an error.
        def capacity(count):
            data = copy.deepcopy(DATA)
            spec = data["species"]["SPECIES_RAICHU_ALOLA"]
            ids = list(data["branches"])
            spec["branches"] = [dict(copy.deepcopy(spec["branches"][0]), branch=ids[i]) for i in range(count)]
            return [i["level"] for i in MODEL.validate_species(data, "SPECIES_RAICHU_ALOLA") if i["code"] == "capacity"]
        self.assertEqual(M.tt.MAX_BRANCHES, 32)
        self.assertEqual(capacity(16), [])
        self.assertEqual(capacity(17), ["warning"])
        self.assertEqual(capacity(32), ["warning"])
        self.assertEqual(capacity(33), ["error"])

    def test_match_any_met_by_an_ancestor_needs_nothing_more(self):
        n = {"prereqs": ["MOVE_SCRATCH", "MOVE_PROTECT"], "match": "any"}
        self.assertEqual(MODEL.node_rules(n, {"MOVE_SCRATCH"}), [])
        self.assertEqual(MODEL.node_rules(dict(n, match="all"), {"MOVE_SCRATCH"}), [{"moves": ["MOVE_PROTECT"]}])
        self.assertEqual(MODEL.node_rules(n, set()), [{"moves": ["MOVE_SCRATCH", "MOVE_PROTECT"], "match": "any"}])

    def test_ineligible_move_needs_an_override(self):
        data = copy.deepcopy(LEGACY)
        m = [b for b in data["species"]["SPECIES_PIKACHU"]["branches"] if b["branch"] == "br_quick_attack"][0]
        m["eligible"] = []   # Pikachu cannot learn Volt Tackle by itself: the + override adds it
        states = {n["move"]: n["state"] for b in MODEL.resolve(data, "SPECIES_PIKACHU") for n in b["nodes"]}
        self.assertEqual(states["MOVE_VOLT_TACKLE"], "ineligible")
        self.assertNotIn("MOVE_VOLT_TACKLE", {n for b in MODEL.compile_species(data, "SPECIES_PIKACHU")["branches"]
                                              for x in b["nodes"] for n in x["moves"]})

    def test_fork_options_keep_their_order_across_evolution(self):
        data = copy.deepcopy(LEGACY)
        self.assertFalse(codes("SPECIES_CHARIZARD", data))
        data["branches"]["br_ember"]["nodes"]["heat_wave"]["slot"] = 1   # before Inferno: Charmeleon's pick would shift
        self.assertIn("fork-order", codes("SPECIES_CHARIZARD", data))

    def test_egg_flags_change_the_family_egg_list(self):   # F065 (D115-3)
        data = copy.deepcopy(DATA)
        fid = MODEL.game.family_of["SPECIES_PONYTA"]
        upstream = MODEL.game.egg_upstream["SPECIES_PONYTA"]
        self.assertIn("MOVE_THRASH", upstream)
        self.assertEqual(MODEL.family_egg_moves(data, fid), {})            # unedited: the game's list
        tail_whip = [n for m in data["species"]["SPECIES_PONYTA"]["branches"]
                     for n in data["branches"][m["branch"]]["nodes"].values() if n["move"] == "MOVE_TAIL_WHIP"]
        tail_whip[0]["egg"] = "also"   # F070: Ponyta's own branch; Galarian Ponyta has its own copy
        data["species"]["SPECIES_PONYTA"]["egg_off"] = ["MOVE_THRASH"]
        eggs = MODEL.family_egg_moves(data, fid)["SPECIES_PONYTA"]
        self.assertNotIn("SPECIES_PONYTA_GALAR", MODEL.family_egg_moves(data, fid))   # its list is untouched
        self.assertEqual(eggs, [m for m in upstream if m != "MOVE_THRASH"] + ["MOVE_TAIL_WHIP"])
        trees, report = MODEL.compile_all(data, only=[fid])
        if any(c["family"] == fid for c in report["compiled"]):
            self.assertEqual(trees["egg_moves"]["SPECIES_PONYTA"], eggs)
            self.assertNotIn("SPECIES_RAPIDASH", trees["egg_moves"])   # Ponyta's list is the one breeding reads
            self.assertNotIn("SPECIES_PONYTA_GALAR", trees.get("egg_moves", {}))

    def test_egg_list_belongs_to_the_species_breeding_produces(self):   # F065, PR #122 review
        g = MODEL.game
        for sp, root in [("SPECIES_AZUMARILL", "SPECIES_AZURILL"), ("SPECIES_MARILL", "SPECIES_AZURILL"),
                         ("SPECIES_SUDOWOODO", "SPECIES_BONSLY"), ("SPECIES_MR_MIME", "SPECIES_MIME_JR"),
                         ("SPECIES_RAPIDASH_GALAR", "SPECIES_PONYTA_GALAR"), ("SPECIES_RAPIDASH", "SPECIES_PONYTA")]:
            self.assertEqual(g.egg_root(sp), root, sp)
        data = copy.deepcopy(DATA)
        fid = g.family_of["SPECIES_AZUMARILL"]
        removed = g.egg_upstream["SPECIES_AZURILL"][0]
        data["species"].setdefault("SPECIES_AZUMARILL", {})["egg_off"] = [removed]
        self.assertEqual(list(MODEL.family_egg_moves(data, fid)), ["SPECIES_AZURILL"])

    def test_egg_only_node_stands_alone_and_compiles_to_the_egg_level(self):   # F065
        data = copy.deepcopy(DATA)
        data["branches"]["br_test_egg"] = {"name": "Egg",
                                           "nodes": {"flare_blitz": {"move": "MOVE_FLARE_BLITZ", "parent": None, "level": 1, "egg": "only"}}}
        data["species"]["SPECIES_PONYTA"]["branches"].append({"branch": "br_test_egg", "root": None, "skip": [], "eligible": ["flare_blitz"], "nodes": {}})
        self.assertNotIn("egg", codes("SPECIES_PONYTA", data))
        tree = MODEL.compile_species(data, "SPECIES_PONYTA")
        self.assertIn({"level": 255, "moves": ["MOVE_FLARE_BLITZ"]}, [n for b in tree["branches"] for n in b["nodes"]])
        data["branches"]["br_test_egg"]["nodes"]["stomp"] = {"move": "MOVE_STOMP", "parent": "flare_blitz", "level": 30}
        self.assertTrue(any(i["code"] == "egg" for i in MODEL.validate_branch("br_test_egg", data["branches"]["br_test_egg"])))

    def test_ability_growth_lines(self):   # F066 (D116)
        data = copy.deepcopy(DATA)
        ab = data["species"]["SPECIES_PONYTA"]["abilities"]
        ab[0]["from"] = "ABILITY_RUN_AWAY"
        self.assertNotIn("ability", codes("SPECIES_PONYTA", data))
        compiled = MODEL.compile_species(data, "SPECIES_PONYTA")["abilities"]
        self.assertEqual(compiled[0].get("from"), "ABILITY_RUN_AWAY")
        self.assertNotIn("from", compiled[1])
        ab[0]["from"] = "ABILITY_LEVITATE"   # not its own ability nor an earlier node
        self.assertIn("ability", codes("SPECIES_PONYTA", data))

    def test_family_compiles_only_when_every_member_is_saved(self):
        data = copy.deepcopy(DATA)
        del data["species"]["SPECIES_CHARMELEON"]
        _, report = MODEL.compile_all(data)
        blocked = {b["label"]: b["reason"] for b in report["blocked"]}
        self.assertIn("Charmander", blocked)
        self.assertIn("Charmeleon", blocked["Charmander"])

    def test_auto_populate_is_a_reviewable_draft_that_keeps_saved_decisions(self):
        # F050 maps every level-up move, so take Bulbasaur's generated Poison Powder branch away to
        # leave it something to propose
        base = copy.deepcopy(LEGACY)
        spec0 = base["species"]["SPECIES_BULBASAUR"]
        spec0["branches"] = [m for m in spec0["branches"] if m["branch"] != "br_bulbasaur_poison_powder"]
        spec0.pop("generated", None)
        before = copy.deepcopy(spec0)
        out = autopop.propose(MODEL, base, "SPECIES_BULBASAUR")
        spec = out["changes"]["species"]["SPECIES_BULBASAUR"]
        self.assertTrue(out["explanations"])
        self.assertLessEqual(len(spec["branches"]), 8)
        data = server.merge(copy.deepcopy(base), out["changes"])
        self.assertFalse(codes("SPECIES_BULBASAUR", data))
        self.assertEqual(base["species"].get("SPECIES_BULBASAUR"), before)   # nothing saved
        saved = autopop.propose(MODEL, LEGACY, "SPECIES_PIKACHU")["changes"]["species"]["SPECIES_PIKACHU"]
        self.assertEqual(saved["decisions"], LEGACY["species"]["SPECIES_PIKACHU"]["decisions"])

    def test_save_is_atomic_and_detects_concurrent_edits(self):
        with tempfile.TemporaryDirectory() as tmp:
            paths = {}
            for name, path in (("editor", M.EDITOR_JSON), ("json", server.tt.JSON_OUT), ("h", server.tt.H_OUT)):
                paths[name] = os.path.join(tmp, os.path.basename(path))
                shutil.copy(path, paths[name])
            with open(paths["editor"], "w") as f:   # F062b: the version 2 families (see legacy_data)
                f.write(M.dump_data(LEGACY))
            saved = (M.EDITOR_JSON, server.tt.JSON_OUT, server.tt.H_OUT, server.WATCHED)
            M.EDITOR_JSON, server.tt.JSON_OUT, server.tt.H_OUT = paths["editor"], paths["json"], paths["h"]
            server.WATCHED[:] = [paths["editor"], paths["json"]]
            try:
                old = server.token()
                code, _ = server.save(MODEL, {}, "stale")
                self.assertEqual(code, 409)
                bad = {"species": {"SPECIES_PIKACHU": dict(LEGACY["species"]["SPECIES_PIKACHU"])}}
                bad["species"]["SPECIES_PIKACHU"]["branches"] = bad["species"]["SPECIES_PIKACHU"]["branches"] * 2
                code, out = server.save(MODEL, bad, old)
                self.assertEqual(code, 422)
                self.assertEqual(server.token(), old)                     # nothing written
                spec = copy.deepcopy(LEGACY["species"]["SPECIES_PIKACHU"])
                [m for m in spec["branches"] if m["branch"] == "br_defense_curl"][0]["nodes"]["endure"] = {"level": 19}
                code, out = server.save(MODEL, {"species": {"SPECIES_PIKACHU": spec}}, old)
                self.assertEqual(code, 200, out)
                self.assertNotEqual(server.token(), old)
                game = json.load(open(paths["json"]))
                # Options keep their order (slots) when a level changes; F071: no role points to gate it.
                self.assertIn({"level": 19, "moves": ["MOVE_ENDURE", "MOVE_PROTECT"]},
                              [n for b in game["species"]["SPECIES_PIKACHU"]["branches"] for n in b["nodes"]])
            finally:
                M.EDITOR_JSON, server.tt.JSON_OUT, server.tt.H_OUT, watched = saved
                server.WATCHED[:] = [M.EDITOR_JSON, server.tt.JSON_OUT]
                MODEL.game.trees = server.tt.strip_roles(json.load(open(server.tt.JSON_OUT)))["species"]


class IndependentTreesTest(unittest.TestCase):
    """F070 (D120): every Pokémon owns its branches; a save never changes another Pokémon."""
    def test_no_branch_is_shared(self):
        users = independent.users_of(DATA)
        self.assertEqual([b for b, u in users.items() if len(u) > 1], [])
        self.assertEqual(set(DATA["branches"]), set(users))   # and none is left unused

    def test_privatize_keeps_every_compiled_tree(self):
        data = copy.deepcopy(LEGACY)   # the version 2 families shared branches across families
        fams = sorted({MODEL.game.family_of[s] for s in ("SPECIES_CHARMANDER", "SPECIES_PICHU", "SPECIES_BULBASAUR")})
        before, _ = MODEL.compile_all(data, only=fams)
        self.assertTrue([b for b, u in independent.users_of(data).items() if len(u) > 1])
        independent.privatize(MODEL, data)
        self.assertEqual([b for b, u in independent.users_of(data).items() if len(u) > 1], [])
        after, _ = MODEL.compile_all(data, only=fams)
        for f in fams:
            for sp in MODEL.game.families[f]:
                self.assertEqual(after["species"].get(sp), before["species"].get(sp), sp)

    def test_saving_a_shared_branch_gives_the_saved_pokemon_its_own_copy(self):
        data = copy.deepcopy(LEGACY)
        pika = copy.deepcopy(data["species"]["SPECIES_PIKACHU"])
        br = copy.deepcopy(data["branches"]["br_defense_curl"])
        br["nodes"].pop("endure", None)
        changes = {"species": {"SPECIES_PIKACHU": pika}, "branches": {"br_defense_curl": br, "br_quick_attack": None}}
        renamed = independent.isolate(data, changes)
        new = dict((old, nid) for sp, old, nid in renamed)
        self.assertIn("br_defense_curl", new)
        self.assertNotIn("br_defense_curl", changes["branches"])        # Charmander's stays as it was
        self.assertEqual(changes["branches"][new["br_defense_curl"]], br)  # Pikachu's own, changed
        self.assertTrue(new["br_defense_curl"].startswith("br_pikachu_"))
        self.assertNotIn("br_quick_attack", changes["branches"])        # others still use it: not deleted
        self.assertNotIn("br_defense_curl", [m["branch"] for m in pika["branches"]])

    def test_copy_from_gives_own_branches_with_own_levels(self):
        p = server.copy_preview(MODEL, DATA, "SPECIES_RAPIDASH", "SPECIES_PONYTA")
        ids = [m["branch"] for m in p["mapping"]["branches"]]
        self.assertTrue(ids and all(i in p["branches"] and i not in DATA["branches"] for i in ids))
        self.assertTrue(all(i.startswith("br_rapidash_") for i in ids))


class RosterTest(unittest.TestCase):
    """F050: every in-scope level-up move is on a tree, kept teach-only or excluded with a reason."""
    def test_every_level_up_move_is_accounted_for(self):
        g = MODEL.game
        missing = {sp: MODEL.coverage(DATA, sp)["missing"] for sp in g.in_scope()}
        # F062b: one branch per move; these are past the 32-branch limit, left for the owner to place.
        # F068 (D119): the 13 restored moves (Bite, Charm, ...) pushed Gorochu past the limit too.
        self.assertEqual({k: sorted(v) for k, v in missing.items() if v}, {
            "SPECIES_CALYREX_ICE": ["MOVE_THRASH", "MOVE_TORMENT"], "SPECIES_CALYREX_SHADOW": ["MOVE_TAKE_DOWN", "MOVE_THRASH"],
            "SPECIES_GALLADE": ["MOVE_CLOSE_COMBAT", "MOVE_QUICK_GUARD", "MOVE_WIDE_GUARD"],
            "SPECIES_GALLADE_MEGA": ["MOVE_CLOSE_COMBAT", "MOVE_QUICK_GUARD", "MOVE_WIDE_GUARD"],
            "SPECIES_GOROCHU": ["MOVE_FLAMETHROWER", "MOVE_FLARE_BLITZ", "MOVE_WILD_CHARGE"]})
        # D119: the moves the tools' reader used to skip are on the trees.
        for sp, mv in (("SPECIES_POOCHYENA", "MOVE_BITE"), ("SPECIES_PIDGEY", "MOVE_GUST"),
                       ("SPECIES_CLEFAIRY", "MOVE_CHARM"), ("SPECIES_KLEAVOR", "MOVE_STONE_AXE"),
                       ("SPECIES_GRENINJA", "MOVE_WATER_SHURIKEN")):
            mapped = {n["move"] for m in DATA["species"][sp]["branches"] for n in DATA["branches"][m["branch"]]["nodes"].values()}
            self.assertIn(mv, mapped)
            self.assertNotIn(mv, MODEL.coverage(DATA, sp)["missing"])

    def test_hand_authored_families_are_left_alone_and_placement_is_repeatable(self):
        data = copy.deepcopy(DATA)
        # (the Pichu line has moves past 32 branches since D119, which the F050 roster would append)
        for fid in (MODEL.game.family_of["SPECIES_CHARMANDER"], MODEL.game.family_of["SPECIES_POOCHYENA"]):
            r = roster.Roster(MODEL, data)
            r.run_family(fid)
            self.assertEqual(r.placed, [])
        self.assertEqual(data, DATA)

    def test_a_missing_move_gets_its_own_branch_after_the_existing_ones(self):
        data = copy.deepcopy(DATA)
        spec = data["species"]["SPECIES_BULBASAUR"]
        spec["branches"] = [m for m in spec["branches"] if m["branch"] != "br_bulbasaur_poison_powder"]
        for sp in MODEL.game.families[MODEL.game.family_of["SPECIES_BULBASAUR"]]:   # every form that uses it (Mega Venusaur too, since D114)
            if sp in data["species"]:
                data["species"][sp]["branches"] = [m for m in data["species"][sp]["branches"] if m["branch"] != "br_bulbasaur_poison_powder"]
                data["species"][sp]["imported"] = True   # the owner's Mega Venusaur makes the family hand-made; the roster skips those
        del data["branches"]["br_bulbasaur_poison_powder"]
        r = roster.Roster(MODEL, data)
        r.run_family(MODEL.game.family_of["SPECIES_BULBASAUR"])
        self.assertIn(("SPECIES_BULBASAUR", "MOVE_POISON_POWDER"), r.placed)
        ids = [m["branch"] for m in data["species"]["SPECIES_BULBASAUR"]["branches"]]
        self.assertEqual(ids[-1], "br_bulbasaur_poison_powder")
        self.assertEqual(ids[:-1], [m["branch"] for m in spec["branches"]][:len(ids) - 1])
        self.assertFalse(codes("SPECIES_BULBASAUR", data))

    def test_a_stronger_move_of_the_same_kind_extends_a_fork_free_branch(self):
        data = copy.deepcopy(LEGACY)
        r = roster.Roster(MODEL, data)
        self.assertEqual(r.chain_key("MOVE_EMBER"), ("Fire", "Special"))
        self.assertIsNone(r.chain_key("MOVE_GROWL"))
        bid = next(a["branch"] for a in json.load(open(roster.REPORT_JSON))["appended"] if a["move"] == "MOVE_BLIZZARD")
        br = data["branches"][bid]
        nid = r.tail(br)
        self.assertEqual(br["nodes"][nid]["move"], "MOVE_BLIZZARD")
        del br["nodes"][nid]
        r.run_family(MODEL.game.family_of[r.users(bid)[0]])
        self.assertEqual(br["nodes"][r.tail(br)]["move"], "MOVE_BLIZZARD")   # appended again, not a new branch
        self.assertTrue(r.is_linear(br))


class PlaytestDepsTest(unittest.TestCase):
    def test_copied_dep_files_name_playtest_targets(self):
        """Copied .d files must name build/talent-playtest targets, or make keeps stale objects."""
        import playtest
        with tempfile.TemporaryDirectory(dir=os.path.join(playtest.ROOT, "build")) as tmp:
            out = os.path.join(tmp, "pt")
            os.makedirs(os.path.join(out, "data"))
            dep = os.path.join(out, "data", "event_scripts.d")
            src = os.path.relpath(playtest.NORMAL_OBJ, playtest.ROOT)
            with open(dep, "w") as f:
                f.write(f"{src}/data/event_scripts.o: asm/macros.inc data/scripts/x.inc\n")
            os.utime(dep, (1000, 1000))
            self.assertEqual(playtest.retarget_deps(out), 1)
            dst = os.path.relpath(out, playtest.ROOT)
            self.assertEqual(open(dep).read(), f"{dst}/data/event_scripts.o: asm/macros.inc data/scripts/x.inc\n")
            self.assertEqual(os.stat(dep).st_mtime, 1000)   # make must not see it as newly generated


if __name__ == "__main__":
    unittest.main()


class ImportGameTest(unittest.TestCase):
    """The editor starts from the game's trees: importing then compiling gives them back exactly."""
    SAMPLE = ["SPECIES_BULBASAUR", "SPECIES_BALTOY", "SPECIES_SNOVER", "SPECIES_ABRA", "SPECIES_PONYTA"]

    def setUp(self):
        with open(os.path.join(HERE, "..", "..", "data", "ascension", "talent_trees.json")) as f:
            self.game = M.tt.strip_roles(json.load(f))
        self.fams = sorted({MODEL.game.family_of[s] for s in self.SAMPLE})

    def test_import_round_trip(self):
        data = M.empty_data()
        rep = import_game.import_trees(MODEL, data, self.game["species"], only=set(self.fams))
        self.assertEqual(rep["families"], len(self.fams))
        shapes = {"start": False, "join": False, "choice_after_join": False}
        for b in data["branches"].values():
            roots = [k for k, n in b["nodes"].items() if not n.get("parent")]
            joins = {}
            for k, n in b["nodes"].items():
                if n.get("join"):
                    joins.setdefault(n["parent"], []).append(k)
            shapes["start"] |= len(roots) > 1
            shapes["join"] |= bool(joins)
            shapes["choice_after_join"] |= any(len(v) > 1 for v in joins.values())
        self.assertTrue(all(shapes.values()), shapes)   # the sample covers every imported shape
        self.assertTrue(all(data["species"][s].get("imported") and data["species"][s].get("keep_order") for s in data["species"]))
        out, report = MODEL.compile_all(data, only=self.fams)
        self.assertEqual(report["blocked"], [])
        members = [s for f in self.fams for s in MODEL.game.families[f] if s in self.game["species"]]
        self.assertGreater(len(members), 15)
        for sp in members:
            self.assertEqual(out["species"].get(sp), self.game["species"][sp], sp)
        for sp in data["species"]:   # imported trees raise no conflicts in the editor
            self.assertEqual(codes(sp, data), set(), sp)

    def test_editor_file_matches_the_game(self):
        out, report = MODEL.compile_all(DATA, only=self.fams)
        for sp in (s for f in self.fams for s in MODEL.game.families[f] if s in self.game["species"]):
            self.assertEqual(out["species"].get(sp), self.game["species"][sp], sp)

    def test_scoped_compile_keeps_other_species(self):
        out, report = MODEL.compile_all(DATA, only=[MODEL.game.family_of["SPECIES_ABRA"]])
        self.assertEqual({c["label"] for c in report["compiled"]} & {"Charmander", "Pichu"}, set())
        self.assertEqual(out["species"]["SPECIES_CHARMANDER"], self.game["species"]["SPECIES_CHARMANDER"])

    def test_reset_returns_an_imported_pokemon_to_its_game_tree(self):
        for sp in ("SPECIES_DARKRAI_MEGA", "SPECIES_BALTOY", "SPECIES_SNOVER"):
            data = copy.deepcopy(DATA)
            saved = data["species"].pop(sp)
            proj = MODEL.project(data, sp)
            saved.pop("generated", None)   # F050 review marker, not part of the tree
            self.assertEqual(proj, saved, sp)   # the imported mapping, not every branch that fits
            data["species"][sp] = proj
            self.assertEqual(MODEL.compile_species(data, sp), self.game["species"][sp], sp)
        data = copy.deepcopy(DATA)
        data["species"].pop("SPECIES_CHARMELEON")   # an editor-made tree: drafted from its family
        self.assertLessEqual(len(MODEL.project(data, "SPECIES_CHARMELEON")["branches"]), 8)

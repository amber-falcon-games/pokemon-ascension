"""Tests for tools/ascension/talent_trees.py (F015, D027)."""
import json
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "tools", "ascension"))
import talent_trees as tt  # noqa: E402


class TalentTrees(unittest.TestCase):
    def test_repository_trees_pass_the_checker(self):
        self.assertTrue(tt.check(tt.JSON_OUT))

    def test_checker_catches_bad_edits(self):
        data = json.load(open(tt.JSON_OUT))
        tree = data["species"]["SPECIES_PIKACHU"]["branches"]
        tree[0]["nodes"][0]["level"] = 0                       # level out of range
        tree[1]["nodes"][0]["moves"] = ["MOVE_NOT_A_MOVE"]      # unknown move
        data["species"]["SPECIES_PIKACHU"]["branches"] = tree * 3   # too many branches
        with tempfile.NamedTemporaryFile("w", suffix=".json", delete=False) as f:
            json.dump(data, f)
        try:
            self.assertFalse(tt.check(f.name))
        finally:
            os.unlink(f.name)

    def test_egg_only_nodes_egg_lists_and_ability_lines(self):   # F065 (D115-3), F066 (D116)
        data = json.load(open(tt.JSON_OUT))
        sp = data["species"]["SPECIES_TAUROS"]   # no evolutions: its branches can change freely
        sp["branches"].append({"name": "Egg", "role": "Assault", "nodes": [{"level": tt.TALENT_LEVEL_EGG, "moves": ["MOVE_FLARE_BLITZ"]}]})
        sp["abilities"] = [{"level": 25, "role": "Assault", "ability": "ABILITY_ANGER_POINT", "from": "ABILITY_RUN_AWAY"}]
        data["egg_moves"] = {"SPECIES_PONYTA": ["MOVE_FLARE_BLITZ", "MOVE_THRASH"]}
        with tempfile.TemporaryDirectory() as d:
            path, out = os.path.join(d, "t.json"), os.path.join(d, "t.h")
            json.dump(data, open(path, "w"))
            self.assertTrue(tt.check(path))
            tt.compile_header(path, out)
            text = open(out).read()
            self.assertIn("{255, 1, {MOVE_FLARE_BLITZ}}", text)
            self.assertIn("ABILITY_RUN_AWAY}", text)
            self.assertIn("static const u16 sAscEgg_PONYTA[] = {MOVE_FLARE_BLITZ, MOVE_THRASH, MOVE_UNAVAILABLE};", text)
            self.assertIn("[SPECIES_PONYTA] = sAscEgg_PONYTA,", text)
            sp["branches"][-1]["nodes"].append({"level": 30, "moves": ["MOVE_STOMP"]})   # an Egg only node can't lead on
            json.dump(data, open(path, "w"))
            self.assertFalse(tt.check(path))

    def test_generated_trees_respect_limits(self):
        data = json.load(open(tt.JSON_OUT))
        for sp, tree in data["species"].items():
            self.assertLessEqual(len(tree["branches"]), tt.MAX_BRANCHES, sp)
            for b in tree["branches"]:
                levels = [n["level"] for n in b["nodes"]]   # an Egg only node (255) stands alone
                self.assertEqual(levels, sorted(levels), sp)

    def _branch(self, data, sp, name):
        return [b for b in data["species"][sp]["branches"] if b["name"] == name][0]

    def test_evolved_relearn_moves_unlock_at_evolution(self):
        # F062b clean slate: an evolution move (level 0) unlocks at the evolution level.
        data = json.load(open(tt.JSON_OUT))
        self.assertEqual(self._branch(data, "SPECIES_CHARIZARD", "Air Slash")["nodes"],
                         [{"level": 36, "moves": ["MOVE_AIR_SLASH"]}])
        self.assertEqual(self._branch(data, "SPECIES_CHARIZARD", "Dragon Claw")["nodes"],
                         [{"level": 36, "moves": ["MOVE_DRAGON_CLAW"]}])

    def test_omniyena_slots_follow_mightyena(self):
        # F042/F062b: Counter (Defense 60) is one of Mightyena's branches; Omniyena starts with
        # Mightyena's slots in order, and the checker rejects a tree that breaks that.
        data = json.load(open(tt.JSON_OUT))
        mighty = data["species"]["SPECIES_MIGHTYENA"]["branches"]
        omni = data["species"]["SPECIES_OMNIYENA"]["branches"]
        self.assertEqual(self._branch(data, "SPECIES_MIGHTYENA", "Counter")["nodes"],
                         [{"level": 33, "moves": ["MOVE_COUNTER"], "affinity": 60}])
        self.assertEqual([b["name"] for b in omni[:len(mighty)]], [b["name"] for b in mighty])
        omni[0], omni[1] = omni[1], omni[0]
        with tempfile.NamedTemporaryFile("w", suffix=".json", delete=False) as f:
            json.dump(data, f)
        try:
            self.assertFalse(tt.check(f.name))
        finally:
            os.unlink(f.name)

    def test_solarush_slots_follow_both_pre_evolutions(self):
        # F044: Solarush evolves from Rapidash and from Zebstrika; "evolves_from" maps each one's
        # slot names. Without the map the checker rejects it.
        data = json.load(open(tt.JSON_OUT))
        rap = [b["name"] for b in data["species"]["SPECIES_RAPIDASH"]["branches"]]
        zeb = [b["name"] for b in data["species"]["SPECIES_ZEBSTRIKA"]["branches"]]
        sol = data["species"]["SPECIES_SOLARUSH"]["branches"]
        for pre, names in (("SPECIES_RAPIDASH", rap), ("SPECIES_ZEBSTRIKA", zeb)):
            mapped = [b.get("evolves_from", {}).get(pre, b["name"]) for b in sol]
            self.assertEqual(mapped[:len(names)], names, pre)
        self.assertTrue(tt.check(tt.JSON_OUT))
        for b in sol:
            b.pop("evolves_from", None)
        with tempfile.NamedTemporaryFile("w", suffix=".json", delete=False) as f:
            json.dump(data, f)
        try:
            self.assertFalse(tt.check(f.name))
        finally:
            os.unlink(f.name)

    def test_counter_has_its_own_gate(self):
        # F042 (D085-1): Counter's node needs Defense 60 and no pips; the header lists it.
        header = open(tt.H_OUT).read()
        data = json.load(open(tt.JSON_OUT))
        mighty = data["species"]["SPECIES_MIGHTYENA"]["branches"]
        slot = [i for i, b in enumerate(mighty) if b["name"] == "Counter"][0]
        self.assertIn("{SPECIES_MIGHTYENA, %d, 0, 60}," % slot, header)
        self.assertIn("{SPECIES_OMNIYENA, %d, 0, 60}," % slot, header)
        mighty[slot]["nodes"][0]["affinity"] = 300
        with tempfile.NamedTemporaryFile("w", suffix=".json", delete=False) as f:
            json.dump(data, f)
        try:
            self.assertFalse(tt.check(f.name))
        finally:
            os.unlink(f.name)


class CompiledHeader(unittest.TestCase):
    def test_committed_header_matches_the_json(self):
        with tempfile.TemporaryDirectory() as d:
            out = os.path.join(d, "talent_trees.h")
            tt.compile_header(tt.JSON_OUT, out)
            self.assertEqual(open(out).read(), open(tt.H_OUT).read(),
                             "run: python3 tools/ascension/talent_trees.py compile")


class TreeHistory(unittest.TestCase):
    """F058 (D109): tree versions for remapping saves made with older trees."""

    def test_repository_trees_are_recorded(self):
        # Every tree change that reaches main is recorded: run talent_trees.py snapshot after editing.
        history = tt.load_history()
        self.assertTrue(history)
        self.assertEqual(history[-1][2], tt.current_semantics(), "the trees changed: run tools/ascension/talent_trees.py snapshot")

    def test_committed_history_header_matches(self):
        with tempfile.TemporaryDirectory() as d:
            out = os.path.join(d, "talent_history.h")
            tt.compile_history(out=out)
            self.assertEqual(open(out).read(), open(tt.HISTORY_OUT).read(), "run tools/ascension/talent_trees.py compile")

    def test_snapshots_versions_and_older_trees(self):
        data = json.load(open(tt.JSON_OUT))
        data["species"] = {k: data["species"][k] for k in ("SPECIES_PIKACHU", "SPECIES_RAICHU", "SPECIES_EEVEE")}
        with tempfile.TemporaryDirectory() as d:
            path, hist, out = os.path.join(d, "trees.json"), os.path.join(d, "history"), os.path.join(d, "h.h")
            json.dump(data, open(path, "w"))
            self.assertEqual(tt.snapshot("base", path, hist), 1)
            self.assertEqual(tt.snapshot("again", path, hist), 1)        # unchanged: no new version
            self.assertEqual(tt.compile_history(path, out, hist), 1)
            self.assertIn("gTalentTreeHistoryCount = 0;", open(out).read())
            # A name-only edit is not a tree change; a level change is.
            data["species"]["SPECIES_PIKACHU"]["branches"][0]["name"] = "Renamed"
            json.dump(data, open(path, "w"))
            self.assertEqual(tt.compile_history(path, out, hist), 1)
            data["species"]["SPECIES_PIKACHU"]["branches"][0]["nodes"][0]["level"] += 1
            json.dump(data, open(path, "w"))
            self.assertEqual(tt.compile_history(path, out, hist), 2)    # unrecorded change: the next version
            text = open(out).read()
            self.assertIn("{SPECIES_PIKACHU, 1, 1, &sTalentHist0}", text)
            self.assertIn("gTalentTreeHistoryCount = 1;", text)
            self.assertEqual(tt.snapshot("v2", path, hist), 2)
            snap = json.load(open(os.path.join(hist, "0002.json")))
            self.assertEqual(list(snap["species"]), ["SPECIES_PIKACHU"])  # later snapshots hold only changes
            # Changed again: saves of version 1 and 2 each have their own older tree.
            data["species"]["SPECIES_PIKACHU"]["branches"][0]["nodes"][0]["level"] += 1
            json.dump(data, open(path, "w"))
            self.assertEqual(tt.compile_history(path, out, hist), 3)
            text = open(out).read()
            self.assertIn("{SPECIES_PIKACHU, 1, 1, &sTalentHist0}", text)
            self.assertIn("{SPECIES_PIKACHU, 2, 2, &sTalentHist1}", text)
            # Changed back to version 1's tree: only version 2's saves need a remap.
            data["species"]["SPECIES_PIKACHU"]["branches"][0]["nodes"][0]["level"] -= 2
            json.dump(data, open(path, "w"))
            tt.compile_history(path, out, hist)
            text = open(out).read()
            self.assertIn("{SPECIES_PIKACHU, 2, 2, &sTalentHist0}", text)
            self.assertIn("gTalentTreeHistoryCount = 1;", text)


if __name__ == "__main__":
    unittest.main()

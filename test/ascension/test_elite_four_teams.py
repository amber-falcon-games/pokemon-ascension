"""F040d (D064): the Elite Four and Champion teams in src/data/trainers.party.

Six fully evolved Pokemon each, every one holding an item; the ace (the last) holds its Mega Stone
and no other does (one Mega per trainer per battle). Checked on the source file because the test
ROM does not carry the game's trainer data.
"""
import os
import re
import sys
import unittest

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
sys.path.insert(0, os.path.join(ROOT, "tools", "ascension"))
import talent_trees as tt  # noqa: E402

LEAGUE = ("SIDNEY", "PHOEBE", "GLACIA", "DRAKE", "WALLACE")


def party(trainer):
    text = open(os.path.join(ROOT, "src", "data", "trainers.party"), encoding="utf-8").read()
    block = re.search(r"=== TRAINER_%s ===\n(.*?)(?=\n=== TRAINER_)" % trainer, text, re.S).group(1)
    mons = []
    for chunk in block.split("\n\n")[1:]:
        first = chunk.strip().split("\n")[0]
        if not first:
            continue
        name, _, item = first.partition(" @ ")
        mons.append((name.strip(), item.strip()))
    return mons


def mega_stones():
    text = open(os.path.join(ROOT, "src", "data", "items.h"), encoding="utf-8").read()
    return set(re.findall(r'ITEM_NAME\("([^"]+)"\),\s*\n(?:\s*\.[^\n]*\n)*?\s*\.holdEffect = HOLD_EFFECT_MEGA_STONE', text))


def species_const(name):
    return "SPECIES_" + re.sub(r"[^A-Z0-9]+", "_", name.upper()).strip("_")


class EliteFourTeams(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.species = tt.parse_species()
        cls.stones = mega_stones()

    def test_six_fully_evolved_each_holding_an_item(self):
        for t in LEAGUE:
            mons = party(t)
            self.assertEqual(len(mons), 6, t)
            for name, item in mons:
                sp = species_const(name)
                self.assertIn(sp, self.species, (t, name))
                self.assertEqual(self.species[sp]["evolves_to"], [], (t, name, "can still evolve"))
                self.assertTrue(item, (t, name, "holds nothing"))

    def test_only_the_ace_holds_a_mega_stone(self):
        self.assertIn("Absolite", self.stones)
        for t in LEAGUE:
            held = [item in self.stones for _, item in party(t)]
            self.assertEqual(held, [False] * 5 + [True], t)

    def test_sidney_leads_with_omniyena(self):
        self.assertEqual(party("SIDNEY")[0][0], "Omniyena")


if __name__ == "__main__":
    unittest.main()

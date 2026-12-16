"""Tests for tools/ascension/save_compat/save_check.py (F059): summary parsing and release rules."""
import os
import struct
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "..", "..", "tools", "ascension", "save_compat"))
import save_check as sc  # noqa: E402


class SaveCheck(unittest.TestCase):
    def test_summary_layout_matches_the_game(self):
        # struct AscSaveCheck in src/ascension_progression.c: 92 bytes, party entries from offset 20.
        party = [(258 | (7 << 16), 236, 0x12345678)] + [(0, 0, 0)] * 5
        raw = struct.pack("<IHBBIHHI", sc.MAGIC, 2, 1, 0, 3000, 4, 0, 99) + b"".join(struct.pack("<III", *m) for m in party)
        self.assertEqual(len(raw), 92)
        s = sc.parse(raw)
        self.assertEqual(s["magic"], sc.MAGIC)
        self.assertEqual((s["talent_version"], s["party_count"], s["money"], s["pc_count"], s["pc_hash"]), (2, 1, 3000, 4, 99))
        self.assertEqual(s["party"], [(258, 7, 236, 0x12345678)])

    def test_releases_before_carry_forward_are_skipped(self):
        self.assertTrue(sc.too_old("v0.10.0"))
        self.assertFalse(sc.too_old("v0.11.0"))
        self.assertFalse(sc.too_old("v1.0.0"))
        self.assertFalse(sc.too_old("main"))        # branches and commits are always checked
        self.assertFalse(sc.too_old("c9ad620e82"))

    def test_summary_struct_size_in_source(self):
        src = open(os.path.join(sc.ROOT, "src", "ascension_progression.c")).read()
        self.assertIn("u32 party[PARTY_SIZE][3];", src)
        self.assertIn("0x31435341", src)


if __name__ == "__main__":
    unittest.main()

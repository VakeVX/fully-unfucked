# SPDX-License-Identifier: GPL-3.0-or-later
"""Unit tests for the diagnosis; no save, keys or Save Garage needed. Run: python -m unittest discover tests"""
import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
import unfuck as F  # noqa: E402

DHP, DHS, THIRD = 0xD9573744, 0xBF3459D5, 0x8DBD397B


class Classify(unittest.TestCase):
    def test_broken_save(self):  # as in the save this was found on: both variants live, both listed
        v, info = F.classify({DHP, DHS, F.TEAM_BUILDING}, set(), {"a28a5f4d": 256, "af46f8c6": 256}, {})
        self.assertEqual(v, F.DUPLICATE)
        self.assertEqual(info["active_variants"], sorted([DHP, DHS]))

    def test_untested_pair(self):
        v, _ = F.classify({DHS, THIRD}, set(), {}, {})
        self.assertEqual(v, F.DUPLICATE_UNTESTED)

    def test_single_variant(self):
        self.assertEqual(F.classify({DHS}, set(), {"af46f8c6": 256}, {})[0], F.SINGLE)

    def test_not_reached(self):
        self.assertEqual(F.classify(set(), set(), {}, {})[0], F.NOT_REACHED)

    def test_after_live_pass(self):  # the save the game wrote right after `flow pass D9573744`
        v, info = F.classify({F.TEAM_BUILDING}, {F.JOIN_NODE}, {"a28a5f4d": 256, "af46f8c6": 256}, {"a28a5f4d": 1})
        self.assertEqual(v, F.DONE)
        self.assertEqual(info["tidy"], [("mark-done", "a28a5f4d"), ("remove", "af46f8c6")])

    def test_played_normally(self):
        v, info = F.classify({F.TEAM_BUILDING}, {F.JOIN_NODE}, {"a28a5f4d": 384}, {"a28a5f4d": 1})
        self.assertEqual((v, info["tidy"]), (F.DONE, []))


class DropItem(unittest.TestCase):
    def test_middle_first_last_only(self):
        x = b'{"$data":"0xaf46f8c6"}'
        self.assertEqual(F._drop_item(b'[1,' + x + b',2]', x), b'[1,2]')
        self.assertEqual(F._drop_item(b'[' + x + b',2]', x), b'[2]')
        self.assertEqual(F._drop_item(b'[1,' + x + b']', x), b'[1]')
        self.assertEqual(F._drop_item(b'[' + x + b']', x), b'[]')
        self.assertEqual(F._drop_item(b'[' + x + b',1,' + x + b']', x, every=True), b'[1]')

    def test_missing(self):
        with self.assertRaises(F.Fail):
            F._drop_item(b'[1]', b'{"$data":"0xaf46f8c6"}')


if __name__ == "__main__":
    unittest.main()

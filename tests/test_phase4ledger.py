"""Критерий реестра должен отличать поля записи от возможного alias."""
import tempfile
import unittest
from pathlib import Path

from nfsre.phase4ledger import array_pairs, possible_byte_overlap, source_interiors


class ArrayLedgerTest(unittest.TestCase):
    def test_record_fields_are_not_byte_overlap(self):
        self.assertFalse(possible_byte_overlap(0x1000, 8, 4, 0x1004, 8, 4))
        rows = array_pairs([[0x1000, [8, 4, "w"], [0x4000]],
                            [0x1004, [8, 4, "f"], [0x4000]]],
                           {0x1000: "a", 0x1004: "b"})
        self.assertEqual(rows[0]["class_"], "record-envelope-only")
        self.assertEqual(rows[0]["count_end"], "unknown")

    def test_shifted_wide_access_overlaps(self):
        self.assertTrue(possible_byte_overlap(0x1000, 8, 8, 0x1004, 8, 4))

    def test_common_witness_required_and_period_boundary_excluded(self):
        names = {0x1000: "a", 0x1004: "b", 0x1008: "c"}
        rows = [[0x1000, [8, 4, "w"], [1]], [0x1004, [8, 4, "w"], [2]],
                [0x1008, [8, 4, "w"], [1]]]
        self.assertEqual(array_pairs(rows, names), [])

    def test_nonliteral_offsets_and_comments_not_guessed(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            folder = root / "src/game/audio"
            folder.mkdir(parents=True)
            (folder / "x.cpp").write_text("// NFS_AT(data_0090C8E0, 0x10)\n"
                "NFS_AT(data_0090C8E0, 0x10);\nNFS_AT(data_0090C8E0, index);\n")
            rows = source_interiors(root, {0x90c8e0: "data_0090C8E0", 0x90c8f0: "data_0090C8F0"})
            self.assertEqual(len(rows), 1)
            self.assertEqual(rows[0]["width_a"], "unknown")
            self.assertTrue(rows[0]["source"].endswith(":2"))


if __name__ == "__main__":
    unittest.main()

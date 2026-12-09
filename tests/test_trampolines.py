"""Compiled entry ownership must not depend on literal source addresses."""

import unittest
from pathlib import Path
from tempfile import TemporaryDirectory

from nfsre import trampolines


class EntryMarkerTest(unittest.TestCase):
    def test_absolute_markers_include_template_instantiations_only(self):
        entries, errors = trampolines.entry_markers(
            "00000000 a nfs_asm_entry:8875232\n"
            "00000000 a nfs_asm_entry:8902864\n"
            "00df4486 T nfs_code_8875232\n"
            "00df4500 T nfs_code_8902864\n"
            "00df4600 T nfs_code_8903000\n")
        self.assertEqual(entries, {8875232, 8902864})
        self.assertNotIn(8903000, entries)
        self.assertEqual(errors, [])

    def test_wrong_symbol_kind_value_and_unexpanded_operand_are_rejected(self):
        for marker in ("00000000 T nfs_asm_entry:8875232",
                       "00000001 a nfs_asm_entry:8875232",
                       "00000000 a nfs_asm_entry:%c[action]"):
            with self.subTest(marker=marker):
                entries, errors = trampolines.entry_markers(marker)
                self.assertEqual(entries, set())
                self.assertEqual(len(errors), 1)


class ImportAdapterTest(unittest.TestCase):
    def test_adapter_requires_original_identity_and_exact_named_cell(self):
        class Original:
            def imports(self):
                return [(0x8901C4, "KERNEL32.dll", "ExitProcess")]

        with TemporaryDirectory() as directory:
            table = Path(directory) / "imports.txt"
            table.write_text("0x008901c4 KERNEL32.dll ExitProcess _nfs_exit_slot\n")
            slots, errors = trampolines.mapped_import_slots(
                Original(), {"_nfs_exit_slot": 0x12ABD14}, table)
            self.assertEqual(slots, {0x8901C4: 0x12ABD14})
            self.assertEqual(errors, [])
            slots, errors = trampolines.mapped_import_slots(Original(), {}, table)
            self.assertEqual(slots, {})
            self.assertEqual(len(errors), 1)
            for identity in ("KERNEL32.dll ExitThread", "OTHER.dll ExitProcess"):
                table.write_text(f"0x008901c4 {identity} _nfs_exit_slot\n")
                slots, errors = trampolines.mapped_import_slots(
                    Original(), {"_nfs_exit_slot": 0x12ABD14}, table)
                self.assertEqual(slots, {})
                self.assertEqual(len(errors), 1)


if __name__ == "__main__":
    unittest.main()

"""CopyBox array offsets must resolve with the packed source layout."""
import unittest
from unittest import mock

from nfsre import srcview


class CopyBoxOffsetTest(unittest.TestCase):
    def test_actual_wrapper_offsets_resolve(self):
        cases = (
            ("bss_0092CD18", "Bss_0092CD18", "v[0].field_00.field_04", "0x0092cd1cu"),
            ("bss_0092CD18", "Bss_0092CD18", "v[9].field_00.field_04", "0x0092d07cu"),
            ("bss_0092CD18", "Bss_0092CD18", "v[9].field_00.vtable_00", "0x0092d078u"),
            ("bss_0092D848", "Bss_0092D848", "v[2].field_00.field_0C", "0x0092d8b4u"),
        )
        for label, typ, path, expected in cases:
            expression = f"__builtin_offsetof(::nfs::CopyBox<::nfs::copy::{typ}>, {path})"
            with self.subTest(expression=expression):
                self.assertEqual(srcview.unwrap(f"NFS_AT({label}, {expression})"), expected)

    def test_decimal_octal_and_hex_indices_agree(self):
        for spelling in ("9", "011", "0x9"):
            expr = ("NFS_AT(bss_0092CD18, "
                    "__builtin_offsetof(::nfs::CopyBox<::nfs::copy::Bss_0092CD18>, "
                    f"v[{spelling}].field_00.field_04))")
            self.assertEqual(srcview.unwrap(expr), "0x0092d07cu")

    def test_invalid_or_unverified_forms_are_rejected(self):
        expressions = (
            "NFS_AT(bss_0092CD18, __builtin_offsetof(::nfs::CopyBox<::nfs::copy::Unknown>, v[0].field_00.field_04))",
            "NFS_AT(bss_0092CD18, __builtin_offsetof(::nfs::CopyBox<int>, v[0].field_00.field_04))",
            "NFS_AT(bss_0092CD18, __builtin_offsetof(::nfs::CopyBox<::nfs::copy::Bss_0092CD18>, v.field_00.field_04))",
            "NFS_AT(bss_0092CD18, __builtin_offsetof(::nfs::CopyBox<::nfs::copy::Bss_0092CD18>, x[0].field_00.field_04))",
            "NFS_AT(bss_0092CD18, __builtin_offsetof(::nfs::CopyBox<::nfs::copy::Bss_0092CD18>, v[10].field_00.field_04))",
            "NFS_AT(bss_0092CD18, __builtin_offsetof(::nfs::CopyBox<::nfs::copy::Bss_0092CD18>, v[08].field_00.field_04))",
            "NFS_AT(bss_0092CD18, __builtin_offsetof(::nfs::CopyBox<::nfs::copy::Bss_0092CD18>, v[-1].field_00.field_04))",
            "NFS_AT(bss_0092CD18, __builtin_offsetof(::nfs::CopyBox<::nfs::copy::Bss_0092CD18>, v[0].missing_10))",
            "NFS_AT(bss_0092CD18, __builtin_offsetof(::nfs::CopyBox<::nfs::copy::Bss_0092CD18[10]>, v[0].field_00.field_04))",
        )
        for expr in expressions:
            with self.subTest(expr=expr):
                try:
                    result = srcview.unwrap(expr)
                except ValueError:
                    continue
                self.assertEqual(result, expr)

        packed = srcview._map()
        with mock.patch.object(packed, "_offset_unknown",
                               set(packed._offset_unknown) | {"Bss_0092CD18_00"}):
            with self.assertRaisesRegex(ValueError, "Unverified packed copy layout"):
                srcview.unwrap(expressions[0].replace("Unknown", "Bss_0092CD18"))


if __name__ == "__main__":
    unittest.main()

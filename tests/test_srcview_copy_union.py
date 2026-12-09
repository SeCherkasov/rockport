"""Packed copy unions must expose overlapping views at their compiled offsets."""

import tempfile
import unittest
from pathlib import Path
from unittest import mock

from nfsre import srcview


def copy_from(text):
    with tempfile.TemporaryDirectory() as temporary:
        root = Path(temporary)
        owner = root / "game/example/original_data"
        owner.mkdir(parents=True)
        (owner / "objects.h").write_text(text)
        with mock.patch.object(srcview, "_SRC", root):
            return srcview._Copy()


class CopyUnionTest(unittest.TestCase):
    def setUp(self):
        self.copy = srcview._Copy()


    def test_actual_packed_views_preserve_raw_and_word_offsets(self):
        self.assertEqual(self.copy.size("Bss_0091C2B8"), 64)
        for path, expected in ((".unk_00", (0, "uint32_t")),
                               (".unk_04[0]", (4, "uint8_t")),
                               (".wide_prefix[7]", (14, "uint16_t")),
                               (".unk_20[0]", (32, "uint8_t"))):
            self.assertEqual(self.copy.member("bss_0091C2B8", path), expected)
        with mock.patch.object(srcview, "_copy", self.copy):
            self.assertEqual(srcview.unwrap("NFS_OBJ(bss_0091C2B8, .wide_prefix[7])"),
                             "Global<unsigned short>(0x0091c2c6u)")

    def test_empty_or_unsupported_packed_view_is_rejected(self):
        for member in ("", "uint32_t bits : 4;", "uint32_t a, b;",
                       "uint32_t words[2][3];"):
            with self.subTest(member=member), self.assertRaises(ValueError):
                copy_from("union __attribute__((packed)) Views {\n"
                          "    struct __attribute__((packed)) {\n        "
                          + member + "\n    };\n};\n")

    def test_named_union_has_both_types_at_zero(self):
        self.assertEqual(self.copy.size("Bss_0091CA9C"), 4)
        self.assertEqual(self.copy.member("bss_0091CA9C", ".value"), (0, "uint32_t"))
        self.assertEqual(self.copy.member("bss_0091CA9C", ".prefix"), (0, "char"))
        with mock.patch.object(srcview, "_copy", self.copy):
            self.assertEqual(srcview.unwrap("NFS_OBJ(bss_0091CA9C, .value)"),
                             "Global<unsigned>(0x0091ca9cu)")
            self.assertEqual(srcview.unwrap("NFS_OBJ(bss_0091CA9C, .prefix)"),
                             "Global<char>(0x0091ca9cu)")

    def test_union_in_middle_and_nested_paths_advance_by_maximum(self):
        copy = copy_from("""struct __attribute__((packed)) Element {
    uint8_t byte;
    uint16_t word;
};
union __attribute__((packed)) Value {
    uint32_t value;
    char prefix;
};
struct __attribute__((packed)) Container {
    uint8_t before;
    union {
        Element elements[2];
        Value named;
        union {
            uint32_t wide;
            uint8_t narrow;
        };
    };
    uint16_t after;
};
extern Container object __asm__("object");
inline constexpr unsigned object = 0x00900000u;
""")
        self.assertEqual(copy.size("Container"), 9)
        self.assertEqual(copy.member("object", ".elements[1].word"), (5, "uint16_t"))
        self.assertEqual(copy.member("object", ".named.prefix"), (1, "char"))
        self.assertEqual(copy.member("object", ".narrow"), (1, "uint8_t"))
        self.assertEqual(copy.member("object", ".after"), (7, "uint16_t"))
        with mock.patch.object(srcview, "_copy", copy):
            self.assertEqual(srcview.unwrap("NFS_OBJ(object, .elements[1].word)"),
                             "Global<unsigned short>(0x00900005u)")

    def test_unsupported_union_members_are_rejected(self):
        for member in ("uint32_t bits : 4;", "uint32_t values[2][3];",
                       "struct { uint32_t value; };", "union Other {",
                       "uint32_t a, b;", ""):
            with self.subTest(member=member), self.assertRaises(ValueError):
                copy_from("union __attribute__((packed)) Unsupported {\n    "
                          + member + "\n};\n")

    def test_hex_extents_in_fields_typedefs_and_extern_arrays(self):
        copy = copy_from("""struct __attribute__((packed)) Cell {
    uint32_t field_00;
    uint8_t unk_04[0x0C];
};
struct __attribute__((packed)) Wide {
    Cell field_00;
    uint8_t unk_10[0x50];
};
struct __attribute__((packed)) Narrow {
    Cell field_00;
    uint8_t unk_10[0X20];
};
using WideArray = Wide[0xA];
extern WideArray wide __asm__("wide");
extern Narrow narrow[0x3] __asm__("narrow");
inline constexpr unsigned wide = 0x0092CD18u;
inline constexpr unsigned narrow = 0x0092D848u;
""")
        self.assertEqual(copy.size("WideArray"), 0x3C0)
        self.assertEqual(copy.size("Narrow"), 0x30)
        self.assertEqual(copy.member("wide", "[4].field_00.field_00"),
                         (0x180, "uint32_t"))
        self.assertEqual(copy.member("narrow", "[1].field_00.field_00"),
                         (0x30, "uint32_t"))
        with mock.patch.object(srcview, "_copy", copy):
            self.assertEqual(srcview.unwrap("NFS_OBJ(wide, [4].field_00.field_00)"),
                             "Global<unsigned>(0x0092ce98u)")
            self.assertEqual(srcview.unwrap("NFS_OBJ(narrow, [1].field_00.field_00)"),
                             "Global<unsigned>(0x0092d878u)")

    def test_octal_counts_and_indices_match_cpp_literals(self):
        copy = copy_from("""struct __attribute__((packed)) Element {
    uint32_t value;
    uint8_t pad[010];
};
using Elements = Element[010];
struct __attribute__((packed)) Container {
    Element elements[020];
};
extern Container object __asm__("object");
extern Element standalone[010] __asm__("standalone");
inline constexpr unsigned object = 0x00900000u;
""")
        self.assertEqual(copy.size("Element"), 12)
        self.assertEqual(copy.size("Elements"), 96)
        self.assertEqual(copy.objects["standalone"], ("Element", 8))
        self.assertEqual(copy.member("object", ".elements[010].value"),
                         (96, "uint32_t"))
        self.assertEqual(copy.offset("Container", "elements[010].value"), 96)
        with mock.patch.object(srcview, "_copy", copy):
            self.assertEqual(srcview.unwrap("NFS_OBJ(object, .elements[010].value)"),
                             "Global<unsigned>(0x00900060u)")
            for expression in (
                    "NFS_AT(object, __builtin_offsetof(::nfs::copy::Container, elements[010].value))",
                    "NFS_AT(object)+__builtin_offsetof(::nfs::copy::Container, elements[010].value)"):
                self.assertEqual(srcview.unwrap(expression), "0x00900060u")
        for literal in ("08", "09", "018", "019"):
            with self.subTest(literal=literal):
                with self.assertRaises(ValueError):
                    srcview._extent(literal)
                with self.assertRaises(ValueError):
                    copy.member("object", ".elements[" + literal + "].value")
                with self.assertRaises(ValueError):
                    copy.offset("Container", "elements[" + literal + "].value")



if __name__ == "__main__":
    unittest.main()

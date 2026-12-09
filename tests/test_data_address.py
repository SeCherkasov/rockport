"""Recognize historical numeric aliases without resolving them in the build."""

import subprocess
import tempfile
import unittest
from pathlib import Path

from nfsre import datanames


ROOT = Path(__file__).resolve().parents[1]


class DirectDataAddressTest(unittest.TestCase):
    def test_pe_layout_generator_does_not_resolve_numeric_symbols(self):
        with tempfile.TemporaryDirectory() as temporary:
            folder = Path(temporary)
            source = folder / "addresses.cpp"
            obj = folder / "addresses.obj"
            archive = folder / "addresses.a"
            script = folder / "names.ld"
            source.write_text(
                "namespace nfs { template<unsigned A> extern char data_address[]; }\n"
                "extern \"C\" unsigned string_address() { return "
                "reinterpret_cast<unsigned>(nfs::data_address<0x00890F10u>); }\n"
            )
            subprocess.run(["i686-w64-mingw32-g++", "-std=c++20", "-O2",
                            "-c", str(source), "-o", str(obj)], check=True)
            subprocess.run(["i686-w64-mingw32-ar", "rcs", str(archive),
                            str(obj)], check=True)

            asm, direct = datanames.wanted_symbols(archive)
            self.assertEqual(asm, set())
            self.assertEqual(direct, {0x00890F10})
            self.assertEqual(datanames.main([
                "datanames", str(ROOT / "src"), str(script)]), 0)
            lines = script.read_text()
            self.assertIn("ASSERT(", lines)
            self.assertNotIn("PROVIDE(", lines)


if __name__ == "__main__":
    unittest.main()

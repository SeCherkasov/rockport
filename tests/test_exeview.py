"""Address labels used to restore original addresses in the checking view."""

import unittest

from nfsre import exeview


class ExeViewAddressNameTest(unittest.TestCase):
    def test_group_anchor_and_existing_alias_names_resolve_original_addresses(self):
        for symbol, expected in (
                ("group_009076C0", 0x009076C0),
                ("data_009076D4", 0x009076D4),
                ("rdata_0089ABCD", 0x0089ABCD),
                ("bss_009203C8", 0x009203C8)):
            with self.subTest(symbol=symbol):
                self.assertIsNotNone(exeview._NAME.match(symbol))
                self.assertEqual(exeview._original(symbol), expected)


if __name__ == "__main__":
    unittest.main()

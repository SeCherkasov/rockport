"""The direct-object pilot must remain visible to source-based checks."""

import unittest

from nfsre.srcview import unwrap


class DirectObjectTest(unittest.TestCase):
    def test_pilot_keeps_the_original_address_and_type(self):
        old = unwrap("NFS_OBJ(bss_00925960)")
        direct = unwrap("NFS_OBJ_DIRECT(bss_00925960)")
        self.assertEqual(old, "Global<float>(0x00925960u)")
        self.assertEqual(direct, old)


if __name__ == "__main__":
    unittest.main()

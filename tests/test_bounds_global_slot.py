"""Доказанный store/reload абсолютного слота и контрасты потери связи."""
import unittest

from nfsre import bounds


class GlobalSlotTests(unittest.TestCase):
    def extent(self, instructions):
        stream = [(0x1000 + i, m, o) for i, (m, o) in enumerate(instructions)]
        return bounds.extent(bounds.ModuleSource({'body': stream}), 0x1000)

    def steps(self, instructions):
        machine = bounds._Machine(bounds.Source())
        regs, nums, slots = {'ecx': 0}, {}, {}
        for m, o in instructions:
            machine._step(m, o, regs, nums, 0, slots=slots)
        return machine.finish(), regs, slots

    def test_original_arena_reload_and_boundary_contrast(self):
        # Original 81e994 store, 81e9d7 reload, 81e9dd final DWORD store.
        prefix = [('mov', 'DWORD PTR ds:0x9c21fc,ecx'),
                  ('mov', 'DWORD PTR [ecx+0x8],eax'),
                  ('mov', 'edx,DWORD PTR ds:0x9c21fc'),
                  ('mov', 'DWORD PTR [edx+0xc],eax'),
                  ('mov', 'ecx,DWORD PTR ds:0x9c21fc')]
        self.assertEqual(self.extent(prefix + [
            ('mov', 'DWORD PTR [ecx+0x10],eax')]).furthest, 0x14)
        self.assertEqual(self.extent(prefix + [
            ('mov', 'DWORD PTR [ecx+0x14],eax')]).furthest, 0x18)

    def test_offset_and_bracket_spelling(self):
        out, regs, _ = self.steps([
            ('lea', 'eax,[ecx+0x8]'),
            ('mov', 'DWORD PTR [0x9c21fc],eax'),
            ('mov', 'edx,DWORD PTR [0x9c21fc]'),
            ('mov', 'DWORD PTR [edx+0x10],0')])
        self.assertEqual(regs.get('edx'), 8)
        self.assertEqual(out.furthest, 0x1c)

    def test_implicit_dword_accumulator_store(self):
        # Objdump omits DWORD PTR for A3 (rounded ArenaInit, 0x00bd738c).
        out, regs, _ = self.steps([
            ('mov', 'eax,ecx'),
            ('mov', 'ds:0x9c21fc,eax'),
            ('mov', 'edx,DWORD PTR ds:0x9c21fc'),
            ('mov', 'DWORD PTR [edx+0x10],0')])
        self.assertEqual(out.furthest, 0x14)

    def test_implicit_dword_accumulator_load(self):
        out, regs, _ = self.steps([
            ('mov', 'DWORD PTR ds:0x9c21fc,ecx'),
            ('mov', 'eax,ds:0x9c21fc'),
            ('mov', 'DWORD PTR [eax+0x10],0')])
        self.assertEqual(out.furthest, 0x14)

    def test_initial_global_value_is_unknown(self):
        out, regs, _ = self.steps([
            ('mov', 'edx,DWORD PTR ds:0x9c21fc'),
            ('mov', 'DWORD PTR [edx+0x10],0')])
        self.assertNotIn('edx', regs)
        self.assertIsNone(out.furthest)

    def test_overwrites_invalidate_alias(self):
        writes = [
            ('mov', 'DWORD PTR ds:0x9c21fc,0'),
            ('mov', 'DWORD PTR ds:0x9c21fc,eax'),
            ('mov', 'BYTE PTR ds:0x9c21fd,0'),
            ('mov', 'WORD PTR ds:0x9c21fb,0'),
            ('add', 'DWORD PTR ds:0x9c21fc,4'),
            ('mov', 'DWORD PTR [edx],eax'),
            ('mov', 'DWORD PTR fs:[edx],eax'),
            ('call', 'eax'),
            ('rep', 'stos DWORD PTR es:[edi],eax'),
        ]
        for instruction in writes:
            with self.subTest(instruction=instruction):
                out, regs, _ = self.steps([
                    ('mov', 'DWORD PTR ds:0x9c21fc,ecx'), instruction,
                    ('mov', 'edx,DWORD PTR ds:0x9c21fc'),
                    ('mov', 'DWORD PTR [edx+0x10],0')])
                self.assertNotIn('edx', regs)
                self.assertIsNone(out.furthest)

    def test_bare_byte_store_invalidates_alias(self):
        # A2 uses bare ds:absolute with AL: this is a byte overwrite, not
        # a DWORD pointer store, and must invalidate the previously saved base.
        out, regs, _ = self.steps([
            ('mov', 'DWORD PTR ds:0x9c21fc,ecx'),
            ('mov', 'ds:0x9c21fc,al'),
            ('mov', 'edx,DWORD PTR ds:0x9c21fc'),
            ('mov', 'DWORD PTR [edx+0x10],0')])
        self.assertNotIn('edx', regs)
        self.assertIsNone(out.furthest)

    def test_numeric_indirect_overlap_invalidates(self):
        out, regs, _ = self.steps([
            ('mov', 'DWORD PTR ds:0x9c21fc,ecx'),
            ('mov', 'eax,0x9c21fd'),
            ('mov', 'BYTE PTR [eax],0'),
            ('mov', 'edx,DWORD PTR ds:0x9c21fc')])
        self.assertNotIn('edx', regs)

    def test_nonoverlap_preserves_alias(self):
        out, regs, _ = self.steps([
            ('mov', 'DWORD PTR ds:0x9c21fc,ecx'),
            ('mov', 'DWORD PTR ds:0x9c2200,0'),
            ('mov', 'edx,DWORD PTR ds:0x9c21fc'),
            ('mov', 'DWORD PTR [edx+0x10],0')])
        self.assertEqual(out.furthest, 0x14)

    def test_non_dword_store_and_load_do_not_create_alias(self):
        for store, load in [('WORD', 'DWORD'), ('DWORD', 'WORD')]:
            with self.subTest(store=store, load=load):
                out, regs, _ = self.steps([
                    ('mov', f'{store} PTR ds:0x9c21fc,ecx'),
                    ('mov', f'edx,{load} PTR ds:0x9c21fc'),
                    ('mov', 'DWORD PTR [edx+0x10],0')])
                self.assertNotIn('edx', regs)
                self.assertIsNone(out.furthest)

    def test_path_key_contains_absolute_aliases_only(self):
        self.assertNotEqual(bounds._mark(1, {'ecx': 0}, {('absolute', 0x9000): 0}),
                            bounds._mark(1, {'ecx': 0}, {('absolute', 0x9000): 16}))
        self.assertEqual(bounds._mark(1, {'ecx': 0}, {('esp', 4): 0}),
                         bounds._mark(1, {'ecx': 0}, {('esp', 4): 16}))

    def test_branch_aliases_remain_separate(self):
        out = self.extent([
            ('mov', 'ebx,ecx'),
            ('jne', '0x1007'),
            ('mov', 'DWORD PTR ds:0x9000,ebx'),
            ('jne', '0x100d'),
            ('ret', ''), ('nop', ''), ('nop', ''),
            ('lea', 'ebx,[ecx+0x10]'),
            ('mov', 'DWORD PTR ds:0x9000,ebx'),
            ('mov', 'ebx,ecx'),
            ('jne', '0x100d'),
            ('ret', ''), ('nop', ''),
            ('mov', 'eax,DWORD PTR ds:0x9000'),
            ('mov', 'DWORD PTR [eax+0x4],0'),
            ('ret', '')])
        self.assertEqual(out.furthest, 0x18)
        self.assertFalse(out.overflow)

    def test_branch_store_does_not_leak_to_other_path(self):
        out = self.extent([
            ('jne', '0x1004'),
            ('mov', 'DWORD PTR ds:0x9000,ecx'),
            ('ret', ''), ('nop', ''),
            ('mov', 'eax,DWORD PTR ds:0x9000'),
            ('mov', 'DWORD PTR [eax+0x40],0'),
            ('ret', '')])
        self.assertIsNone(out.furthest)


if __name__ == '__main__':
    unittest.main()

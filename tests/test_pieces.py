"""Bounded machine equivalence for internal entries, imports and switch data."""

import unittest
from unittest.mock import patch

from nfsre import pieces
from nfsre.disasm import Insn


class Image:
    def __init__(self, instructions=(), imports=(), memory=None):
        self.instructions = {i.va: i for i in instructions}
        self.slots = imports
        self.memory = memory or {}
        self.code = True

    def imports(self):
        return self.slots

    def read(self, va, size):
        try:
            return bytes(self.memory[va + k] for k in range(size))
        except KeyError:
            return None

    def u32(self, va):
        word = self.read(va, 4)
        return None if word is None else int.from_bytes(word, 'little')

    def is_code(self, va):
        return self.code and (va in self.memory or va in self.instructions)


def ins(va, size, mnemonic, operands=''):
    return Insn(va, size, mnemonic, operands, f'{mnemonic} {operands}'.strip())


def decode(image, start, end):
    return [i for at, i in image.instructions.items() if start <= at < end]


def put(memory, at, value):
    memory.update({at + k: b for k, b in enumerate(value)})


class InternalEntryTest(unittest.TestCase):
    def setUp(self):
        self.decoder = patch('nfsre.pieces.disassemble', side_effect=decode)
        self.decoder.start()
        self.addCleanup(self.decoder.stop)

    def check(self, original, built, names=None, **kwargs):
        return pieces.check_entries(original, built, names or {0x400000: 0xB00000},
                                    {0x400000}, **kwargs)

    def imports(self, target='MultiByteToWideChar', dll='KERNEL32.dll'):
        original = Image([ins(0x400000, 6, 'call', 'DWORD PTR ds:0x8900fc'),
                          ins(0x400006, 1, 'ret')],
                         [(0x8900FC, 'KERNEL32.dll', 'MultiByteToWideChar')])
        built = Image([ins(0xB00000, 6, 'call', 'DWORD PTR ds:0xb01000'),
                       ins(0xB00006, 1, 'ret')], [(0xB01000, dll, target)])
        return original, built

    def test_same_import_identity_at_different_slot(self):
        original, built = self.imports(dll='kernel32.DLL')
        report = self.check(original, built)
        self.assertEqual([], report.wrong)
        self.assertEqual({(0x400000, 0xB00000, 0x8900FC, 0xB01000)}, report.imports)

    def test_different_function_or_dll_is_rejected_even_with_data_mapping(self):
        for dll, target in [('KERNEL32.dll', 'WideCharToMultiByte'),
                            ('OTHER.dll', 'MultiByteToWideChar')]:
            with self.subTest(dll=dll, target=target):
                original, built = self.imports(target, dll)
                report = self.check(original, built,
                                    data=lambda at: 0xB01000 if at == 0x8900FC else at)
                self.assertIn('0x00400000', report.wrong[0])

    def test_import_ordinal_is_exact(self):
        original, built = self.imports('#42')
        original.slots = [(0x8900FC, 'KERNEL32.dll', '#42')]
        self.assertEqual([], self.check(original, built).wrong)
        built.slots = [(0xB01000, 'KERNEL32.dll', '#43')]
        self.assertTrue(self.check(original, built).wrong)

    def test_exact_adapter_cell_without_pe_import(self):
        original, built = self.imports()
        built.slots = []
        self.assertTrue(self.check(original, built).wrong)
        self.assertEqual([], self.check(original, built,
                                      import_slots={0x8900FC: 0xB01000}).wrong)
        self.assertTrue(self.check(original, built,
                                   import_slots={0x8900FC: 0xB01004}).wrong)

    def test_import_call_and_jump_remain_different(self):
        original, built = self.imports()
        built.instructions[0xB00000].mnem = 'jmp'
        self.assertTrue(self.check(original, built).wrong)

    def test_different_named_code_call_is_rejected(self):
        original = Image([ins(0x400000, 5, 'call', '0x400100'),
                          ins(0x400005, 1, 'ret')])
        built = Image([ins(0xB00000, 5, 'call', '0xb00108'),
                       ins(0xB00005, 1, 'ret')])
        report = self.check(original, built,
                            names={0x400000: 0xB00000, 0x400100: 0xB00100,
                                   0x400108: 0xB00108})
        self.assertIn('call 0x00400100 -- у нас call 0x00b00108', report.wrong[0])

    def test_removed_trap_remains_a_real_mismatch(self):
        original = Image([ins(0x400000, 1, 'int3')])
        built = Image([ins(0xB00000, 5, 'mov', 'eax,0x12345678')])
        report = self.check(original, built)
        self.assertIn('int3 -- у нас mov', report.wrong[0])

    def table(self, byte_map=True):
        images = []
        for base in [0x400000, 0xB00000]:
            instructions = [ins(base, 3, 'cmp', 'DWORD PTR [ebp-0x5c],0x3'),
                            ins(base + 3, 2, 'ja', hex(base + 0xF0)),
                            ins(base + 5, 3, 'mov', 'ecx,DWORD PTR [ebp-0x5c]')]
            memory = {}
            if byte_map:
                instructions += [ins(base + 8, 7, 'movzx', f'edx,BYTE PTR [ecx+{hex(base + 0x100)}]'),
                                 ins(base + 15, 7, 'jmp', f'DWORD PTR [edx*4+{hex(base + 0x110)}]')]
                put(memory, base + 0x100, bytes([0, 1, 0, 1]))
                branches = 2
            else:
                instructions += [ins(base + 8, 7, 'jmp', f'DWORD PTR [ecx*4+{hex(base + 0x110)}]')]
                branches = 4
            for k in range(branches):
                put(memory, base + 0x110 + 4 * k, (base + 0x30 + 8 * k).to_bytes(4, 'little'))
                instructions += [ins(base + 0x30 + 8 * k, 5, 'mov', f'eax,0x{k + 1:x}'),
                                 ins(base + 0x35 + 8 * k, 1, 'ret')]
            instructions += [ins(base + 0xF0, 1, 'ret')]
            images.append(Image(instructions, memory=memory))
        return images

    def test_bounded_byte_map_and_all_branches_are_verified(self):
        original, built = self.table()
        report = self.check(original, built)
        self.assertEqual([], report.wrong)
        self.assertEqual({(0x400100, 0xB00100, 4), (0x400110, 0xB00110, 2)}, report.tables)
        built.instructions[0xB00038].ops = 'eax,0x3'
        self.assertIn('(0x00400038)', self.check(original, built).wrong[0])

    def test_corrupt_byte_map_is_rejected(self):
        original, built = self.table()
        built.memory[0xB00102] = 1
        self.assertIn('byte-таблица', self.check(original, built).wrong[0])

    def test_missing_bound_or_different_limit_is_rejected(self):
        original, built = self.table()
        built.instructions[0xB00000].ops = 'DWORD PTR [ebp-0x5c],0x4'
        self.assertIn('(0x00400000)', self.check(original, built).wrong[0])
        report = pieces.check_entries(original, built, {0x400008: 0xB00008}, {0x400008})
        self.assertIn('(0x00400008)', report.wrong[0])

    def test_taken_bound_branch_cannot_enter_the_same_table(self):
        original, built = self.table()
        original.instructions[0x400003].ops = '0x400005'
        built.instructions[0xB00003].ops = '0xb00005'
        self.assertIn('(0x00400008)', self.check(original, built).wrong[0])

    def test_signed_comparison_is_not_an_unsigned_table_bound(self):
        original, built = self.table()
        original.instructions[0x400003].mnem = 'jg'
        built.instructions[0xB00003].mnem = 'jg'
        self.assertIn('(0x00400008)', self.check(original, built).wrong[0])

    def test_pointer_switch_without_byte_map_verifies_all_branches(self):
        original, built = self.table(False)
        self.assertEqual([], self.check(original, built).wrong)
        built.instructions[0xB00048].ops = 'eax,0x9'
        self.assertIn('(0x00400048)', self.check(original, built).wrong[0])

    def test_named_switch_target_cannot_be_redirected(self):
        original, built = self.table()
        built.instructions[0xB00080] = ins(0xB00080, 1, 'ret')
        put(built.memory, 0xB00110, (0xB00080).to_bytes(4, 'little'))
        report = self.check(original, built,
                            names={0x400000: 0xB00000, 0x400030: 0xB00030})
        self.assertIn('другое имя кода', report.wrong[0])

    def test_non_code_table_is_rejected(self):
        original, built = self.table()
        built.code = False
        self.assertIn('вне кода', self.check(original, built).wrong[0])

    def test_switch_pointer_to_data_is_rejected(self):
        original, built = self.table()
        put(built.memory, 0xB00110, (0xB10000).to_bytes(4, 'little'))
        self.assertIn('не указывает в код', self.check(original, built).wrong[0])

    def test_other_data_address_and_plain_immediate_remain_rejected(self):
        for original_ops, built_ops in [('eax,DWORD PTR ds:0x890300', 'eax,DWORD PTR ds:0xb01000'),
                                        ('eax,0x52', 'eax,0x53')]:
            with self.subTest(original_ops=original_ops):
                original = Image([ins(0x400000, 5, 'mov', original_ops)])
                built = Image([ins(0xB00000, 5, 'mov', built_ops)])
                self.assertTrue(self.check(original, built).wrong)


if __name__ == '__main__':
    unittest.main()

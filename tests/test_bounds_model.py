"""Контрасты конечного индекса и LEA в модели границ записи."""
import unittest

from nfsre import bounds


class BoundsModelTests(unittest.TestCase):
    def step(self, instructions, regs=None, nums=None):
        m = bounds._Machine(bounds.Source())
        regs = dict(regs or {})
        nums = dict(nums or {})
        for mnemonic, operands in instructions:
            m._step(mnemonic, operands, regs, nums, 0)
        return m.finish(), regs, nums

    def test_original_403023_known_lea_and_indexed_store(self):
        # Original LEA operands at 403023/403026, followed by a controlled
        # write. The original accessor itself only returns this address.
        out, regs, nums = self.step([
            ('lea', 'eax,[ecx+ecx*2]'),
            ('lea', 'eax,[esi+eax*8+0x8]'),
            ('mov', 'DWORD PTR [eax],0x0'),
        ], {'esi': 0}, {'ecx': 2})
        self.assertEqual(out.furthest, 60)
        self.assertEqual(out.reach, 60)
        self.assertTrue(out.usable)
        self.assertEqual(regs['eax'], 56)

    def test_zero_index_read_is_reach_only(self):
        out, _, _ = self.step([
            ('mov', 'eax,DWORD PTR [esi+ecx*4+0x10]'),
        ], {'esi': 0}, {'ecx': 0})
        self.assertEqual(out.reach, 20)
        self.assertIsNone(out.furthest)
        self.assertFalse(out.touched)
        self.assertFalse(out.indexed)

    def test_zero_index_write_is_not_lost(self):
        out, _, _ = self.step([
            ('mov', 'DWORD PTR [esi+ecx*4+0x10],eax'),
        ], {'esi': 0}, {'ecx': 0})
        self.assertEqual(out.furthest, 20)
        self.assertTrue(out.usable)

    def test_unknown_index_stays_debt(self):
        out, _, _ = self.step([
            ('mov', 'DWORD PTR [esi+ecx*4+0x10],eax'),
        ], {'esi': 0})
        self.assertTrue(out.indexed)
        self.assertIsNone(out.furthest)

    def test_unknown_index_read_is_not_write(self):
        out, _, _ = self.step([
            ('mov', 'eax,DWORD PTR [esi+ecx*4+0x10]'),
        ], {'esi': 0})
        self.assertFalse(out.touched)
        self.assertFalse(out.indexed)

    def test_existing_unindexed_base_lea(self):
        out, regs, _ = self.step([
            ('lea', 'eax,[esi+0x10]'),
            ('mov', 'DWORD PTR [eax],0'),
        ], {'esi': 4})
        self.assertEqual(out.furthest, 24)
        self.assertEqual(regs['eax'], 20)

    def test_double_object_base_is_not_numeric_index(self):
        out, regs, _ = self.step([('lea', 'eax,[esi+esi*2]')], {'esi': 0})
        self.assertNotIn('eax', regs)
        self.assertIsNone(out.reach)

    def test_negative_index_uses_32_bit_effective_offset(self):
        out, _, _ = self.step([
            ('mov', 'DWORD PTR [esi+ecx*4+0x10],eax'),
        ], {'esi': 0}, {'ecx': 0xffffffff})
        self.assertEqual(out.furthest, 16)

    def test_numeric_lea_keeps_flags_and_wraps(self):
        out, _, nums = self.step([
            ('lea', 'eax,[ecx+ecx*2+0x8]'),
        ], nums={'ecx': 0xffffffff})
        self.assertEqual(nums.get('eax'), 5)
        self.assertFalse(out.touched)


    def extent(self, entry, code, allow_acyclic_backedge=False):
        class Source(bounds.Source):
            def body(self, addr):
                return bounds.Body(entry, code) if addr == entry else None
        return bounds.extent(Source(), entry,
                             allow_acyclic_backedge=allow_acyclic_backedge)

    def test_counted_loop_stays_index_debt(self):
        out = self.extent(0x9000, {
            0x9000: ('mov', 'esi,ecx', 0x9001),
            0x9001: ('mov', 'edx,3', 0x9002),
            0x9002: ('mov', 'DWORD PTR [esi+edx*4],eax', 0x9003),
            0x9003: ('dec', 'edx', 0x9004),
            0x9004: ('jnz', '0x9002', 0x9005),
            0x9005: ('ret', '', -1),
        })
        self.assertTrue(out.indexed)
        self.assertFalse(out.usable)

    def test_backward_jump_to_earlier_exit_is_not_a_loop(self):
        # 0x7c4be9 jumps back to a block whose exits both bypass that branch.
        code = {
            0x7c4b80: ('mov', 'esi,ecx', 0x7c4b81),
            0x7c4b81: ('mov', 'eax,DWORD PTR [esi+0x10]', 0x7c4b82),
            0x7c4b82: ('jmp', '0x7c4bdf', 0x7c4ba3),
            0x7c4ba3: ('mov', 'ecx,DWORD PTR [eax]', 0x7c4ba7),
            0x7c4ba7: ('jmp', '0x7c4bf3', 0x7c4bdf),
            0x7c4bdf: ('test', 'edx,edx', 0x7c4be9),
            0x7c4be9: ('jne', '0x7c4ba3', 0x7c4beb),
            0x7c4beb: ('ret', '', 0x7c4bf3),
            0x7c4bf3: ('ret', '', -1),
        }
        self.assertTrue(self.extent(0x7c4b80, code).loop)
        out = self.extent(0x7c4b80, code, allow_acyclic_backedge=True)
        self.assertFalse(out.loop)
        self.assertEqual(out.reach, 20)

    def test_reachable_backward_branch_remains_a_loop(self):
        out = self.extent(0xb100, {
            0xb100: ('mov', 'esi,ecx', 0xb101),
            0xb101: ('add', 'esi,0x4', 0xb102),
            0xb102: ('mov', 'DWORD PTR [esi],0', 0xb103),
            0xb103: ('test', 'edi,edi', 0xb104),
            0xb104: ('jne', '0xb101', 0xb105),
            0xb105: ('ret', '', -1),
        }, allow_acyclic_backedge=True)
        self.assertTrue(out.loop)
        self.assertEqual(out.reach, 8)

    def test_unknown_exit_cannot_prove_acyclic_branch(self):
        body = bounds.Body(0xb200, {
            0xb200: ('add', 'esi,0x4', 0xb201),
            0xb201: ('jmp', 'eax', 0xb202),
            0xb202: ('jne', '0xb200', 0xb203),
            0xb203: ('ret', '', -1),
        })
        self.assertTrue(bounds._can_reach_branch(body, 0xb200, 0xb202))

    def test_loop_instruction_remains_unresolved_when_acyclic(self):
        # LOOP changes ECX; the CFG proof alone cannot replay that edge.
        out = self.extent(0xb300, {
            0xb300: ('mov', 'esi,ecx', 0xb301),
            0xb301: ('jmp', '0xb330', 0xb310),
            0xb310: ('add', 'esi,0x4', 0xb311),
            0xb311: ('ret', '', 0xb330),
            0xb330: ('loop', '0xb310', 0xb331),
            0xb331: ('ret', '', -1),
        }, allow_acyclic_backedge=True)
        self.assertTrue(out.loop)

    def test_forward_arrivals_do_not_claim_partial_numeric_bound(self):
        # The conditions are independent; index 0 and index 10 are feasible.
        out = self.extent(0x3000, {
            0x3000: ('test', 'eax,eax', 0x3001),
            0x3001: ('je', '0x3020', 0x3002),
            0x3002: ('mov', 'edx,0', 0x3003),
            0x3003: ('test', 'ebx,ebx', 0x3004),
            0x3004: ('jne', '0x3040', 0x3005),
            0x3005: ('ret', '', -1),
            0x3020: ('mov', 'edx,10', 0x3021),
            0x3021: ('test', 'edi,edi', 0x3022),
            0x3022: ('jne', '0x3040', 0x3023),
            0x3023: ('ret', '', -1),
            0x3040: ('mov', 'DWORD PTR [ecx+edx*4],eax', 0x3041),
            0x3041: ('ret', '', -1),
        })
        self.assertTrue(out.indexed)
        self.assertIsNone(out.furthest)
        self.assertFalse(out.usable)

    def test_control_counter_cannot_make_partial_index_bound_usable(self):
        # Index is identical at the merge, but feasible loop counts are 2/10.
        out = self.extent(0xa000, {
            0xa000: ('test', 'edi,edi', 0xa001),
            0xa001: ('je', '0xa020', 0xa002),
            0xa002: ('mov', 'edx,0', 0xa003),
            0xa003: ('mov', 'eax,2', 0xa004),
            0xa004: ('test', 'ebx,ebx', 0xa005),
            0xa005: ('jne', '0xa040', 0xa006),
            0xa006: ('ret', '', -1),
            0xa020: ('mov', 'edx,0', 0xa021),
            0xa021: ('mov', 'eax,10', 0xa022),
            0xa022: ('test', 'ebp,ebp', 0xa023),
            0xa023: ('jne', '0xa040', 0xa024),
            0xa024: ('ret', '', -1),
            0xa040: ('mov', 'DWORD PTR [ecx+edx*4],edi', 0xa041),
            0xa041: ('inc', 'edx', 0xa042),
            0xa042: ('dec', 'eax', 0xa043),
            0xa043: ('jnz', '0xa040', 0xa044),
            0xa044: ('ret', '', -1),
        })
        self.assertTrue(out.indexed)
        self.assertIsNone(out.furthest)
        self.assertFalse(out.usable)

    def test_base_or_index_killed_before_backedge_stays_debt(self):
        for killed in ['esi', 'edx']:
            with self.subTest(killed=killed):
                out = self.extent(0xb000, {
                    0xb000: ('mov', 'esi,ecx', 0xb001),
                    0xb001: ('mov', 'edx,0', 0xb002),
                    0xb002: ('mov', 'DWORD PTR [esi+edx*4],eax', 0xb003),
                    0xb003: ('mov', killed+',DWORD PTR [eax]', 0xb004),
                    0xb004: ('test', 'edi,edi', 0xb005),
                    0xb005: ('jnz', '0xb002', 0xb006),
                    0xb006: ('ret', '', -1),
                })
                self.assertTrue(out.indexed)
                self.assertFalse(out.usable)

    def test_indexed_lea_in_loop_does_not_claim_partial_store(self):
        out = self.extent(0xc000, {
            0xc000: ('mov', 'esi,ecx', 0xc001),
            0xc001: ('mov', 'edx,0', 0xc002),
            0xc002: ('lea', 'eax,[esi+edx*4]', 0xc003),
            0xc003: ('mov', 'DWORD PTR [eax],0', 0xc004),
            0xc004: ('mov', 'eax,0', 0xc005),
            0xc005: ('mov', 'edx,DWORD PTR [edi]', 0xc006),
            0xc006: ('test', 'edi,edi', 0xc007),
            0xc007: ('jnz', '0xc002', 0xc008),
            0xc008: ('ret', '', -1),
        })
        self.assertIsNone(out.furthest)
        self.assertFalse(out.usable)

    def test_callee_scope_is_independent_and_restores_branching_caller(self):
        class Source(bounds.Source):
            def body(self, addr):
                codes = {
                    0xd000: {
                        0xd000: ('mov', 'esi,ecx', 0xd001),
                        0xd001: ('test', 'edi,edi', 0xd002),
                        0xd002: ('jne', '0xd008', 0xd003),
                        0xd003: ('call', '0xd100', 0xd004),
                        0xd004: ('mov', 'edx,0', 0xd005),
                        0xd005: ('mov', 'DWORD PTR [esi+edx*4+0x10],0', 0xd006),
                        0xd006: ('ret', '', -1),
                        0xd008: ('ret', '', -1),
                    },
                    0xd100: {
                        0xd100: ('mov', 'edx,0', 0xd101),
                        0xd101: ('mov', 'DWORD PTR [ecx+edx*4+0x8],0', 0xd102),
                        0xd102: ('ret', '', -1),
                    },
                }
                return bounds.Body(addr, codes[addr]) if addr in codes else None
        machine = bounds._Machine(Source())
        machine.run(0xd000)
        out = machine.finish()
        self.assertEqual(out.furthest, 12)
        self.assertTrue(out.indexed)
        self.assertFalse(out.usable)
        self.assertTrue(machine._resolve_indexed)

    def test_plain_numeric_lea_is_outside_scope(self):
        _, _, nums = self.step([('lea', 'eax,[edx+0x4]')], nums={'edx': 2})
        self.assertNotIn('eax', nums)

    def test_straight_line_extent_resolves_original_lea_operands(self):
        out = self.extent(0xe000, {
            0xe000: ('mov', 'esi,ecx', 0xe001),
            0xe001: ('mov', 'ecx,2', 0xe002),
            0xe002: ('lea', 'eax,[ecx+ecx*2]', 0xe003),
            0xe003: ('lea', 'eax,[esi+eax*8+0x8]', 0xe004),
            0xe004: ('mov', 'DWORD PTR [eax],0', 0xe005),
            0xe005: ('ret', '', -1),
        })
        self.assertEqual(out.furthest, 60)
        self.assertEqual(out.reach, 60)
        self.assertTrue(out.usable)

    def test_partial_and_implicit_cpu_effects_stay_debt(self):
        for mnem, ops in [('mov', 'al,1'), ('mul', 'edi'),
                          ('cpuid', ''), ('xchg', 'eax,edi'),
                          ('pop', 'eax'), ('fnstsw', 'ax'),
                          ('lea', 'eax,[esi+edx]'),
                          ('rep', 'movs DWORD PTR es:[edi],DWORD PTR ds:[esi]')]:
            with self.subTest(mnem=mnem, ops=ops):
                out = self.extent(0xf000, {
                    0xf000: ('mov', 'esi,ecx', 0xf001),
                    0xf001: ('xor', 'eax,eax', 0xf002),
                    0xf002: (mnem, ops, 0xf003),
                    0xf003: ('mov', 'DWORD PTR [esi+eax*4+0x8],0', 0xf004),
                    0xf004: ('ret', '', -1),
                })
                self.assertFalse(out.usable)

    def test_finite_scope_rejects_unmodelled_leaf_effects(self):
        for mnem, ops in [('call', '0x1234'), ('push', 'eax'),
                          ('mov', 'esp,eax'), ('movss', 'xmm0,xmm1'),
                          ('fld', 'DWORD PTR [eax]'), ('leave', ''),
                          ('mov', 'ds,eax'), ('mov', 'cr0,eax'),
                          ('mov', 'eax,DWORD PTR fs:[esi+edx*4]')]:
            self.assertFalse(bounds._finite_scope(bounds.Body(0, {
                0: (mnem, ops, 1), 1: ('ret', '', -1)})))

    def test_indexed_nop_does_not_prove_memory_read(self):
        out = self.extent(0x11000, {
            0x11000: ('mov', 'esi,ecx', 0x11001),
            0x11001: ('xor', 'edx,edx', 0x11002),
            0x11002: ('nop', 'DWORD PTR [esi+edx*4+0x10]', 0x11003),
            0x11003: ('ret', '', -1),
        })
        self.assertIsNone(out.reach)
        self.assertFalse(out.touched)


class PartialRegisterClobberTests(unittest.TestCase):
    """A write to a byte or word invalidates the containing volatile register."""

    def check_effect(self, instruction, expected):
        class Source(bounds.Source):
            def body(self, entry):
                return bounds.Body(entry, {
                    entry: (*instruction, entry + 1),
                    entry + 1: ('ret', '', entry + 2),
                })
        self.assertEqual(bounds._Machine(Source())._clobbers(0x1000, 0), expected)

    def test_byte_and_word_writes(self):
        for partial, whole in [('al', 'eax'), ('ah', 'eax'), ('ax', 'eax'),
                               ('cl', 'ecx'), ('ch', 'ecx'), ('cx', 'ecx'),
                               ('dl', 'edx'), ('dh', 'edx'), ('dx', 'edx')]:
            with self.subTest(register=partial):
                self.check_effect(('mov', partial + ',0x1'), {whole})

    def test_partial_logic_write(self):
        self.check_effect(('and', 'cl,0x5f'), {'ecx'})

    def test_word_pop(self):
        self.check_effect(('pop', 'cx'), {'ecx'})

    def test_comparison_only_reads(self):
        self.check_effect(('cmp', 'cl,0x5f'), set())

    def test_memory_destination_preserves_address_register(self):
        self.check_effect(('mov', 'DWORD PTR [ecx],eax'), set())


if __name__ == '__main__':
    unittest.main()

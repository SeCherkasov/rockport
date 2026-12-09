"""Контрасты внешнего продолжения с живой базой this в bounds."""

import io
import unittest
from contextlib import ExitStack, redirect_stdout
from types import SimpleNamespace
from unittest.mock import patch

from nfsre import bounds, cli, globalmap


class TailSource(bounds.Source):
    def __init__(self, codes):
        self.codes = codes

    def body(self, addr):
        code = self.codes.get(addr)
        return bounds.Body(addr, code) if code is not None else None


class BoundsTailJumpTests(unittest.TestCase):
    def source(self, caller=0x2000, callee=0x1000):
        return TailSource({
            caller: {
                caller: ('mov', 'DWORD PTR [ecx],0', caller + 1),
                caller + 1: ('jmp', hex(callee), caller + 2),
                # A tail jump cannot execute the caller's following bytes.
                caller + 2: ('mov', 'DWORD PTR [ecx+0x100],0', caller + 3),
                caller + 3: ('ret', '', -1),
            },
            callee: {
                callee: ('mov', 'DWORD PTR [ecx+0x20],0', callee + 1),
                callee + 1: ('ret', '', -1),
            },
        })

    def test_backward_external_tail_counts_base_destructor(self):
        out = bounds.extent(self.source(), 0x2000)
        self.assertEqual(out.furthest, 0x24)
        self.assertTrue(out.usable)

    def test_forward_external_tail_stops_before_unreachable_store(self):
        out = bounds.extent(self.source(callee=0x3000), 0x2000)
        self.assertEqual(out.furthest, 0x24)
        self.assertTrue(out.usable)

    def test_shifted_this_keeps_its_offset(self):
        source = self.source()
        source.codes[0x2000][0x2000] = ('add', 'ecx,0x8', 0x2001)
        out = bounds.extent(source, 0x2000)
        self.assertEqual(out.furthest, 0x2c)
        self.assertTrue(out.usable)

    def test_unknown_target_remains_debt(self):
        source = self.source()
        del source.codes[0x1000]
        out = bounds.extent(source, 0x2000)
        self.assertTrue(out.tail)
        self.assertFalse(out.indirect)
        self.assertFalse(out.usable)

    def test_missing_free_thunk_target_without_store_is_direct_tail_debt(self):
        source = TailSource({0x652b00: {
            0x652b00: ('jmp', '0x7c7250', -1),
        }})
        out = bounds.extent(source, 0x652b00, seed='stack0')
        self.assertFalse(out.touched)
        self.assertTrue(out.tail)
        self.assertFalse(out.indirect)
        self.assertFalse(out.usable)

    def test_unknown_indirect_jump_remains_distinct(self):
        source = TailSource({0x652b00: {
            0x652b00: ('jmp', 'eax', -1),
        }})
        out = bounds.extent(source, 0x652b00)
        self.assertTrue(out.indirect)
        self.assertFalse(out.tail)

    def test_loaded_this_does_not_become_the_original_base(self):
        source = self.source()
        source.codes[0x2000][0x2000] = (
            'mov', 'ecx,DWORD PTR [ecx+0x1c]', 0x2001)
        out = bounds.extent(source, 0x2000)
        self.assertIsNone(out.furthest)
        self.assertTrue(out.tail)
        self.assertFalse(out.usable)

    def test_recursive_tail_reaches_depth_debt(self):
        source = self.source()
        source.codes[0x1000][0x1001] = ('jmp', '0x2000', -1)
        out = bounds.extent(source, 0x2000)
        self.assertTrue(out.tail)
        self.assertFalse(out.usable)

    def test_stack_base_tail_is_not_claimed_as_this(self):
        out = bounds.extent(self.source(), 0x2000, seed='stack0')
        self.assertTrue(out.tail)
        self.assertFalse(out.usable)

    def test_internal_forward_jump_keeps_existing_path_model(self):
        source = TailSource({0x2000: {
            0x2000: ('jmp', '0x2002', 0x2001),
            0x2001: ('mov', 'DWORD PTR [ecx+0x100],0', 0x2002),
            0x2002: ('mov', 'DWORD PTR [ecx+0x8],0', 0x2003),
            0x2003: ('ret', '', -1),
        }})
        out = bounds.extent(source, 0x2000)
        self.assertEqual(out.furthest, 0xc)
        self.assertTrue(out.usable)

    def stack_source(self):
        return TailSource({
            0x2000: {0x2000: ('jmp', '0x1000', -1)},
            0x1000: {
                0x1000: ('mov', 'eax,DWORD PTR [esp+0x4]', 0x1001),
                0x1001: ('mov', 'DWORD PTR [eax+0x20],0', 0x1002),
                0x1002: ('ret', '', -1),
            },
        })

    def test_stack_thunk_preserves_original_argument(self):
        out = bounds.extent(self.stack_source(), 0x2000, seed='stack0')
        self.assertEqual(out.furthest, 0x24)
        self.assertTrue(out.usable)

    def test_stack_thunk_preserves_argument_index(self):
        source = self.stack_source()
        source.codes[0x1000][0x1000] = (
            'mov', 'eax,DWORD PTR [esp+0x8]', 0x1001)
        out = bounds.extent(source, 0x2000, seed='stack1')
        self.assertEqual(out.furthest, 0x24)
        self.assertTrue(out.usable)

    def test_shifted_stack_tail_remains_debt(self):
        source = self.stack_source()
        source.codes[0x2000] = {
            0x2000: ('sub', 'esp,0x4', 0x2001),
            0x2001: ('jmp', '0x1000', -1),
        }
        out = bounds.extent(source, 0x2000, seed='stack0')
        self.assertTrue(out.tail)
        self.assertFalse(out.usable)

    def test_overwritten_argument_remains_debt(self):
        source = self.stack_source()
        source.codes[0x2000] = {
            0x2000: ('mov', 'DWORD PTR [esp+0x4],0', 0x2001),
            0x2001: ('jmp', '0x1000', -1),
        }
        out = bounds.extent(source, 0x2000, seed='stack0')
        self.assertTrue(out.tail)
        self.assertFalse(out.usable)

    def test_exposed_stack_address_remains_debt(self):
        source = self.stack_source()
        source.codes[0x2000] = {
            0x2000: ('lea', 'edx,[esp+0x4]', 0x2001),
            0x2001: ('mov', 'DWORD PTR [edx],0', 0x2002),
            0x2002: ('jmp', '0x1000', -1),
        }
        out = bounds.extent(source, 0x2000, seed='stack0')
        self.assertTrue(out.tail)

    def test_unknown_pointer_store_may_overwrite_argument(self):
        source = self.stack_source()
        source.codes[0x2000] = {
            0x2000: ('mov', 'DWORD PTR [eax],0', 0x2001),
            0x2001: ('jmp', '0x1000', -1),
        }
        self.assertTrue(bounds.extent(source, 0x2000, seed='stack0').tail)

    def test_stack_tail_depth_remains_debt(self):
        machine = bounds._Machine(self.stack_source())
        machine.run(0x2000, depth=bounds._CALL_DEPTH, seed='stack0')
        self.assertTrue(machine.finish().tail)

    def test_stack_restore_that_overwrites_argument_remains_debt(self):
        source = self.stack_source()
        source.codes[0x2000] = {
            0x2000: ('add', 'esp,0x8', 0x2001),
            0x2001: ('push', 'eax', 0x2002),
            0x2002: ('push', 'eax', 0x2003),
            0x2003: ('jmp', '0x1000', -1),
        }
        self.assertTrue(bounds.extent(source, 0x2000, seed='stack0').tail)

    def test_balanced_stack_wrapper_preserves_argument(self):
        source = self.stack_source()
        source.codes[0x2000] = {
            0x2000: ('push', 'eax', 0x2001),
            0x2001: ('pop', 'eax', 0x2002),
            0x2002: ('jmp', '0x1000', -1),
        }
        out = bounds.extent(source, 0x2000, seed='stack0')
        self.assertEqual(out.furthest, 0x24)
        self.assertTrue(out.usable)

    def test_no_base_write_free_leaf_is_not_debt(self):
        source = self.source()
        source.codes[0x2000][0x2001] = ('mov', 'ecx,0', 0x2002)
        source.codes[0x2000][0x2002] = ('jmp', '0x1000', -1)
        source.codes[0x1000] = {
            0x1000: ('mov', 'eax,DWORD PTR [ecx+0x20]', 0x1001),
            0x1001: ('ret', '', -1),
        }
        out = bounds.extent(source, 0x2000)
        self.assertEqual(out.furthest, 4)
        self.assertTrue(out.usable)

    def test_unknown_leaf_effect_is_not_write_free(self):
        source = self.source()
        source.codes[0x1000] = {
            0x1000: ('xsave', 'DWORD PTR [eax]', 0x1001),
            0x1001: ('ret', '', -1),
        }
        self.assertFalse(bounds._write_free_leaf(source.body(0x1000), source))

    def test_leaf_call_is_not_write_free(self):
        source = self.source()
        source.codes[0x1000] = {
            0x1000: ('call', '0x3000', 0x1001),
            0x1001: ('ret', '', -1),
        }
        self.assertFalse(bounds._write_free_leaf(source.body(0x1000), source))

    def test_leaf_memory_store_is_not_write_free(self):
        source = self.source()
        self.assertFalse(bounds._write_free_leaf(source.body(0x1000), source))

    def test_unbalanced_leaf_return_is_not_write_free(self):
        source = TailSource({0x1000: {
            0x1000: ('pop', 'eax', 0x1001),
            0x1001: ('ret', '', -1),
        }})
        self.assertFalse(bounds._write_free_leaf(source.body(0x1000), source))

    def switch_source(self):
        source = TailSource({0x1000: {
            0x1000: ('cmp', 'eax,0x0', 0x1001),
            0x1001: ('ja', '0x1004', 0x1002),
            0x1002: ('jmp', 'DWORD PTR [eax*4+0x3000]', 0x1003),
            0x1003: ('ret', '', -1),
            0x1004: ('ret', '', -1),
        }})
        source.read = lambda address, size: ((0x1003).to_bytes(4, 'little')
                                             if address == 0x3000 else None)
        return source

    def test_bounded_internal_leaf_switch_is_write_free(self):
        source = self.switch_source()
        self.assertTrue(bounds._write_free_leaf(source.body(0x1000), source))

    def test_missing_leaf_switch_entry_is_not_write_free(self):
        source = self.switch_source()
        source.codes[0x1000][0x1000] = ('cmp', 'eax,0x1', 0x1001)
        self.assertFalse(bounds._write_free_leaf(source.body(0x1000), source))

    def test_bypassed_switch_guard_is_not_write_free(self):
        source = self.switch_source()
        source.codes[0x1000][0x1004] = ('jmp', '0x1002', -1)
        self.assertFalse(bounds._write_free_leaf(source.body(0x1000), source))

    def bounds_output(self, source, result=None):
        con = SimpleNamespace(execute=lambda *_: SimpleNamespace(
            fetchone=lambda: {'end': 0x652b05}))
        patches = {
            '_db': con, 'Binary': object(),
            'replaced_pairs': [(0x652b00, 'nfs::FreeThunk', __file__)],
        }
        text = io.StringIO()
        with ExitStack() as stack, redirect_stdout(text):
            for name, value in patches.items():
                stack.enter_context(patch.object(cli, name, return_value=value))
            stack.enter_context(patch.object(bounds, 'ImageSource', return_value=source))
            stack.enter_context(patch.object(bounds, 'module_bodies_intel', return_value={}))
            stack.enter_context(patch.object(bounds, 'load_baseline', return_value=set()))
            stack.enter_context(patch.object(cli.abimod, 'module_symbols', return_value={}))
            stack.enter_context(patch.object(cli.abimod, 'find_symbol', return_value=['ours']))
            if result is not None:
                stack.enter_context(patch.object(bounds, 'extent', return_value=result))
            cli.cmd_bounds(SimpleNamespace(asi=__file__, exe=__file__, debt='*'))
        return text.getvalue()

    def test_bounds_missing_tail_is_not_reported_as_idle(self):
        source = TailSource({0x652b00: {0x652b00: ('jmp', '0x7c7250', -1)}})
        text = self.bounds_output(source)
        self.assertIn('их прямой хвост 1', text)
        self.assertIn('0x00652b00 nfs::FreeThunk  --  их прямой хвост', text)
        self.assertIn('оригинал в память не пишет (проверять нечего): 0', text)
        self.assertIn('сверено подмен: 0', text)

    def test_bounds_other_unknown_effects_precede_idle(self):
        for flag, reason in [('loop', 'цикл'), ('indexed', 'индекс'),
                             ('overflow', 'предел'), ('indirect', 'косвенный')]:
            with self.subTest(flag=flag):
                out = bounds.Extent(**{flag: True})
                text = self.bounds_output(TailSource({}), out)
                self.assertIn('их ' + reason + ' 1', text)
                self.assertIn('оригинал в память не пишет (проверять нечего): 0', text)

    def test_globals_partial_reach_preserves_lower_bound_and_tail_debt(self):
        source = TailSource({0x652b00: {
            0x652b00: ('mov', 'eax,DWORD PTR [ecx+0x20]', 0x652b01),
            0x652b01: ('jmp', '0x7c7250', -1),
        }})
        orig = SimpleNamespace(passed={0x9c21fc: {(0x652b00, 'ecx')}})
        layout = SimpleNamespace(section=lambda _: 'bss')
        with patch.object(bounds, 'ImageSource', return_value=source):
            far, debt = globalmap.extents(None, None, orig, layout)
            writes, write_debt = globalmap.extents(None, None, orig, layout, reach=False)
        self.assertEqual(far, {0x9c21fc: 0x24})
        self.assertEqual(debt['прямой хвост'], 1)
        self.assertEqual(debt['косвенный переход'], 0)
        self.assertEqual(writes, {})
        self.assertEqual(write_debt['прямой хвост'], 1)

    def test_globals_missing_tail_without_reach_is_debt(self):
        source = TailSource({0x652b00: {0x652b00: ('jmp', '0x7c7250', -1)}})
        orig = SimpleNamespace(passed={0x9c21fc: {(0x652b00, 'ecx')}})
        layout = SimpleNamespace(section=lambda _: 'bss')
        with patch.object(bounds, 'ImageSource', return_value=source):
            far, debt = globalmap.extents(None, None, orig, layout)
        self.assertEqual(far, {})
        self.assertEqual(debt['прямой хвост'], 1)


if __name__ == '__main__':
    unittest.main()

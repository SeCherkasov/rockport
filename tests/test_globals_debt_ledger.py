"""Контраст уникальности адресного реестра долга globals."""

import collections
import hashlib
import unittest
from unittest import mock

from nfsre import bounds, globalmap

from nfsre.cli import _validate_globals_debt_rows


def _descriptor_fixture(mutate=None):
    parts = {
        pc: bytes.fromhex(encoded)
        for _address, (_call, pc, encoded)
        in globalmap._DESCRIPTOR_CALLS.items()
    }
    bodies = []
    for index, (start, size, _digest) in enumerate(globalmap._DESCRIPTOR_BODIES):
        body = bytes([index + 1]) * size
        parts[start] = body
        bodies.append((start, size, hashlib.sha256(body).hexdigest()))
    if mutate is not None:
        pc, offset = mutate
        for start, data in list(parts.items()):
            if start <= pc < start + len(data):
                changed = bytearray(data)
                changed[pc - start + offset] ^= 1
                parts[start] = bytes(changed)
                break

    class Image:
        def read(self, pc, size):
            for start, data in parts.items():
                if start <= pc and pc + size <= start + len(data):
                    return data[pc - start:pc - start + size]
            return None

    return Image(), tuple(bodies)


def _empty_callee_fixture(mutate=None):
    parts = {}
    sites = {}
    for (address, callee, seed), (body_hex, roots) in \
            globalmap._EMPTY_CALLEE_ENTRIES.items():
        parts[callee] = bytes.fromhex(body_hex)
        sites[(address, callee, seed)] = set(roots)
        for pc in roots:
            parts[pc] = b"\xe8" + (callee - pc - 5).to_bytes(
                4, "little", signed=True)
    parts.update(globalmap._EMPTY_CALLEE_THUNKS)
    parts.update(globalmap._EMPTY_CALLEE_FUNCTION_POINTERS)
    if mutate is not None:
        pc, offset = mutate
        changed = bytearray(parts[pc])
        changed[offset] ^= 1
        parts[pc] = bytes(changed)

    class Image:
        def read(self, pc, size):
            for start, data in parts.items():
                if start <= pc and pc + size <= start + len(data):
                    return data[pc - start:pc - start + size]
            return None

    orig = globalmap.Side()
    for key, roots in sites.items():
        address, callee, seed = key
        orig.passed[address].add((callee, seed))
        orig.passed_sites[key].update(roots)
    return Image(), orig, sites


class GlobalsDebtLedgerTest(unittest.TestCase):
    def test_unique_pairs_match_summary(self):
        rows = [(0x900000, 0x400000, "ecx", "цикл"),
                (0x900004, 0x400000, "stack", "прямой хвост")]
        _validate_globals_debt_rows(rows, collections.Counter(
            {"цикл": 1, "прямой хвост": 1}))

    def test_same_pair_with_two_reasons_is_rejected(self):
        rows = [(0x900000, 0x400000, "ecx", "цикл"),
                (0x900000, 0x400000, "ecx", "прямой хвост")]
        with self.assertRaisesRegex(RuntimeError, "записана дважды"):
            _validate_globals_debt_rows(rows, collections.Counter(
                {"цикл": 1, "прямой хвост": 1}))

    def test_rows_cannot_disagree_with_summary(self):
        rows = [(0x900000, 0x400000, "ecx", "цикл")]
        with self.assertRaisesRegex(RuntimeError, "не совпал"):
            _validate_globals_debt_rows(rows, collections.Counter(
                {"цикл": 2}))

    def test_x87_cycle_exception_is_bound_to_exact_original_call_pcs(self):
        class Image:
            def __init__(self, corrupt=None):
                self.corrupt = corrupt

            def read(self, pc, size):
                target = 0x007C4B80
                if pc == self.corrupt:
                    target += 1
                return bytes([0xE8]) + (target - pc - 5).to_bytes(
                    4, "little", signed=True)

        for callee, pcs in globalmap._ACYCLIC_X87_CALLS.items():
            self.assertTrue(globalmap._has_audited_x87_calls(Image(), callee))
            self.assertFalse(globalmap._has_audited_x87_calls(
                Image(corrupt=pcs[0]), callee))
        self.assertFalse(globalmap._has_audited_x87_calls(
            Image(), 0x0046F541))

    def test_descriptor_writer_proof_is_limited_to_four_exact_callers(self):
        image, fingerprints = _descriptor_fixture()
        with mock.patch.object(globalmap, "_DESCRIPTOR_BODIES", fingerprints):
            for address in globalmap._DESCRIPTOR_CALLS:
                self.assertEqual(globalmap._audited_descriptor_span(
                    image, address, 0x007FB5B7, "stack"), 0x1E0)
            self.assertIsNone(globalmap._audited_descriptor_span(
                image, 0x009BFE2C, 0x007FB5B7, "stack"))
            self.assertIsNone(globalmap._audited_descriptor_span(
                image, 0x009BFE30, 0x007FB5B8, "stack"))
            self.assertIsNone(globalmap._audited_descriptor_span(
                image, 0x009BFE30, 0x007FB5B7, "ecx"))

        changed_count, fingerprints = _descriptor_fixture(
            mutate=(0x007FB191, 1))
        with mock.patch.object(globalmap, "_DESCRIPTOR_BODIES", fingerprints):
            self.assertIsNone(globalmap._audited_descriptor_span(
                changed_count, 0x009BFE30, 0x007FB5B7, "stack"))
        changed_callee, fingerprints = _descriptor_fixture(
            mutate=(0x007FB5B7, 0))
        with mock.patch.object(globalmap, "_DESCRIPTOR_BODIES", fingerprints):
            self.assertIsNone(globalmap._audited_descriptor_span(
                changed_callee, 0x009BFE30, 0x007FB5B7, "stack"))

    def test_descriptor_finite_reach_removes_only_audited_pairs(self):
        class Layout:
            @staticmethod
            def section(_address):
                return "bss"

        addresses = tuple(globalmap._DESCRIPTOR_CALLS)
        orig = globalmap.Side()
        for address in addresses:
            orig.passed[address].add((0x007FB5B7, "stack"))

        def replay(image, fingerprints, proof=True):
            rows = []
            class Body:
                code = {0: ("mov", "eax,ecx", 1)}

            class Source:
                @staticmethod
                def body(_callee):
                    return Body()

            with mock.patch.object(globalmap.boundsmod, "ImageSource",
                                   return_value=Source()), \
                    mock.patch.object(bounds, "extent",
                                      return_value=bounds.Extent()), \
                    mock.patch.object(globalmap, "_DESCRIPTOR_BODIES",
                                      fingerprints), \
                    mock.patch.object(
                        globalmap, "_audited_descriptor_span",
                        wraps=globalmap._audited_descriptor_span if proof else
                        lambda *_args: None):
                far, debt = globalmap.extents(image, None, orig, Layout(),
                                               debt_rows=rows)
            return far, debt, rows

        image, fingerprints = _descriptor_fixture()
        old_far, old_debt, old_rows = replay(image, fingerprints, proof=False)
        self.assertFalse(old_far)
        self.assertEqual(old_debt, {"не обращается": 4})
        self.assertEqual(len(old_rows), 4)

        far, debt, rows = replay(image, fingerprints)
        self.assertEqual(far, {address: 0x1E0 for address in addresses})
        self.assertFalse(debt)
        self.assertFalse(rows)

        changed, fingerprints = _descriptor_fixture(mutate=(0x007FB191, 1))
        mutated_far, mutated_debt, mutated_rows = replay(changed, fingerprints)
        self.assertNotIn(0x009BFE30, mutated_far)
        self.assertEqual(mutated_debt, {"не обращается": 1})
        self.assertEqual(mutated_rows, [
            (0x009BFE30, 0x007FB5B7, "stack", "не обращается")])

    def test_noop_iterator_proof_requires_all_exact_original_callers(self):
        parts = {}
        for (address, callee), (contexts, setup_hex, callbacks) in \
                globalmap._NOOP_ITERATOR_CALLS.items():
            setup = bytes.fromhex(setup_hex)
            for caller, _site in contexts:
                parts[caller] = setup
            for callback in callbacks:
                parts[callback] = globalmap._NOOP_ITERATOR_CALLBACKS[callback]
        for callee, body in globalmap._NOOP_ITERATOR_WRAPPERS.items():
            parts[callee] = body

        class Image:
            def __init__(self, contents):
                self.contents = contents

            def read(self, address, size):
                for start, data in self.contents.items():
                    if start <= address and address + size <= start + len(data):
                        return data[address - start:address - start + size]
                return None

        contexts = {
            (address, callee, "stack"): set(expected)
            for (address, callee), (expected, _setup, _callbacks)
            in globalmap._NOOP_ITERATOR_CALLS.items()
        }
        image = Image(parts)
        orig = globalmap.Side()
        orig.iterator_sites.update(contexts)
        for address, callee in globalmap._NOOP_ITERATOR_CALLS:
            self.assertTrue(globalmap._audited_noop_iterator(
                image, orig, address, callee, "stack"))

        # One newly discovered literal-base caller invalidates that pair.
        address, callee = 0x009B3550, 0x007C8F50
        orig = globalmap.Side()
        orig.iterator_sites.update(contexts)
        orig.iterator_sites[(address, callee, "stack")].add(
            (0x0088F000, 0x0088F010))
        self.assertFalse(globalmap._audited_noop_iterator(
            image, orig, address, callee, "stack"))
        self.assertFalse(globalmap._audited_noop_iterator(
            image, globalmap.Side(), address, callee, "ecx"))

        # Mutations to either wrapper's EH branch, call setup, or callback
        # fail closed on the corresponding audited pair.
        mutations = (
            ((0x009B3550, 0x007C8F50), 0x0088ED60, 0),
            ((0x009B3550, 0x007C8F50), 0x007C8F50, 0x73),
            ((0x009B3550, 0x007C90A0), 0x007C90A0, 0x75),
            ((0x009B3550, 0x007C90A0), 0x00729E90, 0),
        )
        for pair, changed_address, offset in mutations:
            changed = dict(parts)
            data = bytearray(changed[changed_address])
            data[offset] ^= 1
            changed[changed_address] = bytes(data)
            self.assertFalse(globalmap._audited_noop_iterator(
                Image(changed), orig, *pair, "stack"))

    def test_noop_iterator_proof_removes_only_the_six_audited_pairs(self):
        class Layout:
            @staticmethod
            def section(_address):
                return "bss"

        parts = {}
        orig = globalmap.Side()
        for (address, callee), (contexts, setup_hex, callbacks) in \
                globalmap._NOOP_ITERATOR_CALLS.items():
            orig.passed[address].add((callee, "stack"))
            orig.iterator_sites[(address, callee, "stack")].update(contexts)
            for caller, _site in contexts:
                parts[caller] = bytes.fromhex(setup_hex)
            for callback in callbacks:
                parts[callback] = globalmap._NOOP_ITERATOR_CALLBACKS[callback]
        parts.update(globalmap._NOOP_ITERATOR_WRAPPERS)

        class Image:
            def read(self, address, size):
                for start, data in parts.items():
                    if start <= address and address + size <= start + len(data):
                        return data[address - start:address - start + size]
                return None

        class Body:
            code = {0: ("mov", "eax,ecx", 1)}

        class Source:
            @staticmethod
            def body(_callee):
                return Body()

        rows = []
        with mock.patch.object(globalmap, "_audited_noop_iterator",
                               return_value=False), \
                mock.patch.object(globalmap.boundsmod, "ImageSource",
                                  return_value=Source()), \
                mock.patch.object(bounds, "extent",
                                  return_value=bounds.Extent(tail=True)):
            _far, old_debt = globalmap.extents(Image(), None, orig, Layout(),
                                                debt_rows=rows)
        self.assertEqual(old_debt, {"прямой хвост": 6})
        self.assertEqual(len(rows), 6)

        rows = []
        with mock.patch.object(globalmap.boundsmod, "ImageSource",
                               return_value=Source()), \
                mock.patch.object(bounds, "extent",
                                  return_value=bounds.Extent(tail=True)):
            far, debt = globalmap.extents(Image(), None, orig, Layout(),
                                           debt_rows=rows)
        self.assertFalse(far)
        self.assertFalse(debt)
        self.assertFalse(rows)

        # A callsite mutation restores just that pair's original tail debt.
        setup = bytearray(parts[0x0088ED60])
        setup[0] ^= 1
        parts[0x0088ED60] = bytes(setup)
        rows = []
        with mock.patch.object(globalmap.boundsmod, "ImageSource",
                               return_value=Source()), \
                mock.patch.object(bounds, "extent",
                                  return_value=bounds.Extent(tail=True)):
            _far, debt = globalmap.extents(Image(), None, orig, Layout(),
                                            debt_rows=rows)
        self.assertEqual(debt, {"прямой хвост": 1})
        self.assertEqual(rows, [
            (0x009B3550, 0x007C8F50, "stack", "прямой хвост")])

    def test_empty_terminal_callee_proof_is_exact_and_rejects_mutations(self):
        image, orig, sites = _empty_callee_fixture()
        self.assertEqual(len(globalmap._EMPTY_CALLEE_ENTRIES), 26)
        for address, callee, seed in globalmap._EMPTY_CALLEE_ENTRIES:
            self.assertTrue(globalmap._audited_empty_callee(
                image, orig, address, callee, seed))

        # A newly observed root invalidates only the exact pair.
        address, callee, seed = next(iter(globalmap._EMPTY_CALLEE_ENTRIES))
        changed_orig = globalmap.Side()
        changed_orig.passed_sites.update(orig.passed_sites)
        changed_orig.passed_sites[(address, callee, seed)].add(0x00400000)
        self.assertFalse(globalmap._audited_empty_callee(
            image, changed_orig, address, callee, seed))

        # Terminal bytes, direct root destination, callback thunk, and
        # indirect callback registration are all guarded independently.
        key = next(iter(globalmap._EMPTY_CALLEE_ENTRIES))
        self.assertFalse(globalmap._audited_empty_callee(
            _empty_callee_fixture(mutate=(key[1], 0))[0], orig, *key))
        root_pc = next(iter(sites[key]))
        self.assertFalse(globalmap._audited_empty_callee(
            _empty_callee_fixture(mutate=(root_pc, 1))[0], orig, *key))
        callback_key = (0x009145B8, 0x004B0670, "ecx")
        self.assertFalse(globalmap._audited_empty_callee(
            _empty_callee_fixture(mutate=(0x0088E220, 0))[0],
            orig, *callback_key))
        self.assertFalse(globalmap._audited_empty_callee(
            _empty_callee_fixture(mutate=(0x00885ACE, 0))[0],
            orig, *callback_key))

    def test_empty_terminal_callee_removes_exactly_26_extent_debts(self):
        class Layout:
            @staticmethod
            def section(_address):
                return "bss"

        image, orig, _sites = _empty_callee_fixture()
        class Body:
            code = {0: ("ret", "", 1)}
        class Source:
            @staticmethod
            def body(_callee):
                return Body()

        def replay(proof):
            rows = []
            with mock.patch.object(globalmap.boundsmod, "ImageSource",
                                   return_value=Source()), \
                    mock.patch.object(bounds, "extent",
                                      return_value=bounds.Extent()), \
                    mock.patch.object(
                        globalmap, "_audited_empty_callee",
                        wraps=globalmap._audited_empty_callee if proof else
                        lambda *_args: False):
                far, debt = globalmap.extents(image, None, orig, Layout(),
                                               debt_rows=rows)
            return far, debt, rows

        _old_far, old_debt, old_rows = replay(False)
        self.assertEqual(old_debt, {"пустое тело callee": 26})
        self.assertEqual(len(old_rows), 26)
        far, debt, rows = replay(True)
        self.assertFalse(far)
        self.assertFalse(debt)
        self.assertFalse(rows)


# Original instructions at 0x0078A700 and its only direct callee. The latter
# has a backward JNE whose target exits without revisiting the branch.
_CYCLE8_BASES = (
    0x009B1AEC, 0x009B1C38, 0x009B1D84, 0x009B1ED0,
    0x009B201C, 0x009B22B4, 0x009B2400, 0x009B254C,
)
_READ_78A700 = (
    (7907072, 'fld', 'DWORD PTR [esp+0x4]'),
    (7907076, 'fcom', 'DWORD PTR [ecx+0x130]'),
    (7907082, 'fnstsw', 'ax'),
    (7907084, 'test', 'ah,0x5'),
    (7907087, 'jp', '0x78a719'),
    (7907089, 'fstp', 'st(0)'),
    (7907091, 'fld', 'DWORD PTR [ecx+0x130]'),
    (7907097, 'fcom', 'DWORD PTR [ecx+0x134]'),
    (7907103, 'fnstsw', 'ax'),
    (7907105, 'test', 'ah,0x41'),
    (7907108, 'jne', '0x78a72e'),
    (7907110, 'fstp', 'st(0)'),
    (7907112, 'fld', 'DWORD PTR [ecx+0x134]'),
    (7907118, 'fsub', 'DWORD PTR [ecx+0x130]'),
    (7907124, 'fdiv', 'DWORD PTR [ecx+0x13c]'),
    (7907130, 'fadd', 'DWORD PTR ds:0x8933d4'),
    (7907136, 'call', '0x7c4b80'),
    (7907141, 'ret', '0x4'),
)
_X87_7C4B80 = (
    (8145792, 'push', 'ebp'),
    (8145793, 'mov', 'ebp,esp'),
    (8145795, 'sub', 'esp,0x20'),
    (8145798, 'and', 'esp,0xfffffff0'),
    (8145801, 'fld', 'st(0)'),
    (8145803, 'fst', 'DWORD PTR [esp+0x18]'),
    (8145807, 'fistp', 'QWORD PTR [esp+0x10]'),
    (8145811, 'fild', 'QWORD PTR [esp+0x10]'),
    (8145815, 'mov', 'edx,DWORD PTR [esp+0x18]'),
    (8145819, 'mov', 'eax,DWORD PTR [esp+0x10]'),
    (8145823, 'test', 'eax,eax'),
    (8145825, 'je', '0x7c4bdf'),
    (8145827, 'fsubp', 'st(1),st'),
    (8145829, 'test', 'edx,edx'),
    (8145831, 'jns', '0x7c4bc7'),
    (8145833, 'fstp', 'DWORD PTR [esp]'),
    (8145836, 'mov', 'ecx,DWORD PTR [esp]'),
    (8145839, 'xor', 'ecx,0x80000000'),
    (8145845, 'add', 'ecx,0x7fffffff'),
    (8145851, 'adc', 'eax,0x0'),
    (8145854, 'mov', 'edx,DWORD PTR [esp+0x14]'),
    (8145858, 'adc', 'edx,0x0'),
    (8145861, 'jmp', '0x7c4bf3'),
    (8145863, 'fstp', 'DWORD PTR [esp]'),
    (8145866, 'mov', 'ecx,DWORD PTR [esp]'),
    (8145869, 'add', 'ecx,0x7fffffff'),
    (8145875, 'sbb', 'eax,0x0'),
    (8145878, 'mov', 'edx,DWORD PTR [esp+0x14]'),
    (8145882, 'sbb', 'edx,0x0'),
    (8145885, 'jmp', '0x7c4bf3'),
    (8145887, 'mov', 'edx,DWORD PTR [esp+0x14]'),
    (8145891, 'test', 'edx,0x7fffffff'),
    (8145897, 'jne', '0x7c4ba3'),
    (8145899, 'fstp', 'DWORD PTR [esp+0x18]'),
    (8145903, 'fstp', 'DWORD PTR [esp+0x18]'),
    (8145907, 'leave', ''),
    (8145908, 'ret', ''),
)


def _body(instructions):
    code = {a: (m, o, instructions[i + 1][0]
                if i + 1 < len(instructions) else -1)
            for i, (a, m, o) in enumerate(instructions)}
    return bounds.Body(instructions[0][0], code)


_FASTMEM_FREE = (
    (0x5D0370, "mov", "eax,DWORD PTR [esp+0x8]"),
    (0x5D0374, "cmp", "eax,0x400"),
    (0x5D0379, "jbe", "0x5d038b"),
    (0x5D037B, "mov", "eax,DWORD PTR [esp+0x4]"),
    (0x5D037F, "push", "eax"),
    (0x5D0380, "call", "0x4655f0"),
    (0x5D0385, "add", "esp,0x4"),
    (0x5D0388, "ret", "0xc"),
    (0x5D038B, "mov", "edx,DWORD PTR [esp+0x4]"),
    (0x5D038F, "dec", "eax"),
    (0x5D0390, "shr", "eax,0x4"),
    (0x5D0393, "push", "esi"),
    (0x5D0394, "mov", "esi,DWORD PTR [ecx+eax*4]"),
    (0x5D0397, "mov", "DWORD PTR [edx],esi"),
    (0x5D0399, "mov", "DWORD PTR [ecx+eax*4],edx"),
    (0x5D039C, "pop", "esi"),
    (0x5D039D, "ret", "0xc"),
)


class FastMemFreeBoundaryTest(unittest.TestCase):
    def test_zero_size_wraps_past_the_64_bin_table(self):
        class Source(bounds.Source):
            def body(self, address):
                return _body(_FASTMEM_FREE) if address == 0x5D0370 else None

        extent = bounds.extent(Source(), 0x5D0370, "ecx")
        self.assertTrue(extent.indexed)
        self.assertIsNone(extent.reach)

        for size in range(1, 0x401):
            index = (size - 1) >> 4
            self.assertLess(index, 64)
        zero_index = ((0 - 1) & 0xFFFFFFFF) >> 4
        self.assertEqual(zero_index, 0x0FFFFFFF)
        self.assertEqual(zero_index * 4, 0x3FFFFFFC)
        self.assertGreater(zero_index * 4, 0x100)


class GlobalsCycle8Test(unittest.TestCase):
    def source(self, entry=0x0078A700, real_cycle=False):
        delta = entry - 0x0078A700
        instructions = tuple(
            (a + delta, m, f'0x{int(o, 16) + delta:x}'
             if m.startswith('j') else o)
            for a, m, o in _READ_78A700)
        reader = _body(instructions)
        helper = _body(_X87_7C4B80)
        if real_cycle:
            # The target can now return to 7C4BE9, making its edge cyclic.
            helper.code[0x007C4BC5] = ('jmp', '0x7c4be3', 0x007C4BC7)

        class Source(bounds.Source):
            def body(self, addr):
                return {entry: reader, 0x007C4B80: helper}.get(addr)
        return Source()

    def mapped(self, source, entry=0x0078A700, old_policy=False):
        side = globalmap.Side()
        for address in _CYCLE8_BASES:
            side.passed[address].add((entry, 'ecx'))

        class Layout:
            def section(self, address):
                return 'bss'

        actual_extent = bounds.extent

        def old_extent(image, callee, seed, allow_acyclic_backedge=False):
            return actual_extent(image, callee, seed,
                                 allow_acyclic_backedge=callee == 0x006533B0)

        rows = []
        with mock.patch.object(globalmap.boundsmod, 'ImageSource',
                               return_value=source):
            if old_policy:
                with mock.patch.object(globalmap.boundsmod, 'extent',
                                       side_effect=old_extent):
                    answer = globalmap.extents(None, None, side, Layout(),
                                               debt_rows=rows)
            else:
                answer = globalmap.extents(None, None, side, Layout(),
                                           debt_rows=rows)
        return (*answer, rows)

    def test_original_reader_keeps_reach_when_false_cycle_is_resolved(self):
        source = self.source()
        old = bounds.extent(source, 0x0078A700)
        new = bounds.extent(source, 0x0078A700, allow_acyclic_backedge=True)
        self.assertTrue(old.loop)
        self.assertFalse(new.loop)
        self.assertEqual((old.reach, new.reach), (0x140, 0x140))
        self.assertIsNone(new.furthest)
        self.assertFalse(new.overflow)
        self.assertFalse(new.tail)

    def test_all_eight_pairs_gain_read_extent_only_under_audited_policy(self):
        old_far, old_debt, old_rows = self.mapped(self.source(), old_policy=True)
        new_far, new_debt, new_rows = self.mapped(self.source())
        self.assertEqual(old_far, {})
        self.assertEqual(old_debt, {'цикл': 8})
        self.assertEqual(set(old_rows),
                         {(a, 0x0078A700, 'ecx', 'цикл') for a in _CYCLE8_BASES})
        self.assertEqual(new_far, {a: 0x140 for a in _CYCLE8_BASES})
        self.assertEqual(new_debt, {})
        self.assertEqual(new_rows, [])

    def test_unaudited_nearby_reader_stays_cycle_debt(self):
        entry = 0x0078A750
        far, debt, rows = self.mapped(self.source(entry=entry), entry=entry)
        self.assertEqual(far, {})
        self.assertEqual(debt, {'цикл': 8})
        self.assertEqual(len(rows), 8)

    def test_real_cycle_stays_debt_even_for_audited_reader(self):
        source = self.source(real_cycle=True)
        self.assertTrue(bounds.extent(source, 0x0078A700,
                                      allow_acyclic_backedge=True).loop)
        far, debt, rows = self.mapped(source)
        self.assertEqual(far, {})
        self.assertEqual(debt, {'цикл': 8})
        self.assertEqual(len(rows), 8)


_FORWARD_4647C0 = (
    (0x4647C0, 'mov', 'ecx,DWORD PTR [esp+0x8]'),
    (0x4647C4, 'mov', 'edx,DWORD PTR [esp+0x4]'),
    (0x4647C8, 'lea', 'eax,[esp+0xc]'),
    (0x4647CC, 'push', 'eax'),
    (0x4647CD, 'push', 'ecx'),
    (0x4647CE, 'push', 'edx'),
    (0x4647CF, 'call', '0x4643d0'),
    (0x4647D4, 'add', 'esp,0xc'),
    (0x4647D7, 'ret', ''),
)


class GlobalsStackForwardTest(unittest.TestCase):
    def mapped(self, instructions=_FORWARD_4647C0, extent=None, known=True):
        body = _body(instructions)

        class Source(bounds.Source):
            def body(self, addr):
                return body if known and addr == body.entry else None

        class Layout:
            def section(self, address):
                return 'bss'

        side = globalmap.Side()
        # A literal ECX at another caller must not prove receiver ownership.
        side.passed[0x9B3720].add((body.entry, 'stack'))
        side.passed[0x910000].add((body.entry, 'ecx'))
        rows = []
        with mock.patch.object(globalmap.boundsmod, 'ImageSource',
                               return_value=Source()):
            with mock.patch.object(globalmap.boundsmod, 'extent',
                                   return_value=extent or bounds.Extent()):
                far, debt = globalmap.extents(None, None, side, Layout(),
                                             debt_rows=rows)
        return far, debt, rows

    def test_original_forwarder_keeps_debt_but_rejects_this_role(self):
        far, debt, rows = self.mapped()
        self.assertFalse(far)
        self.assertIn((0x9B3720, 0x4647C0, 'stack',
                       'передача стекового аргумента'), rows)
        self.assertEqual(sum(debt.values()), 2)
        self.assertNotIn('аргумент this-вызова', debt)

    def test_real_read_write_extent_is_not_replaced_by_forwarding_debt(self):
        extent = bounds.Extent(reach=8, furthest=8)
        far, debt, rows = self.mapped(extent=extent)
        self.assertEqual(far, {0x9B3720: 8, 0x910000: 8})
        self.assertFalse(debt)
        self.assertFalse(rows)

    def test_only_complete_direct_caller_cleaned_wrapper_is_classified(self):
        for k, mnem, ops in (
                (0, 'mov', 'ecx,DWORD PTR [ecx+0x8]'),
                (1, 'mov', 'edx,DWORD PTR [esp+0x8]'),
                (2, 'lea', 'eax,[esp+0x10]'),
                (5, 'push', 'ecx'),
                (6, 'call', 'eax'),
                (7, 'add', 'esp,0x8'),
                (8, 'ret', '0x4')):
            with self.subTest(k=k, ops=ops):
                insns = list(_FORWARD_4647C0)
                insns[k] = (insns[k][0], mnem, ops)
                _far, _debt, rows = self.mapped(tuple(insns))
                self.assertIn((0x9B3720, 0x4647C0, 'stack',
                               'аргумент this-вызова'), rows)

    def test_unknown_or_incomplete_body_is_not_forwarding_proof(self):
        for insns in (_FORWARD_4647C0[:-1],
                      _FORWARD_4647C0 + ((0x4647D8, 'nop', ''),)):
            _far, _debt, rows = self.mapped(insns)
            self.assertIn((0x9B3720, 0x4647C0, 'stack',
                           'аргумент this-вызова'), rows)

    def test_unknown_body_does_not_create_forwarding_proof(self):
        _far, _debt, rows = self.mapped(known=False)
        self.assertIn((0x9B3720, 0x4647C0, 'stack',
                       'аргумент this-вызова'), rows)

    def test_unresolved_extent_reasons_take_priority_over_role(self):
        for attr, reason in (('loop', 'цикл'),
                             ('overflow', 'предел шагов'),
                             ('indirect', 'косвенный переход'),
                             ('tail', 'прямой хвост')):
            extent = bounds.Extent(**{attr: True})
            _far, _debt, rows = self.mapped(extent=extent)
            self.assertEqual({r[3] for r in rows}, {reason})

    def test_forwarder_predicate_has_no_entry_or_target_address_hardcode(self):
        shifted = tuple((a + 0x1000, m,
                         '0x500000' if m == 'call' else o)
                        for a, m, o in _FORWARD_4647C0)
        _far, _debt, rows = self.mapped(shifted)
        self.assertIn((0x9B3720, 0x4657C0, 'stack',
                       'передача стекового аргумента'), rows)



class GlobalsConstantFormatTest(unittest.TestCase):
    def setUp(self):
        from types import SimpleNamespace
        import hashlib
        self.orig = globalmap.Side()
        self.memory = {}
        self.regions = {}
        formatter_cells = dict(globalmap._FORMAT_DECIMAL_CELLS)
        formatter_cells[0x463918] = bytes.fromhex('232b4600')
        for start in globalmap._FORMAT_REGIONS:
            data = bytearray(b'audited formatter fixture' +
                             start.to_bytes(4, 'little'))
            for address, expected in formatter_cells.items():
                if start <= address and address + len(expected) <= start + len(data):
                    offset = address - start
                    data[offset:offset + len(expected)] = expected
            data = bytes(data)
            self.memory.update({start + i: value for i, value in enumerate(data)})
            self.regions[start] = (len(data), hashlib.sha256(data).hexdigest())
        self.decimal_divide = (0x7C8E90, 4, hashlib.sha256(
            b'div4').hexdigest())
        self.store(0x7C8E90, b'div4')
        for address, expected in formatter_cells.items():
            if not any(start <= address and address + len(expected) <= start + size
                       for start, (size, _digest) in self.regions.items()):
                self.store(address, expected)
        # Every fixture printable class uses the ordinary state0 transition.
        self.store(0x894160, b'\x00')
        for ch in range(0x20, 0x7B):
            self.store(0x894140 + ch, b'\x00')
        for address, expected in globalmap._FORMAT_DECIMAL_CELLS.items():
            if not any(start <= address and address + len(expected) <= start + size
                       for start, (size, _digest) in self.regions.items()):
                self.store(address, expected)
        self.lay = SimpleNamespace(section=lambda va:
            'bss' if 0x900000 <= va < 0xA00000 else
            'rdata' if 0x800000 <= va < 0x900000 else None)
        self.binary = SimpleNamespace(read=lambda va, size:
            bytes(self.memory[a] for a in range(va, va + size))
            if all(a in self.memory for a in range(va, va + size)) else None)
        self.image = SimpleNamespace(body=lambda va: _body(_FORWARD_4647C0))
        self.site(0x91CED8, 0x57C530, 0x57C63C, 0x890978, b'')
        self.site(0x9AB678, 0x7237E0, 0x723804, 0x8B2A44, b'TRACKSTREAMER: ')

    def store(self, va, data):
        self.memory.update({va + i: value for i, value in enumerate(data)})

    def site(self, dest, caller, pc, fmt, text):
        self.orig.passed[dest].add((0x4647C0, 'stack'))
        self.orig.call_sites[(dest, 0x4647C0, 'stack')].add((caller, pc, fmt))
        self.store(fmt, text + b'\0')
        self.store(pc - 10, b'\x68' + fmt.to_bytes(4, 'little')
            + b'\x68' + dest.to_bytes(4, 'little') + b'\xe8'
            + ((0x4647C0 - pc - 5) & 0xFFFFFFFF).to_bytes(4, 'little'))

    def mapped(self, extent=None, reach=True):
        rows = []
        with mock.patch.object(globalmap, '_FORMAT_REGIONS', self.regions), \
                mock.patch.object(globalmap, '_FORMAT_DECIMAL_DIVIDE',
                                  self.decimal_divide), \
                mock.patch.object(bounds, 'ImageSource', return_value=self.image), \
                mock.patch.object(bounds, 'extent', return_value=
                    bounds.Extent() if extent is None else extent):
            far, debt = globalmap.extents(self.binary, None, self.orig,
                self.lay, reach=reach, debt_rows=rows)
        return far, debt, rows

    def test_empty_format_proves_one_nul(self):
        self.assertEqual(self.mapped()[0].get(0x91CED8), 1)

    def test_literal_format_proves_sixteen(self):
        self.assertEqual(self.mapped()[0].get(0x9AB678), 16)
        self.assertFalse(self.mapped()[2])

    def test_general_site_and_literal_not_address_facts(self):
        self.site(0x987654, 0x543210, 0x543250, 0x856789, b'HELLO!')
        self.assertEqual(self.mapped()[0][0x987654], 7)

    def test_unknown_context_preserves_pair(self):
        key = (0x9AB678, 0x4647C0, 'stack')
        for context in ((0x7237E0, None, 0x8B2A44),
                        (0x7237E0, 0x723804, None),
                        (None, 0x723804, 0x8B2A44),
                        (0x7237E0, 0x723805, 0x8B2A44)):
            with self.subTest(context=context):
                self.orig.call_sites[key].add(context)
                self.assertNotIn(0x9AB678, self.mapped()[0])
                self.orig.call_sites[key].remove(context)
        self.orig.call_sites.pop(key)
        self.assertNotIn(0x9AB678, self.mapped()[0])

    def test_multiple_contexts_require_every_literal(self):
        self.site(0x9AB678, 0x600000, 0x600020, 0x860000, b'short')
        self.assertEqual(self.mapped()[0][0x9AB678], 16)
        self.store(0x860000, b'%s\0')
        self.assertNotIn(0x9AB678, self.mapped()[0])

    def test_changed_callsite_or_abi_keeps_debt(self):
        for address in (0x7237FA, 0x723800, 0x723804, 0x723808,
                        *globalmap._FORMAT_REGIONS, 0x463918):
            with self.subTest(address=address):
                previous = self.memory[address]
                self.memory[address] ^= 1
                self.assertNotIn(0x9AB678, self.mapped()[0])
                self.memory[address] = previous

    def test_literal_end_changes_are_derived(self):
        # No expected-size fact: terminator moves adjust the finite extent.
        self.store(0x8B2A44, b'TRACKSTREAM\0')
        self.assertEqual(self.mapped()[0][0x9AB678], 12)
        self.store(0x8B2A44, b'TRACKSTREAMER: XXXX\0')
        self.assertEqual(self.mapped()[0][0x9AB678], 20)

    def test_percent_control_locale_or_unterminated_keep_debt(self):
        for text in (b'%s', b'%%', b'\n', b'\x80'):
            with self.subTest(text=text):
                self.store(0x8B2A44, text + b'\0')
                self.assertNotIn(0x9AB678, self.mapped()[0])
        self.store(0x8B2A44, b'A' * 4096)
        self.assertNotIn(0x9AB678, self.mapped()[0])

    def test_changed_transition_keeps_literal_debt(self):
        self.store(0x894160, b'\x10')
        self.assertNotIn(0x9AB678, self.mapped()[0])
        self.assertEqual(self.mapped()[0][0x91CED8], 1)

    def test_missing_literal_or_formatter_bytes_keep_debt(self):
        for address in (0x8B2A44, 0x4647C0, 0x894140 + ord('T')):
            with self.subTest(address=address):
                previous = self.memory.pop(address)
                self.assertNotIn(0x9AB678, self.mapped()[0])
                self.memory[address] = previous

    def test_unknown_extent_reasons_take_priority(self):
        for attr in ('indexed', 'loop', 'overflow', 'indirect', 'tail'):
            with self.subTest(attr=attr):
                far, _debt, rows = self.mapped(bounds.Extent(**{attr: True}))
                self.assertFalse(far)
                self.assertEqual(len(rows), 2)

    def test_existing_reach_not_shortened(self):
        far, _debt, rows = self.mapped(bounds.Extent(reach=40, tail=True))
        self.assertEqual(far[0x9AB678], 40)
        self.assertTrue(all(r[3] == 'прямой хвост' for r in rows))

    def test_reach_disabled_preserves_old_behavior(self):
        self.assertFalse(self.mapped(reach=False)[0])

    def test_plain_decimal_formats_have_signed32_finite_spans(self):
        self.site(0x9B41CC, 0x79E3A0, 0x79E408, 0x89D764, b'%d')
        self.site(0x9B3720, 0x73A570, 0x73A587, 0x8B4A68,
                  b'CARLOADER: %d ')
        far, _debt, rows = self.mapped()
        self.assertEqual(far[0x9B41CC], 12)  # INT_MIN: sign + 10 digits + NUL
        self.assertEqual(far[0x9B3720], 24)  # 11 literal + 11 decimal + NUL
        self.assertFalse(rows)

    def test_decimal_span_does_not_cover_a_direct_field(self):
        self.site(0x987654, 0x543210, 0x543250, 0x856789,
                  b'Checkpoint %d')
        self.orig.direct[0x987654 + 0x14][(4, 'r', 'd')].add(0x500000)
        self.assertNotIn(0x987654, self.mapped()[0])

    def test_decimal_format_rejects_other_or_wider_conversions(self):
        for text in (b'%s', b'%%', b'%d%d', b'%10d', b'%.1d', b'%u'):
            with self.subTest(text=text):
                self.site(0x9B41CC, 0x79E3A0, 0x79E408, 0x89D764, text)
                self.assertNotIn(0x9B41CC, self.mapped()[0])
                self.assertTrue(any(row[:3] == (0x9B41CC, 0x4647C0, 'stack')
                                    for row in self.mapped()[2]))
                self.orig.call_sites.pop((0x9B41CC, 0x4647C0, 'stack'))
                self.orig.passed.pop(0x9B41CC)

    def test_decimal_dispatch_and_division_mutations_keep_debt(self):
        self.site(0x9B41CC, 0x79E3A0, 0x79E408, 0x89D764, b'%d')
        for address in (*globalmap._FORMAT_DECIMAL_CELLS,
                        self.decimal_divide[0]):
            with self.subTest(address=address):
                previous = self.memory[address]
                self.memory[address] ^= 1
                self.assertNotIn(0x9B41CC, self.mapped()[0])
                self.memory[address] = previous

    def test_decimal_literal_segments_require_state0(self):
        self.site(0x9B41CC, 0x79E3A0, 0x79E408, 0x89D764,
                  b'prefix\n%d suffix')
        self.assertNotIn(0x9B41CC, self.mapped()[0])

    def test_collector_retains_unknown_format_and_pc(self):
        for fmt, expected in (('0x8b2a44', 0x8B2A44), ('eax', None)):
            side = globalmap.Side()
            globalmap._walk(side, [(0x7237E0, 'push', fmt),
                (0x7237E0, 'push', '0x9ab678'),
                (0x7237E0, 'call', '0x4647c0')], self.lay)
            self.assertEqual(side.call_sites[(0x9AB678, 0x4647C0, 'stack')],
                             {(0x7237E0, None, expected)})


if __name__ == "__main__":
    unittest.main()

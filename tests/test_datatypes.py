"""Узкий контраст свёртки индекса из LEA оригинала 0x00403023.

Запуск: PYTHONPATH=tools python3 tests/test_datatypes.py
"""
import collections
import struct
import unittest
from types import SimpleNamespace
from unittest.mock import patch

import nfsre.datatypes as datatypes
from nfsre.datatypes import Engine, Evidence, Profile, FLOAT, WIDTH


class EntryDecodeTest(unittest.TestCase):
    def setUp(self):
        self.fn, self.caller, self.site = 0x502520, 0x73B9C0, 0x73BB67
        e = self.engine = Engine.__new__(Engine)
        e.funcs = [(self.fn, 0x50257D), (self.caller, 0x73BBEF)]
        e.starts = dict(e.funcs)
        e.bodies, e.relocs = {}, {}
        e.vtables = {0x891394: 1}
        e._vtable_slots = lambda _table: (self.fn,) if e.binary.is_code(self.fn) else None
        e.entry_sources = {self.fn: [self.site]}
        raw = b"\xe8" + struct.pack("<i", self.fn - self.site - 5)
        e.binary = SimpleNamespace(read=lambda a, n: raw if a == self.site
                                   and n == 5 else None,
                                   is_code=lambda a: a == self.fn)
        e.lay = SimpleNamespace(section=lambda a: None)
        self.common = [
            self.insn(0x502525, 2, "test", "ebx,ebx"),
            self.insn(0x502527, 1, "push", "ebp"),
            self.insn(0x502528, 1, "push", "esi"),
            self.insn(0x50253B, 1, "push", "edi"),
            self.insn(0x502547, 4, "mov", "eax,DWORD PTR [esp+0x24]"),
        ]
        self.global_body = [self.insn(0x502522, 1, "pop", "esp")]
        self.global_body += self.common
        self.local_body = [self.insn(self.fn, 1, "push", "ebx"),
                           self.insn(0x502521, 4, "mov",
                                     "ebx,DWORD PTR [esp+0x8]")]
        self.local_body += self.common
        self.caller_body = [self.insn(self.caller, 1, "nop", ""),
                            self.insn(self.site, 5, "call", "0x502520")]

    @staticmethod
    def insn(va, size, mnem, ops):
        return SimpleNamespace(va=va, size=size, end=va + size,
                               mnem=mnem, ops=ops)

    def load(self, caller_stream=None):
        stream = self.global_body + (caller_stream or self.caller_body)
        def decode(_binary, start, end):
            return self.local_body if start == self.fn else self.caller_body
        with patch.object(datatypes, "stream_text", return_value=iter(stream)):
            with patch.object(datatypes, "disassemble", side_effect=decode,
                              create=True):
                self.engine.load()

    def test_original_rel32_entry_restores_P5_instead_of_P7(self):
        self.load()
        regs, stack = {"esp": ("S", 0, 0)}, {}
        for _pc, mnem, parts in self.engine.bodies[self.fn]:
            self.engine._effects(mnem, parts, regs, stack)
        self.assertEqual(regs["eax"], ("P", 5, 0))
        self.assertEqual(regs["esp"], ("S", 0, -16))

    def test_relocated_code_pointer_proves_entry_without_call(self):
        self.engine.entry_sources = {}
        # Validated vtable slot plus original HIGHLOW code-pointer value.
        self.engine.relocs = {0x891394: self.fn}
        self.load()
        self.assertEqual(self.engine.bodies[self.fn][0][0], self.fn)

    def test_unclassified_relocated_pointer_preserves_entry(self):
        self.engine.entry_sources = {}
        self.engine.vtables = {}
        self.engine.relocs = {0x8EE730: self.fn}
        self.load()
        self.assertEqual(self.engine.bodies[self.fn][0][0], 0x502522)

    def test_relocated_data_target_does_not_prove_code_entry(self):
        self.engine.entry_sources = {}
        self.engine.relocs = {0x891394: self.fn}
        self.engine.binary.is_code = lambda _a: False
        self.load()
        self.assertEqual(self.engine.bodies[self.fn][0][0], 0x502522)

    def test_unproven_start_preserves_existing_body(self):
        self.engine.entry_sources = {}
        self.load()
        self.assertEqual(self.engine.bodies[self.fn][0][0], 0x502522)

    def test_address_like_contents_without_relocation_do_not_prove_entry(self):
        self.engine.entry_sources = {}
        self.engine.binary.u32 = lambda _a: self.fn
        self.load()
        self.assertEqual(self.engine.bodies[self.fn][0][0], 0x502522)

    def test_wrong_rel32_target_does_not_trust_xref(self):
        self.engine.binary.read = lambda _a, _n: b"\xe8\x00\x00\x00\x00"
        self.load()
        self.assertEqual(self.engine.bodies[self.fn][0][0], 0x502522)

    def test_rel32_bytes_inside_caller_instruction_do_not_prove_entry(self):
        self.caller_body[-1] = self.insn(self.site - 1, 6, "mov",
                                       "eax,0x502520")
        self.load()
        self.assertEqual(self.engine.bodies[self.fn][0][0], 0x502522)

    def test_unsynchronized_caller_does_not_prove_entry(self):
        self.load([self.insn(self.caller + 1, 1, "nop", ""),
                   self.caller_body[-1]])
        self.assertEqual(self.engine.bodies[self.fn][0][0], 0x502522)

    def test_already_aligned_body_does_not_redecode(self):
        self.global_body = self.local_body
        with patch.object(datatypes, "stream_text",
                          return_value=iter(self.global_body + self.caller_body)):
            with patch.object(datatypes, "disassemble",
                              side_effect=AssertionError("unexpected decode"),
                              create=True):
                self.engine.load()
        self.assertEqual(self.engine.bodies[self.fn][0][0], self.fn)


class LeaIndexTest(unittest.TestCase):
    def setUp(self):
        self.engine = Engine.__new__(Engine)
        self.engine.lay = SimpleNamespace(
            section=lambda a: "rdata" if 0x880000 <= a < 0x900000 else
            "data" if 0x900000 <= a < 0xA00000 else None)
        self.engine.ev = Evidence()
        self.engine.stats = collections.Counter()

    def address(self, op, regs):
        return self.engine.address(self.engine.mem(op), regs)

    def two_leas(self, index):
        regs = {"esi": ("A", 0x910000)}
        if index is not None:
            regs["ecx"] = index
        self.engine._effects("lea", ("eax", "[ecx+ecx*2]"), regs, {})
        first = regs.get("eax")
        self.engine._effects("lea", ("eax", "[esi+eax*8+0x8]"), regs, {})
        return first, regs.get("eax")

    def test_raw_argument_is_one_index(self):
        first, result = self.two_leas(("P", 1, 0))
        self.assertEqual(first, ("M", 3))
        self.assertEqual(result, ("I", 0x910008, 24))
        self.engine.record(0x403010, Profile(), result, 4, WIDTH)
        self.assertEqual(dict(self.engine.ev.arrays[0x910008]),
                         {(24, 4, WIDTH): [0x403010]})
        self.assertFalse(self.engine.ev.cells)

    def test_previously_scaled_index(self):
        self.assertEqual(self.two_leas(("M", 2)),
                         (("M", 6), ("I", 0x910008, 48)))

    def test_unknown_same_register_keeps_existing_scale(self):
        self.assertEqual(self.two_leas(None),
                         (("M", 3), ("I", 0x910008, 24)))

    def test_constant_index_keeps_exact_cell(self):
        self.assertEqual(self.two_leas(("N", 2)),
                         (("N", 6), ("A", 0x910038)))
        self.assertEqual(self.address("[ecx+ecx*2]",
                                     {"ecx": ("N", 0xFFFFFFFF)}),
                         ("N", 0xFFFFFFFD))

    def test_argument_base_receives_array_step(self):
        result = self.address("[esi+eax*8+0x8]",
                              {"esi": ("P", 0, 0), "eax": ("M", 3)})
        profile = Profile()
        self.engine.record(0x403010, profile, result, 4, WIDTH)
        self.assertEqual(profile.uses, {(0, 8, 24, 4, WIDTH)})

    def test_original_global_reader_has_twelve_byte_records(self):
        # Address-bearing instructions of the original 0x0040A930.
        fn = 0x40A930
        self.engine.bodies = {fn: [
            (0x40A930, "mov", ("eax", "DWORD PTR [esp+0x4]")),
            (0x40A93C, "lea", ("eax", "[eax+eax*2]")),
            (0x40A93F, "fmul", ("DWORD PTR [eax*4+0x890e28]",)),
            (0x40A946, "lea", ("eax", "[eax*4+0x890e28]")),
            (0x40A953, "fmul", ("DWORD PTR [eax+0x4]",)),
            (0x40A95D, "fmul", ("DWORD PTR [eax+0x8]",)),
            (0x40A963, "ret", ("0xc",)),
        ]}
        self.engine._run(fn, Profile())
        self.assertEqual(dict(self.engine.ev.arrays), {
            addr: {(12, 4, FLOAT): [fn]}
            for addr in (0x890E28, 0x890E2C, 0x890E30)
        })

    def test_independent_indices_are_not_one_scale(self):
        for other in (None, ("M", 2), ("M", 3)):
            regs = {"ecx": ("M", 2)}
            if other is not None:
                regs["edx"] = other
            self.assertIsNone(self.address("[ecx+edx*2]", regs))

    def test_nonzero_displacement_is_not_lost(self):
        self.assertEqual(self.address("[ecx+ecx*2+0x4]",
                                      {"ecx": ("M", 2)}), ("F", 6, 4))

    def test_original_affine_index_reaches_correct_global(self):
        regs = {"eax": ("P", 1, 0), "ecx": ("A", 0x91D928)}
        self.engine._effects("lea", ("edx", "[eax+eax*2+0xbd]"), regs, {})
        self.assertEqual(regs["edx"], ("F", 3, 0xBD))
        self.assertEqual(self.address("DWORD PTR [ecx+edx*4]", regs),
                         ("I", 0x91DC1C, 12))
        regs["ecx"] = ("P", 0, 0)
        self.assertEqual(self.address("DWORD PTR [ecx+edx*4]", regs),
                         ("Q", 0, 0x2F4, 12))

    def test_affine_offset_is_scaled_with_coefficient(self):
        for mnem, parts, expected in (
                ("imul", ("eax", "eax", "0x4"), ("F", 12, 0x2F4)),
                ("shl", ("eax", "0x3"), ("F", 24, 0x5E8)),
                ("lea", ("eax", "[eax+eax*2-0x1]"), ("F", 9, 0x236))):
            regs = {"eax": ("F", 3, 0xBD)}
            self.engine._effects(mnem, parts, regs, {})
            self.assertEqual(regs["eax"], expected)

    def test_affine_offset_survives_add_sub_and_global_base(self):
        regs = {"eax": ("M", 3)}
        self.engine._effects("add", ("eax", "0xbd"), regs, {})
        self.assertEqual(regs.get("eax"), ("F", 3, 0xBD))
        self.engine._effects("sub", ("eax", "0x1"), regs, {})
        self.assertEqual(regs["eax"], ("F", 3, 0xBC))
        self.engine._effects("add", ("eax", "0x910000"), regs, {})
        self.assertEqual(regs["eax"], ("I", 0x9100BC, 3))

    def test_independent_affine_indices_do_not_get_one_coefficient(self):
        self.assertIsNone(self.address("[ecx+edx*2+0x4]", {
            "ecx": ("F", 2, 8), "edx": ("F", 3, 12)}))

    def test_affine_values_at_different_paths_are_not_equal(self):
        self.assertIsNone(self.engine._widen(("F", 3, 0xBD),
                                             ("F", 3, 0xBE)))

    def test_shifted_argument_is_not_promoted_to_scalar(self):
        result = self.address("[ecx+ecx*2]", {"ecx": ("P", 1, 4)})
        self.assertNotEqual(result[0], "M")

    def test_loaded_or_global_address_is_not_promoted_to_scalar(self):
        for value in (("L", 0x910000), ("A", 0x910000)):
            result = self.address("[ecx+ecx*2]", {"ecx": value})
            self.assertTrue(result is None or result[0] != "M")

    def test_first_scan_match_merges_with_scaled_later_match(self):
        # 0x00531719/1C and 0x0073A032/35: first match has index zero;
        # the loop back edge loses the counter, and LEA still scales it.
        for fn, scale, field in ((0x5316A0, 4, 0x8F3AC4),
                                 (0x739FF0, 2, 0x9053E4)):
            with self.subTest(fn=hex(fn)):
                first = {"ecx": ("N", 0)}
                later = {}
                operand = f"[ecx+ecx*{scale}]"
                for regs in (first, later):
                    self.engine._effects("lea", ("eax", operand), regs, {})
                merged, _ = self.engine._merge((first, {}), later, {}, 0)
                step = (scale + 1) * 4
                self.assertEqual(merged.get("eax"), ("M", scale + 1))
                address = self.address(f"DWORD PTR [eax*4+0x{field:x}]",
                                       merged)
                self.assertEqual(address, ("I", field, step))

    def test_constant_merge_requires_matching_progression_residue(self):
        for a, b, expected in (
                (("N", 0), ("M", 5), ("M", 5)),
                (("N", 15), ("M", 5), ("M", 5)),
                (("N", 7), ("F", 3, 1), ("F", 3, 1)),
                (("N", 1), ("M", 5), None),
                (("N", 8), ("F", 3, 1), None),
                (("N", 0), ("N", 1), None),
                (("M", 3), ("M", 5), None),
                (("N", 0), ("A", 0x910000), None),
                (("N", 0), ("P", 1, 0), None)):
            self.assertEqual(self.engine._widen(a, b), expected)
            self.assertEqual(self.engine._widen(b, a), expected)

    def test_original_address_immediate_is_not_a_memory_access(self):
        # 0x004ABBB7 adds a table address to the scaled index; it never
        # reads the word at 0x00914560.
        fn = 0x4ABBB0
        self.engine.bodies = {fn: [
            (0x4ABBB0, "mov", ("eax", "DWORD PTR [esp+0x4]")),
            (0x4ABBB4, "shl", ("eax", "0x4")),
            (0x4ABBB7, "add", ("eax", "0x914560")),
            (0x4ABBBC, "ret", ()),
        ]}
        self.engine._run(fn, Profile())
        self.assertFalse(self.engine.ev.cells)
        self.assertIsNone(self.engine.mem("0x914560"))
        regs = {}
        self.engine._effects("mov", ("eax", "0x914560"), regs, {})
        self.assertEqual(regs["eax"], ("A", 0x914560))

    def test_absolute_memory_access_survives_address_immediate_rejection(self):
        for operand in ("DWORD PTR [0x914560]", "DWORD PTR ds:0x914560",
                        "DWORD PTR 0x914560", "ds:0x914560"):
            with self.subTest(operand=operand):
                fn = 0x403010
                self.engine.ev = Evidence()
                self.engine.bodies = {fn: [
                    (fn, "add", ("eax", operand)),
                    (fn + 7, "ret", ()),
                ]}
                self.engine._run(fn, Profile())
                self.assertEqual(dict(self.engine.ev.cells[0x914560]),
                                 {(4, "i"): [fn]})

    def test_segment_address_is_not_scalar(self):
        self.assertIsNone(self.address("fs:[ecx+ecx*2]",
                                      {"ecx": ("P", 1, 0)}))


class VtableEvidenceTest(unittest.TestCase):
    def setUp(self):
        e = self.engine = Engine.__new__(Engine)
        e.lay = SimpleNamespace(section=lambda a:
            "rdata" if 0x880000 <= a < 0x900000 else
            "data" if 0x910000 <= a < 0x920000 or 0x9000 <= a < 0xB000 else
            None)
        e.vtables = {0x8942F0: 5, 0x894238: 5}
        self.words = dict(zip(range(0x8942F0, 0x894304, 4),
                             (0x466190, 0x465800, 0x460B90, 0x460BA0, 0x463D60)))
        self.words.update(dict(zip(range(0x894238, 0x89424C, 4),
                                   (0x7C5200,) * 4 + (0x460730,))))
        e.starts = {fn: fn + 16 for fn in self.words.values()}
        e.binary = SimpleNamespace(u32=self.words.get,
                                   is_code=lambda a: a in e.starts)
        e.vtable_slots, e.vtable_summaries = {}, {}
        e.bodies, e.profiles, e.busy, e.relocs = {}, {}, set(), {}
        e.ev, e.stats = Evidence(), collections.Counter()
        self.body(0x463D40, [
            ("mov", ("eax", "ecx")),
            ("mov", ("DWORD PTR [eax]", "0x8942f0")),
            ("mov", ("DWORD PTR [eax+0x4]", "0x1")),
            ("mov", ("DWORD PTR [eax+0x8]", "0x0")),
            ("ret", ()),
        ])
        self.body(0x460750, [
            ("mov", ("DWORD PTR [ecx]", "0x894238")), ("ret", ()),
        ])

    def body(self, fn, instructions):
        self.engine.starts[fn] = fn + len(instructions)
        self.engine.bodies[fn] = [(fn + i, nm, parts)
                                  for i, (nm, parts) in enumerate(instructions)]

    def direct_call(self, target=0x463D40, object_va=0x910EE8):
        self.engine._vtable_call(0x884C30, 0x884C35, target,
                                 {0: ("A", object_va)}, False)
        return self.engine.ev.vtable_calls

    def test_real_constructor_alias_and_slots_are_proved(self):
        fact, = self.direct_call()
        self.assertEqual((fact.caller, fact.site, fact.callee, fact.object_va,
                          fact.offset, fact.vtable),
                         (0x884C30, 0x884C35, 0x463D40, 0x910EE8, 0, 0x8942F0))
        self.assertEqual(fact.slots[1], 0x465800)
        self.assertEqual(len(fact.slots), 5)

    def test_unrelated_eax_does_not_type_ecx(self):
        self.body(0x401000, [
            ("mov", ("eax", "0xa000")),
            ("mov", ("DWORD PTR [eax]", "0x8942f0")), ("ret", ()),
        ])
        self.assertFalse(self.direct_call(0x401000, 0x9000))

    def test_branches_calls_and_unknown_stores_are_unsupported(self):
        for instruction in (("je", ("0x401010",)),
                            ("jmp", ("0x401010",)),
                            ("call", ("0x463d40",)),
                            ("mov", ("DWORD PTR [edx]", "0x1"))):
            self.body(0x401000, [
                ("mov", ("DWORD PTR [ecx]", "0x8942f0")),
                instruction, ("ret", ()),
            ])
            self.engine.vtable_summaries.clear()
            self.assertFalse(self.direct_call(0x401000))

    def test_possible_alias_between_arguments_is_unsupported(self):
        self.body(0x401000, [
            ("mov", ("DWORD PTR [ecx]", "0x8942f0")),
            ("mov", ("eax", "DWORD PTR [esp+0x4]")),
            ("mov", ("DWORD PTR [eax]", "0x0")), ("ret", ()),
        ])
        self.assertFalse(self.direct_call(0x401000))

    def test_overlapping_byte_store_invalidates_vtable(self):
        self.body(0x401000, [
            ("mov", ("DWORD PTR [ecx]", "0x8942f0")),
            ("mov", ("BYTE PTR [ecx+0x1]", "0x0")), ("ret", ()),
        ])
        self.assertFalse(self.direct_call(0x401000))

    def test_bad_slot_and_readonly_object_do_not_create_facts(self):
        self.words[0x8942F4] = 0x1234
        self.assertFalse(self.direct_call())
        self.engine.vtable_slots.clear()
        self.engine.vtable_summaries.clear()
        self.words[0x8942F4] = 0x465800
        self.assertFalse(self.direct_call(object_va=0x894400))

    def test_future_callback_preserves_initial_call_fact(self):
        self.body(0x884C30, [
            ("mov", ("ecx", "0x910ee8")),
            ("call", ("0x463d40",)),
            ("push", ("0x88dfd0",)),
            ("call", ("0x7c5df0",)), ("pop", ("ecx",)), ("ret", ()),
        ])
        self.body(0x88DFD0, [
            ("mov", ("ecx", "0x910ee8")), ("jmp", ("0x460750",)),
        ])
        self.engine.profile(0x884C30)
        first = frozenset(self.engine.ev.vtable_calls)
        self.assertEqual(len(first), 1)
        self.engine.profile(0x88DFD0)
        self.assertTrue(first <= self.engine.ev.vtable_calls)
        self.assertEqual({f.vtable for f in self.engine.ev.vtable_calls},
                         {0x8942F0, 0x894238})
        self.assertEqual(len(self.engine.ev.vtable_calls), 2)
        self.engine.ev.vtable_calls.clear()
        self.engine.profiles.clear()
        self.engine.profile(0x88DFD0)
        self.engine.profile(0x884C30)
        self.assertTrue(first <= self.engine.ev.vtable_calls)
        self.assertEqual(len(self.engine.ev.vtable_calls), 2)

    def test_indirect_call_is_not_resolved_by_another_site_fact(self):
        initial = set(self.direct_call())
        self.body(0x401000, [
            ("mov", ("ecx", "0x910ee8")),
            ("mov", ("eax", "DWORD PTR [ecx]")),
            ("call", ("DWORD PTR [eax+0x4]",)), ("ret", ()),
        ])
        self.engine.profile(0x401000)
        self.assertEqual(self.engine.ev.vtable_calls, initial)
        self.assertNotIn(0x465800, self.engine.profiles)


if __name__ == "__main__":
    unittest.main(verbosity=2)

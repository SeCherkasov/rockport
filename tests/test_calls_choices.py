"""Слитый call с CFG-целями отличается от одного имени с несколькими адресами."""
import contextlib
import io
import sqlite3
import unittest
from types import SimpleNamespace
from unittest.mock import patch

from nfsre import cli

ENTRY = 0x00525C20
PUSH = 0x005257F0
SWITCH = 0x00525940
THIRD = 0x00450300
BASE = 0x00B10000


def merged_call(second=SWITCH, register="edx", repeat=1, clobber=False):
    stream = [(BASE, "test", "esi,esi"),
              (BASE + 2, "je", hex(BASE + 12)),
              (BASE + 4, "mov", f"{register},{hex(PUSH)}"),
              (BASE + 9, "jmp", hex(BASE + 17)),
              (BASE + 12, "mov", f"{register}," +
               (hex(second) if second is not None else "DWORD PTR [esi]"))]
    address = BASE + 17
    if clobber:
        stream.append((address, "call", hex(THIRD)))
        address += 5
    for _ in range(repeat):
        stream.append((address, "call", register))
        address += 2
    stream.append((address, "ret", ""))
    return stream


def check_calls(stream, original_targets=(PUSH, SWITCH), shared=False):
    """Настоящий cmd_calls; изолированы лишь образ, БД и карта исходников."""
    con = sqlite3.connect(":memory:")
    con.execute("CREATE TABLE func (va INTEGER, end INTEGER)")
    for address in (ENTRY, PUSH, SWITCH):
        con.execute("INSERT INTO func VALUES (?, ?)", (address, address + 0x200))
    bodies = {"Fixture()": stream}
    replacements = {ENTRY: "Fixture"}
    if shared:
        bodies["Shared()"] = [(0x00B30000, "ret", "")]
        replacements.update({PUSH: "Shared", SWITCH: "Shared"})

    def disassemble(_binary, address, _end):
        targets = original_targets if address == ENTRY else ()
        for index, target in enumerate(targets):
            yield SimpleNamespace(va=address + index * 5, mnem="call", ops=hex(target))
        yield SimpleNamespace(va=address + len(targets) * 5, mnem="ret", ops="")

    output = io.StringIO()
    dependencies = [patch.object(cli, "_db", return_value=con),
                    patch.object(cli, "Binary", return_value=object()),
                    patch.object(cli, "_exe_path", return_value="fixture.exe"),
                    patch.object(cli.twinsmod, "canon", return_value={}),
                    patch.object(cli, "twin_homes", return_value={}),
                    patch.object(cli.callsmod, "outgoing", return_value={}),
                    patch.object(cli.callsmod, "load_baseline", return_value={}),
                    patch.object(cli.callsmod, "load_mark", return_value=0),
                    patch.object(cli.convsmod, "sources", return_value=[]),
                    patch.object(cli.widthmod, "module_bodies", return_value=bodies),
                    patch.object(cli.widthmod, "replacements", return_value=replacements),
                    patch.object(cli, "disassemble", side_effect=disassemble)]
    try:
        with contextlib.ExitStack() as stack:
            for dependency in dependencies:
                stack.enter_context(dependency)
            stack.enter_context(contextlib.redirect_stdout(output))
            try:
                cli.cmd_calls(SimpleNamespace(asi="fixture.exe", limit=0))
                rc = 0
            except SystemExit as error:
                rc = error.code
    finally:
        con.close()
    return rc, output.getvalue()


class CallsChoicesTest(unittest.TestCase):
    def test_playmovie_merged_site_keeps_both_targets(self):
        rc, text = check_calls(merged_call())
        self.assertEqual(rc, 0, text)
        self.assertIn("вызовы совпали полностью: 1", text)

    def test_missing_switch_still_fails(self):
        rc, text = check_calls(merged_call(second=PUSH))
        self.assertEqual(rc, 2, text)
        self.assertIn("не зовём 0x00525940", text)

    def test_wrong_alternative_is_missing_and_extra(self):
        rc, text = check_calls(merged_call(second=THIRD))
        self.assertEqual(rc, 2, text)
        self.assertIn("не зовём 0x00525940", text)
        self.assertIn("мы зовём то, чего он не зовёт: 1 вызовов", text)

    def test_unknown_path_does_not_invent_targets(self):
        rc, text = check_calls(merged_call(second=None))
        self.assertEqual(rc, 2, text)
        self.assertIn("не зовём 0x005257f0", text)
        self.assertIn("мы не зовём того, что зовёт он: 2 вызовов", text)
        self.assertIn("разошлось число косвенных вызовов: 1 тел", text)

    def test_call_clobber_does_not_preserve_edx(self):
        rc, text = check_calls(merged_call(clobber=True), (PUSH, SWITCH, THIRD))
        self.assertEqual(rc, 2, text)
        self.assertIn("разошлось число косвенных вызовов: 1 тел", text)

    def test_repeated_sites_keep_multiplicity(self):
        rc, text = check_calls(merged_call(register="ebx", repeat=2),
                              (PUSH, SWITCH, PUSH, SWITCH))
        self.assertEqual(rc, 0, text)

    def test_covers_still_selects_one_target(self):
        stream = [(BASE, "call", "0xb30000"), (BASE + 5, "ret", "")]
        rc, text = check_calls(stream, shared=True)
        self.assertEqual(rc, 2, text)
        self.assertIn("не зовём 0x00525940", text)
        self.assertNotIn("не зовём 0x005257f0", text)


if __name__ == "__main__":
    unittest.main()

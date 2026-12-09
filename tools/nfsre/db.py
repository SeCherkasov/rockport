"""The SQLite database used to navigate the binary.

The database is derived entirely from speed.exe and rebuilds in a minute, so
it is not kept in git. Only data/symbols.txt lives in git — our manual work.
"""

from __future__ import annotations

import sqlite3
from pathlib import Path

from .analyze import Analysis
from .binary import Binary

SCHEMA = """
PRAGMA journal_mode = OFF;
PRAGMA synchronous = OFF;

CREATE TABLE meta (key TEXT PRIMARY KEY, value TEXT);

CREATE TABLE section (
    name TEXT, va INTEGER, vsize INTEGER,
    raw_off INTEGER, raw_size INTEGER,
    executable INTEGER, writable INTEGER
);

CREATE TABLE func (
    va INTEGER PRIMARY KEY,
    end INTEGER, size INTEGER, insns INTEGER,
    name TEXT,                -- from data/symbols.txt, NULL while unnamed
    seed TEXT,                -- why this was taken for a function start
    calls_out INTEGER, calls_in INTEGER,
    indirect_calls INTEGER,
    n_strings INTEGER,
    status TEXT DEFAULT 'todo'   -- todo | wip | done
);
CREATE INDEX func_size ON func(size);
CREATE INDEX func_callsin ON func(calls_in);
CREATE INDEX func_status ON func(status);

CREATE TABLE xref (src INTEGER, dst INTEGER, kind TEXT);
CREATE INDEX xref_src ON xref(src);
CREATE INDEX xref_dst ON xref(dst);

CREATE TABLE str (va INTEGER PRIMARY KEY, len INTEGER, kind TEXT, text TEXT);

CREATE TABLE imp (iat_va INTEGER PRIMARY KEY, dll TEXT, name TEXT);

CREATE TABLE vtable (va INTEGER PRIMARY KEY, n_entries INTEGER);
CREATE TABLE vtable_entry (vtable_va INTEGER, idx INTEGER, target INTEGER);
CREATE INDEX vtable_entry_target ON vtable_entry(target);
"""


def build(binary: Binary, analysis: Analysis, path: str | Path,
          names: dict[int, str] | None = None,
          sizes: dict[int, int] | None = None) -> Path:
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    if path.exists():
        path.unlink()
    names = names or {}
    sizes = sizes or {}

    con = sqlite3.connect(path)
    con.executescript(SCHEMA)

    con.executemany("INSERT INTO meta VALUES (?,?)", [
        ("binary", binary.path.name),
        ("sha256", binary.sha256),
        ("build", binary.build or "unknown"),
        ("image_base", hex(binary.image_base)),
        ("entry_point", hex(binary.entry_point)),
    ])

    con.executemany("INSERT INTO section VALUES (?,?,?,?,?,?,?)", [
        (s.name, s.va, s.vsize, s.raw_off, s.raw_size, int(s.executable), int(s.writable))
        for s in binary.sections
    ])

    # A size given by hand in data/symbols.txt wins: it was read off the
    # disassembly, while the analysis only guesses where a function ends.
    #
    # Which is exactly why every one of them is reported when it disagrees.
    # A hand size is a lock on a boundary somebody measured, not a preference:
    # if the analysis has since learnt to find that boundary itself, the two
    # must agree, and if they do not, one of them is wrong and it is not always
    # the analysis. Silence here once let a dozen mistyped sizes override
    # correct results.
    conflicts = []

    def bounds(fn):
        manual = sizes.get(fn.va, 0)
        if not manual:
            return (fn.end, fn.size)
        if manual != fn.size:
            conflicts.append((fn.va, manual, fn.size))
        return (fn.va + manual, manual)

    con.executemany("INSERT INTO func VALUES (?,?,?,?,?,?,?,?,?,?,?)", [
        (fn.va, *bounds(fn), fn.insns, names.get(fn.va), fn.seed,
         len(fn.calls_out), len(analysis.callers.get(fn.va, ())),
         fn.indirect_calls, len(fn.string_refs), 'todo')
        for fn in analysis.functions.values()
    ])

    if analysis.data_names:
        print(f"  имён из symbols.txt вне кода: {len(analysis.data_names)}"
              " — таблицы, vtable и глобали; функциями не считаются")

    if conflicts:
        print(f"  ВНИМАНИЕ: размеров из symbols.txt, не совпавших с анализом: {len(conflicts)}")
        for va, manual, found in sorted(conflicts):
            name = names.get(va, "?")
            print(f"    0x{va:08X}  вручную {manual}, анализ {found}   {name}")
        print("    Победило значение из symbols.txt. Проверьте, чьё верно.")

    # Байты кода вне всякой записи -- вне знаменателя `make stat` и вне
    # всех проверок. До 30 сентября 2026 их было 1 603 в 49 дырах за
    # ручными размерами, и ничто о них не говорило. Набивка (`int3`, `nop`,
    # нули, `lea r,[r+0]`) и пять байт мусора за 0x0040174A -- не код.
    spans = sorted((fn.va, fn.va + (sizes.get(fn.va) or fn.size))
                   for fn in analysis.functions.values())
    fillers = (b"\x8d\xa4\x24\x00\x00\x00\x00", b"\x8d\x64\x24\x00",
               b"\x8d\x49\x00", b"\x8b\xff")
    holes = []
    for sec in binary.sections:
        if not sec.executable:
            continue
        cur = sec.va
        for lo, hi in spans + [(sec.end, sec.end)]:
            if hi <= sec.va or lo > sec.end:
                continue
            if lo > cur:
                raw = binary.read(cur, lo - cur) or b""
                for f in fillers:
                    raw = raw.replace(f, b"")
                raw = raw.strip(b"\xcc\x90\x00")
                if raw and raw != bytes.fromhex("ac6a8266"):
                    holes.append((cur, lo - cur))
            cur = max(cur, hi)
    if holes:
        print(f"  ВНИМАНИЕ: код вне записей базы, дыр: {len(holes)}")
        for va, n in holes:
            print(f"    0x{va:08X}  {n} байт")

    con.executemany("INSERT INTO xref VALUES (?,?,?)", analysis.xrefs)

    con.executemany("INSERT INTO str VALUES (?,?,?,?)", [
        (va, len(text), kind, text) for va, (text, kind) in analysis.strings.items()
    ])

    con.executemany("INSERT INTO imp VALUES (?,?,?)", binary.imports())

    con.executemany("INSERT INTO vtable VALUES (?,?)",
                    [(va, len(e)) for va, e in analysis.vtables.items()])
    con.executemany("INSERT INTO vtable_entry VALUES (?,?,?)", [
        (va, i, t) for va, entries in analysis.vtables.items() for i, t in enumerate(entries)
    ])

    con.commit()
    con.close()
    return path


def connect(path: str | Path) -> sqlite3.Connection:
    con = sqlite3.connect(path)
    con.row_factory = sqlite3.Row
    return con

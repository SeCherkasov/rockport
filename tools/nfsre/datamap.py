"""Данные образа: из чего состоят `.rdata` и `.data`, кто к ним обращается
и какая подсистема ими владеет.

Замер фазы 4. Код меряет `make stat`; данные в его знаменатель не входят
вовсе, и этот модуль -- их отдельный счёт.

Три вопроса:

- **из чего** состоят байты секций: импорт, таблицы виртуальных методов,
  строки, FuncInfo обвязки C++ EH со своими картами, нули и прочее;
- **кто обращается** к каждому адресу, который код оригинала называет:
  только наши подмены и мёртвая обвязка (адрес ничей, кроме нашего), живая
  обвязка, чужой код (почти весь -- рантайм MSVC), либо ссылка стоит вне
  всякого тела базы;
- **чей** он у нас: подсистемы `src/game/<подсистема>`, чьи исходники его
  упоминают. Одна подсистема -- владелец, доказанный механически; хабы
  (`msvc`, `stl`, `memory`, `string`) владельцем не считаются, как и в
  `make route`. Не владелец и `dead/`: его тела оригинал не исполняет, и
  адрес, который называют только они, -- данные мёртвого кода, а не чьи-то.
  До 28 сентября 2026 `dead/` здесь шёл подсистемой наравне с прочими.
"""
from __future__ import annotations

import bisect
import collections
import re
import sqlite3
import struct
from pathlib import Path

from . import eh as ehmod
from .binary import Binary
from .cppsrc import strip_comments

HUBS = {"runtime_support", "stl", "memory", "string"}
NOT_OWNERS = {"unknown", "dead"}
_ADDR = re.compile(r"0[xX]0*([89][0-9a-fA-F]{5})[uUlL]*\b")


class Layout:
    def __init__(self, con: sqlite3.Connection):
        rows = con.execute("SELECT name, va, vsize, raw_size FROM section")
        secs = {n: (va, vs, rs) for n, va, vs, rs in rows}
        va, vs, _ = secs[".rdata"]
        self.rdata = (va, va + vs)
        va, vs, rs = secs[".data"]
        self.data = (va, va + min(vs, rs))
        self.bss = (va + min(vs, rs), va + vs)

    def section(self, a: int) -> str | None:
        for name in ("rdata", "data", "bss"):
            lo, hi = getattr(self, name)
            if lo <= a < hi:
                return name
        return None


def eh_tables(binary: Binary, scaffold: ehmod.Scaffolding,
              done: set[int]) -> dict[int, bool]:
    """Байт FuncInfo или его карт -> мертва ли вся обвязка, что его читает."""
    out: dict[int, bool] = {}
    for stub, info in scaffold.stubs.items():
        states, unwind, tries, trymap = struct.unpack(
            "<IIII", binary.read(info + 4, 16))
        parts = [(info, 0x14), (unwind, 8 * states), (trymap, 20 * tries)]
        for k in range(tries):
            count, handlers = struct.unpack(
                "<iI", binary.read(trymap + 20 * k + 12, 8))
            parts.append((handlers, 16 * count))
        dead = scaffold.parent.get(stub) in done
        for a, n in parts:
            for b in range(a, a + n):
                out[b] = out.get(b, True) and dead
    return out


def byte_map(con: sqlite3.Connection, binary: Binary, lay: Layout,
             tables: dict[int, bool]) -> dict[str, collections.Counter]:
    """Секция -> вид байта -> число байт. Первый назвавший вид побеждает."""
    cover: dict[int, str] = {}

    def mark(a: int, n: int, kind: str) -> None:
        for b in range(a, a + n):
            cover.setdefault(b, kind)

    for (va,) in con.execute("SELECT iat_va FROM imp"):
        mark(va, 4, "импорт")
    for va, n in con.execute("SELECT va, n_entries FROM vtable"):
        mark(va, 4 * n, "vtable")
    for va, n in con.execute("SELECT va, len FROM str"):
        mark(va, n + 1, "строки")
    for b in tables:
        mark(b, 1, "обвязка EH")
    out: dict[str, collections.Counter] = {}
    for name in ("rdata", "data"):
        lo, hi = getattr(lay, name)
        blob = binary.read(lo, hi - lo)
        tally = out[name] = collections.Counter()
        for i in range(hi - lo):
            kind = cover.get(lo + i)
            if kind is None:
                kind = "нули" if blob[i] == 0 else "прочее"
            tally[kind] += 1
    return out


def accessors(con: sqlite3.Connection, lay: Layout):
    """Адрес данных -> тела, чьи инструкции его называют; и ссылки вне тел.

    Запись базы с затравкой `jump-table` или `text-data` -- данные внутри
    `.text`, а её «ссылки» -- дизассемблированные слова таблицы: они не
    считаются ни телами, ни ссылками вне тел.
    """
    funcs = con.execute("SELECT va, end, seed FROM func ORDER BY va").fetchall()
    starts = [f[0] for f in funcs]
    refs: dict[int, set[int]] = collections.defaultdict(set)
    loose: collections.Counter = collections.Counter()
    for src, dst in con.execute(
            "SELECT src, dst FROM xref WHERE kind IN ('data', 'string')"):
        if lay.section(dst) is None:
            continue
        k = bisect.bisect_right(starts, src) - 1
        if k >= 0 and funcs[k][0] <= src < funcs[k][1]:
            if funcs[k][2] in ("jump-table", "text-data"):
                continue
            refs[dst].add(funcs[k][0])
        else:
            loose[dst] += 1
    return refs, loose


def access_class(fs: set[int], loose: int, done: set[int],
                 dead: set[int], live_eh: set[int]) -> str:
    foreign = fs - done - dead
    if loose:
        return "ссылка вне тел"
    if not foreign:
        return "только наше"
    if foreign <= live_eh:
        return "живая обвязка"
    if fs & done:
        return "наше и чужое"
    return "только чужое"


def owners(root: Path, lay: Layout) -> dict[int, collections.Counter]:
    """Адрес данных -> подсистема -> число файлов, которые его упоминают."""
    out: dict[int, collections.Counter] = collections.defaultdict(
        collections.Counter)
    for path in sorted((root / "src" / "game").rglob("*.cpp")):
        sub = path.relative_to(root / "src" / "game").parts[0]
        text = strip_comments(path.read_text(errors="replace"))
        for a in {int(m, 16) for m in _ADDR.findall(text)}:
            if lay.section(a):
                out[a][sub] += 1
    return out


def owner_class(subs: collections.Counter) -> str:
    named = set(subs) - NOT_OWNERS - HUBS
    if not named:
        if set(subs) & HUBS:
            return "только хабы"
        return "только dead" if "dead" in subs else "только unknown"
    if len(named) == 1:
        return "одна подсистема"
    return "несколько подсистем"

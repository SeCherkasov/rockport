"""Адреса кода оригинала в его данных: что с ними будет без его `.text`.

Самозагрузка (`docs/ROADMAP.md`) кладёт по адресам `.text` оригинала
область переходников: `E9` на наше тело у каждого подменённого начала,
`int3` везде остальное. Указатель в данных на начало подменённой функции
работает тогда как есть; этот разбор отвечает, какие так не решаются.

Где лежат указатели, говорит таблица релокаций самого `speed.exe`. Каталог
её в заголовке снят, и загрузчик её не видит, но секция без имени по
`0x00A38000` -- полная `.reloc`. Релокация стоит ровно на каждом абсолютном
адресе образа, поэтому слово данных без неё не указатель, какое бы число в
нём ни лежало: сплошной просмотр слов принимал за указатели RVA таблицы
импорта, каталога ресурсов и байты строк.

Решает и тело короче пяти байт: своё тело под `NFS_BIND_ENTRY` (core/hook.h),
которое exe зовёт по имени адреса.

Мертва ячейка только одного рода: FuncInfo C++ EH и таблица областей SEH
подменённого родителя. Их называет кадр, а кадр строит пролог родителя, где
у нас стоит `E9`. Прочие таблицы читатель у оригинала не убивает: наша
подмена читателя читает ту же таблицу по тому же адресу (`Global<T>`).
Таблица кадра, которую называет наш модуль, тоже жива: голое тело строит
кадр оригинала с его таблицей (`msvc/crtstartup.cpp`), и её фильтр и
обработчик исполняются по адресам оригинала. В ASI они там есть, в своём
exe на их месте `int3` (29 сентября 2026: исключение в игре ушло в
фильтр `0x007C41E6` и зациклилось).
"""
from __future__ import annotations

import bisect
import collections
import sqlite3
import struct
from dataclasses import dataclass, field

from . import eh as ehmod
from .binary import Binary

# _SEH_prolog: builds an `_except_handler3` frame for its caller.
SEH_PROLOG = 0x0085EB3C

# Parent of a switch table whose reader sits in code nothing can reach.
UNREACHED = -1


def _rel32_targets(binary: Binary) -> set[int]:
    """Every `call`/`jmp`/`jcc rel32` target a byte scan of `.text` can
    find. The scan also reads bytes inside other instructions, so the set
    is too wide -- which only makes "nothing reaches it" harder to claim."""
    text = next(s for s in binary.sections if s.name == ".text")
    code = binary.read(text.va, text.vsize)
    out: set[int] = set()
    for i in range(len(code) - 5):
        if code[i] in (0xE8, 0xE9):
            out.add(text.va + i + 5 + struct.unpack_from("<i", code, i + 1)[0])
        elif code[i] == 0x0F and 0x80 <= code[i + 1] <= 0x8F and \
                i + 6 <= len(code):
            out.add(text.va + i + 6 + struct.unpack_from("<i", code, i + 2)[0])
    return out


def _unreached(binary: Binary, funcs: list, reloc_values: set[int],
               rel32: set[int], va: int) -> bool:
    """Код с `va` в зазоре базы недостижим: зазор начинается сразу за
    телом, которое кончается `ret`/`jmp`, и ни релокация, ни `rel32`, ни
    переход этого тела не ведут никуда от начала зазора до `va`."""
    from .disasm import disassemble

    k = bisect.bisect_right([f[0] for f in funcs], va) - 1
    if k < 0 or va < funcs[k][1]:
        return False
    start, end = funcs[k]
    body = disassemble(binary, start, end)
    if not body or not (body[-1].mnem.startswith("ret")
                        or body[-1].mnem == "jmp"):
        return False
    gap = range(end, va + 1)
    if any(v in gap for v in reloc_values) or any(t in gap for t in rel32):
        return False
    for ins in body:
        if ins.mnem.startswith("j") and ins.ops.startswith("0x"):
            if int(ins.ops.split()[0], 16) in gap:
                return False
    return True

def _tiny(binary: Binary, va: int) -> bool:
    """Кончается ли код с `va` возвратом раньше пяти байт: `E9` туда не
    встаёт, и область переходников такой цели не даёт. Это тела
    `xor eax,eax; ret` и `ret 4` из vtable, которых база не знает."""
    from .disasm import disassemble

    for ins in disassemble(binary, va, va + 5):
        if ins.mnem.startswith("ret"):
            return ins.va + ins.size - va < 5
        if ins.mnem.startswith("j") or ins.mnem == "call":
            return False
    return False


@dataclass
class Report:
    sites: int = 0
    # (секция ячейки, вид ячейки, вид цели) -> ячеек
    tally: collections.Counter = field(default_factory=collections.Counter)
    # ячейка -> (цель, вид ячейки, вид цели)
    debt: dict[int, tuple[int, str, str]] = field(default_factory=dict)
    # ячейки vtable базы без релокации: таблица в базе шире настоящей
    unrelocated_vtable: list[tuple[int, int, int]] = field(
        default_factory=list)
    # таблица кадра или switch, чей читатель мёртв: начало -> конец
    # (для nfsre deaddata: отрезать её от живого соседа по объекту карты)
    dead_tables: dict[int, int] = field(default_factory=dict)


START_DONE = "начало подменённого"
TINY = "тело короче пяти байт"
TINY_PLACED = "тело короче пяти байт, NFS_BIND_ENTRY"
TEXT_DATA = "данные в .text"
DATA_PLACED = "данные в .text в textdata.S"
CODE_PLACED = "вход посреди голого тела, NFS_ASM_ENTRY"
START_FREE = "начало неподменённого"
INSIDE = "внутрь тела"
GAP = "зазор"
DEAD = "мертва: родитель подменён"
DEAD_UNREACHED = "мертва: читатель недостижим"
REMOVED = "снята: объект данных мёртв (removed.txt)"


def _in_data(data: dict[int, int], va: int) -> bool:
    return any(lo <= va < lo + size for lo, size in data.items())


def scan(binary: Binary, con: sqlite3.Connection, done: set[int],
         placed: set[int] = frozenset(),
         data: dict[int, int] | None = None,
         code_starts: set[int] = frozenset(),
         named: set[int] = frozenset(),
         removed: list[tuple[int, int]] = ()) -> Report:
    """`named` -- адреса игры, которые называет наш модуль: таблица
    кадра, названная им самим или своей заглушкой, не мертва. `placed` -- адреса тел короче пяти байт, написанных своими
    (`NFS_BIND_ENTRY`), `data` -- записи данных в `.text` с их
    длинами (`src/selfboot/textdata.S`), `code_starts` -- входы посреди
    наших голых копий (`NFS_ASM_ENTRY`, core/original.h); всё это сверяет
    `make trampolines`. `removed` -- объекты копии данных, снятые из
    своего exe как мёртвые (src/selfboot/data/removed.txt): ячейки в них
    не долг, их в exe нет."""
    data = data or {}
    text = next(s for s in binary.sections if s.name == ".text")
    funcs = con.execute("SELECT va, end FROM func ORDER BY va").fetchall()
    starts = [f[0] for f in funcs]
    ends = dict(funcs)
    # Records that are data, not code: they go with the blob as bytes.
    text_data = {va for (va,) in con.execute(
        "SELECT va FROM func WHERE seed IN ('jump-table', 'text-data')")}

    def body_of(va: int) -> int | None:
        k = bisect.bisect_right(starts, va) - 1
        if k >= 0 and va < funcs[k][1]:
            return funcs[k][0]
        return None

    def target_kind(value: int) -> str:
        if value in done:
            return START_DONE
        if value in placed:
            return TINY_PLACED
        if value in code_starts:
            return CODE_PLACED
        if _in_data(data, value):
            return DATA_PLACED
        if value in text_data:
            return TEXT_DATA
        if _tiny(binary, value):
            return TINY
        if value in ends:
            return START_FREE
        return INSIDE if body_of(value) is not None else GAP

    removed = sorted(removed)
    gone_starts = [a for a, _ in removed]
    sites = binary.relocations()
    reloc = set(sites)
    rep = Report(sites=len(sites))

    # Cell kind, and for frame tables the parent whose frame names it.
    cell: dict[int, str] = {}
    parent: dict[int, int | None] = {}

    for vt, idx in con.execute(
            "SELECT vtable_va, idx FROM vtable_entry ORDER BY vtable_va, idx"):
        at = vt + 4 * idx
        cell[at] = "vtable"
        if at not in reloc:
            rep.unrelocated_vtable.append((vt, idx, binary.u32(at)))

    scaffold = ehmod.scan(binary, con)
    for stub, info in scaffold.stubs.items():
        states, unwind, tries, trymap = struct.unpack(
            "<IIII", binary.read(info + 4, 16))
        owner = (None if stub in named or info in named
                 else scaffold.parent.get(stub))
        # FuncInfo itself: seven words, one more per later magic.
        magic = binary.u32(info)
        parts = [(info, 0x1C + 4 * max(0, magic - 0x19930520)),
                 (unwind, 8 * states), (trymap, 20 * tries)]
        for k in range(states):
            cell[unwind + 8 * k + 4] = "FuncInfo: размотка"
            parent[unwind + 8 * k + 4] = owner
        for k in range(tries):
            _, _, _, count, handlers = struct.unpack(
                "<iiiiI", binary.read(trymap + 20 * k, 20))
            parts.append((handlers, 16 * count))
            for c in range(count):
                cell[handlers + 16 * c + 12] = "FuncInfo: catch"
                parent[handlers + 16 * c + 12] = owner
        if owner in done:
            for at, size in parts:
                if at and size:
                    rep.dead_tables[at] = at + size

    # SEH scope tables: `push <table>; push _except_handler3` in the
    # parent's prologue. A level is three words (outer level, filter,
    # handler); levels run while their code words are relocated, and stop
    # at the next table so that one parent does not claim its neighbour.
    code = binary.read(text.va, text.vsize)
    tail = b"\x68" + struct.pack("<I", ehmod.EXCEPT_HANDLER3)
    tables: dict[int, set[int | None]] = collections.defaultdict(set)
    j = code.find(tail)
    while j >= 0:
        if j >= 5 and code[j - 5] == 0x68:
            tables[struct.unpack_from("<I", code, j - 4)[0]].add(
                body_of(text.va + j))
        j = code.find(tail, j + 1)
    # The same frame built by `_SEH_prolog`: `push <table>; call
    # 0x0085EB3C`, which pushes `_except_handler3` itself.
    j = code.find(b"\x68")
    while 0 <= j <= len(code) - 10:
        if code[j + 5] == 0xE8:
            rel = struct.unpack_from("<i", code, j + 6)[0]
            if text.va + j + 10 + rel == SEH_PROLOG:
                tables[struct.unpack_from("<I", code, j + 1)[0]].add(
                    body_of(text.va + j))
        j = code.find(b"\x68", j + 1)
    # Switch tables in the data sections: `jmp [r*4+base]` whose disp32 is
    # relocated names the base; the table runs while its words are
    # relocated code addresses and stops at the next base. It is read by
    # that jump alone, so it dies with the reader's body -- replaced, or
    # sitting in code nothing reaches (the CRT's `_adj_fdiv_r` dispatcher
    # at 0x007D8DD7, table 0x00906DBE).
    reloc_values = {binary.u32(r) for r in sites}
    rel32: set[int] | None = None
    bases: dict[int, int] = {}
    for r in sites:
        at = r - 3
        if not text.va <= at < text.end or binary.read(at, 2) != b"\xff\x24":
            continue
        if binary.read(at + 2, 1)[0] & 0xC7 != 0x85:   # [idx*4+disp32]
            continue
        base = binary.u32(r)
        sec = binary.section_of(base)
        if sec is None or sec.executable:
            continue
        owner = body_of(at)
        if owner is None:
            if rel32 is None:
                rel32 = _rel32_targets(binary)
            if _unreached(binary, funcs, reloc_values, rel32, at):
                owner = UNREACHED
        bases[base] = owner
    for base, owner in bases.items():
        cellva = base
        while cellva in reloc and text.va <= binary.u32(cellva) < text.end:
            if cellva != base and cellva in bases:
                break
            cell[cellva] = "таблица switch"
            parent[cellva] = owner
            cellva += 4
        if owner in done or owner == UNREACHED:
            rep.dead_tables[base] = cellva

    for table, owners in tables.items():
        # One table shared by several parents dies only with all of them.
        owner = (next(iter(owners)) if len(owners) == 1
                 else None if not owners <= done else min(owners))
        if table in named:
            owner = None
        k = 0
        while True:
            level = table + 12 * k
            if k and level in tables:
                break
            words = [level + 4, level + 8]
            if not any(w in reloc for w in words):
                break
            for w in words:
                cell[w] = "SEH: таблица областей"
                parent[w] = owner
            k += 1
        if k and owner in done:
            rep.dead_tables[table] = table + 12 * k

    for r in sites:
        s = binary.section_of(r)
        if s is None or s.executable:
            continue
        value = binary.u32(r)
        if not text.va <= value < text.end:
            continue
        kind = cell.get(r, "прочее")
        target = target_kind(value)
        k = bisect.bisect_right(gone_starts, r) - 1
        if k >= 0 and r < removed[k][0] + removed[k][1]:
            target = REMOVED
        elif target != START_DONE and r in parent:
            if parent[r] in done:
                target = DEAD
            elif parent[r] == UNREACHED:
                target = DEAD_UNREACHED
        rep.tally[(s.name, kind, target)] += 1
        if target not in (START_DONE, TINY_PLACED, CODE_PLACED, DATA_PLACED,
                          DEAD, DEAD_UNREACHED, REMOVED):
            rep.debt[r] = (value, kind, target)
    return rep


def readers(con: sqlite3.Connection, cells: list[int],
            span: int = 256) -> dict[int, tuple[int | None, set[int]]]:
    """Ячейка -> (голова таблицы, тела оригинала, что её называют).

    Голова -- ближайший снизу адрес, который называет код оригинала, не
    дальше `span` байт: `jmp [eax*4+0x008C2240]` называет базу, а не
    ячейку. Подсказка для разбора долга, а не свидетельство смерти: наша
    подмена читателя читает ту же таблицу по тому же адресу.
    """
    funcs = con.execute("SELECT va, end FROM func ORDER BY va").fetchall()
    starts = [f[0] for f in funcs]
    out: dict[int, tuple[int | None, set[int]]] = {}
    for r in cells:
        row = con.execute(
            "SELECT MAX(dst) FROM xref WHERE kind = 'data' AND dst BETWEEN ? "
            "AND ?", (r - span, r)).fetchone()
        head = row[0] if row else None
        who: set[int] = set()
        if head is not None:
            for (src,) in con.execute(
                    "SELECT src FROM xref WHERE kind = 'data' AND dst = ?",
                    (head,)):
                k = bisect.bisect_right(starts, src) - 1
                if k >= 0 and src < funcs[k][1]:
                    who.add(funcs[k][0])
        out[r] = (head, who)
    return out


NAMED_BY_US = "таблицу называет наш модуль"
ORPHANED = "читатели подменены, модуль таблицу не называет"
LIVE_READER = "читатель не подменён"
NO_READER = "читателя нет в базе"


def verdict(head: int | None, who: set[int], cell: int, done: set[int],
            ours: list[int]) -> str:
    """Чья ячейка долга. `ours` -- отсортированные адреса игры, которые
    называет наш модуль (`consts.module_addresses`); годится любой от
    головы до ячейки включительно. Свёрнутую GCC базу разбор не видит,
    поэтому «не называет» -- подсказка, а не доказательство смерти."""
    if head is None or not who:
        return NO_READER
    if who - done:
        return LIVE_READER
    k = bisect.bisect_left(ours, head)
    if k < len(ours) and ours[k] <= cell:
        return NAMED_BY_US
    return ORPHANED


# Второй источник: адреса `.text`, которые называет наш модуль.
NUMBER = "число: у оригинала без релокации"
POINTER = "указатель: у оригинала релокация или call/jmp"
ABSENT = "у оригинала этого значения нет"
SERVICE = "служебный код модуля, не подмена"

# Дизассемблер тел оригинала: одни и те же вызываемые проходят много раз.
_BODIES: dict[int, list] = {}


def original_uses(binary: Binary, con: sqlite3.Connection, start: int,
                  values: set[int], reloc: set[int],
                  depth: int = 3) -> dict[int, set[str]]:
    """Как оригинал с `start` (и то, что он зовёт, на `depth` вызовов,
    как `consts.original_addresses`) держит каждое из `values`: целью
    `call`/`jmp rel32` или словом с релокацией -- указатель, словом без
    релокации -- число. Таблица релокаций полная, поэтому ответ точный."""
    from .consts import _addresses
    from .disasm import disassemble

    out: dict[int, set[str]] = collections.defaultdict(set)
    seen: set[int] = set()
    frontier = {start}
    for _ in range(depth):
        callees: set[int] = set()
        for va in frontier - seen:
            seen.add(va)
            if va not in _BODIES:
                row = con.execute("SELECT end FROM func WHERE va=?",
                                  (va,)).fetchone()
                _BODIES[va] = ([] if row is None
                               else disassemble(binary, va, row[0]))
            for ins in _BODIES[va]:
                # Any direct transfer: `call`, `jmp`, every `jcc` and
                # `loop` -- rel8/rel32 carry no relocation, yet the target
                # is code all the same.
                direct = ((ins.mnem == "call" or ins.mnem.startswith("j")
                           or ins.mnem.startswith("loop"))
                          and ins.ops.startswith("0x")
                          and " " not in ins.ops)
                if direct:
                    target = int(ins.ops, 16)
                    callees.add(target)
                    if target in values:
                        out[target].add(POINTER)
                    continue
                for v in _addresses(ins.ops) & values:
                    words = [r for r in range(ins.va, ins.end - 3)
                             if r in reloc and binary.u32(r) == v]
                    out[v].add(POINTER if words else NUMBER)
        frontier = callees - seen
        if not frontier:
            break
    return out


@dataclass
class ModuleRef:
    value: int
    users: set[str] = field(default_factory=set)
    verdict: str = ""
    target: str = ""


def module_refs(binary: Binary, con: sqlite3.Connection,
                module: dict[str, set[int]], by_name: dict[str, list[int]],
                find_symbol, done: set[int], placed: set[int],
                data: dict[int, int],
                code_starts: set[int] = frozenset()) -> list[ModuleRef]:
    """Адреса `.text` оригинала в нашем модуле, кроме начал подменённых.
    `by_name` -- имя подмены -> её адреса, `find_symbol` -- как `abi`
    находит символ модуля по имени подмены."""
    text = next(s for s in binary.sections if s.name == ".text")
    reloc = set(binary.relocations())
    refs: dict[int, ModuleRef] = {}
    for symbol, values in module.items():
        for v in values:
            if text.va <= v < text.end and v not in done:
                refs.setdefault(v, ModuleRef(v)).users.add(symbol)

    # Only the symbols that name such an address need an owner; searching
    # the whole module for each of 47 666 names takes minutes.
    users = {s: module[s] for r in refs.values() for s in r.users}
    owner: dict[str, list[int]] = {}
    for name, addresses in by_name.items():
        for symbol in find_symbol(users, name):
            owner.setdefault(symbol, []).extend(addresses)

    funcs = con.execute("SELECT va, end FROM func ORDER BY va").fetchall()
    starts = [f[0] for f in funcs]
    records = [(va, end) for va, end in con.execute(
        "SELECT va, end FROM func WHERE seed IN ('jump-table', 'text-data')")]

    def target_of(v: int) -> str:
        if v in placed:
            return TINY_PLACED
        if v in code_starts:
            return CODE_PLACED
        if _in_data(data, v):
            return DATA_PLACED
        if any(lo <= v < hi for lo, hi in records):
            return TEXT_DATA
        if _tiny(binary, v):
            return TINY
        k = bisect.bisect_right(starts, v) - 1
        if k >= 0 and v < funcs[k][1]:
            return START_FREE if funcs[k][0] == v else INSIDE
        return GAP

    for ref in refs.values():
        verdicts: set[str] = set()
        for symbol in ref.users:
            if symbol not in owner:
                verdicts.add(SERVICE)
                continue
            found: set[str] = set()
            for va in owner[symbol]:
                found |= original_uses(binary, con, va, {ref.value},
                                       reloc).get(ref.value, set())
            verdicts |= found or {ABSENT}
        ref.verdict = (POINTER if POINTER in verdicts
                       else " + ".join(sorted(verdicts)))
        if POINTER in verdicts:
            ref.target = target_of(ref.value)
    return sorted(refs.values(), key=lambda r: r.value)

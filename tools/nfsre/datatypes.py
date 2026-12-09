"""Типы данных оригинала по его же коду: карта свидетельств.

Копия `.rdata`, `.data` и bss оригинала пишется определениями C++
(`nfsre/datacpp.py`). Тип поля там -- только доказанный: здесь собираются
доказательства. Свидетель -- инструкция оригинала, обратившаяся к ячейке:

- `fld`/`fst`/`fadd`… и SSE `…ss`/`…sd` -- вещественное своей ширины
  (`float`, `double`, 80 бит);
- `fild`/`fist`…, `movsx`, `sar`, `idiv` -- целое со знаком;
- `movzx`, `shr`, `div`, `mul` -- целое без знака;
- прочая арифметика по памяти (`add`, `inc`, `and`, `cmp` с ненулевым
  числом…) -- целое, знак не доказан;
- ячейка, чьё значение стало базой обращения или целью `call` --
  указатель;
- `mov`, `push`, `cmp` с нулём -- только ширина.

Адрес ячейки берётся не только из операнда `ds:A`. Тело исполняется
моделью регистров по потоку управления: `mov esi,A` и дальше `[esi+8]`,
`lea eax,[A+ebx*4]`, `imul eax,eax,0x68; mov ecx,[eax+A]` -- массив с
шагом 0x68. Вызванная получает базу в `ecx` или на стеке: у каждого тела
есть профиль -- обращения относительно его аргументов (с глубиной через
его вызовы), и профиль накладывается на известный адрес у места вызова.
Ячейка с указателем в образе (по `.reloc` оригинала) ведёт к своей цели:
`mov eax,[A]; fld [eax+4]` -- свидетель и для `A`, и для цели.

Что модель не делает, и это надо помнить:

- стек после косвенного вызова и вызова импорта теряет счёт (сколько снимет
  вызванная, не видно): аргументы через `esp` после него не читаются,
  через `ebp` читаются;
- регистры при слиянии путей сравниваются значением: разные -- неизвестно;
- ответ вызванной (`eax`) известен, только если все её `ret` отдают один
  и тот же адрес или один аргумент со смещением.
"""
from __future__ import annotations

import bisect
import collections
import re
import sys
import threading
from dataclasses import dataclass, field

from .datamap import Layout
from .disasm import disassemble, stream_text

_REGS = ("eax", "ecx", "edx", "ebx", "esp", "ebp", "esi", "edi")
_SUB = {"al": "eax", "ah": "eax", "ax": "eax", "cl": "ecx", "ch": "ecx",
        "cx": "ecx", "dl": "edx", "dh": "edx", "dx": "edx", "bl": "ebx",
        "bh": "ebx", "bx": "ebx", "sp": "esp", "bp": "ebp", "si": "esi",
        "di": "edi"}
_SIZE = {"BYTE": 1, "WORD": 2, "DWORD": 4, "QWORD": 8, "TBYTE": 10,
         "XMMWORD": 16, "FWORD": 6}
_MEM = re.compile(r"^(?:(BYTE|WORD|DWORD|QWORD|TBYTE|XMMWORD|FWORD) PTR )?"
                  r"(?:([a-z]s):)?(?:\[([^\]]*)\]|(0x[0-9a-f]+))$")
_IMM = re.compile(r"^(?:0x[0-9a-f]+|\d+)$")
_SPLIT = re.compile(r",(?![^\[]*\])")
_TERM = re.compile(r"([+-]?)([^+-]+)")

# Виды свидетельства: вещественное, целое со знаком, без знака, целое,
# указатель на код, указатель, только ширина.
FLOAT, SIGNED, UNSIGNED, INTEGER, CODE, POINTER, WIDTH = \
    "f", "s", "u", "i", "c", "p", "w"

_X87 = {"fld", "fst", "fstp", "fadd", "fsub", "fsubr", "fmul", "fdiv",
        "fdivr", "fcom", "fcomp"}
_X87INT = {"fild", "fist", "fistp", "fisttp", "fiadd", "fisub", "fisubr",
           "fimul", "fidiv", "fidivr", "ficom", "ficomp"}
_ARITH = {"add", "sub", "adc", "sbb", "inc", "dec", "neg", "not", "and",
          "or", "xor", "shl", "sal", "rol", "ror", "rcl", "rcr", "imul",
          "bt", "bts", "btr", "btc", "xadd", "shld", "shrd"}
_SIGNED_OPS = {"sar", "idiv", "movsx", "cvtsi2ss", "cvtsi2sd"}
_UNSIGNED_OPS = {"shr", "div", "mul", "movzx", "fnstcw", "fldcw", "fstcw",
                 "fnstsw"}
_PACKED_INT = {"cvtpi2ps", "cvtpi2pd", "cvtdq2ps", "cvtdq2pd"}
_SSE_FLOAT = re.compile(r"^(?:mov[au]?|movl|movh|add|sub|mul|div|min|max|"
                        r"sqrt|rsqrt|rcp|u?comi|cmp[a-z]*|cvt[a-z0-9]*2s|"
                        r"andn?|x?or|unpck[lh]|shuf)[sp][sd]$")
# Не пишут свой первый операнд-регистр.
_NO_WRITE = {"cmp", "test", "push", "call", "jmp", "ret", "bt", "nop",
             "comiss", "ucomiss", "comisd", "ucomisd", "int3", "sahf",
             "cld", "std", "clc", "stc", "cmc", "wait"}
# Неявные записи в регистры.
_IMPLICIT = {"cdq": ("edx",), "cwde": ("eax",), "cbw": ("eax",),
             "cwd": ("edx",), "mul": ("eax", "edx"),
             "div": ("eax", "edx"), "idiv": ("eax", "edx"),
             "rdtsc": ("eax", "edx"), "cpuid": ("eax", "ebx", "ecx", "edx"),
             "lahf": ("eax",), "fnstsw": ("eax",), "fstsw": ("eax",)}
_STRING = ("movs", "stos", "lods", "scas", "cmps", "rep", "repz", "repnz",
           "repe", "repne")
_ALLOCA = 0x007C94B0                    # _alloca_probe: sub esp,eax


@dataclass
class Evidence:
    """Свидетельства по ячейкам образа.

    `cells[адрес][(ширина, вид)]` -- тела, где встретилось (до трёх);
    `arrays[база][(шаг, ширина, вид)]` -- то же для обращения по индексу.
    """
    cells: dict = field(default_factory=lambda: collections.defaultdict(
        dict))
    arrays: dict = field(default_factory=lambda: collections.defaultdict(
        dict))
    vtable_calls: set = field(default_factory=set)

    def note(self, table: str, addr: int, key: tuple, where: int) -> None:
        slot = getattr(self, table)[addr]
        seen = slot.get(key)
        if seen is None:
            slot[key] = [where]
        elif len(seen) < 3 and where not in seen:
            seen.append(where)


@dataclass(frozen=True)
class VtableCall:
    """Если caller достигнет site, callee гарантированно запишет vtable.

    Это факт отдельного прямого вызова/перехода, не текущий тип объекта.
    Будущий callback имеет свой caller/site и не переписывает другой факт.
    vtable -- кандидат из разметки базы, записанный самим callee. slots --
    последовательность указателей строки базы: байты оригинала и входы тел
    проверены, но границы строки могут объединять соседние vtable. Это не
    число виртуальных методов класса, размер объекта или полные подписи.
    """
    caller: int
    site: int
    callee: int
    object_va: int
    offset: int
    vtable: int
    slots: tuple[int, ...]
    tail: bool = False


@dataclass
class Profile:
    """Обращения тела относительно его аргументов: (аргумент, смещение,
    шаг, ширина, вид); аргумент 0 -- `ecx`, k -- k-е слово стека."""
    uses: set = field(default_factory=set)
    pop: int | None = None          # сколько снимает `ret N`
    ret: tuple | None = None        # ответ в eax, если один на все ret
    rets: int = 0


def _affine(step: int, offset: int = 0):
    """Коэффициент неизвестного индекса и его добавочное смещение."""
    return ("F", step, offset) if offset else ("M", step)


def _shift(v, d: int):
    if v is None:
        return None
    t = v[0]
    if t == "A":
        return ("A", v[1] + d)
    if t == "I":
        return ("I", v[1] + d, v[2])
    if t == "P":
        return ("P", v[1], v[2] + d)
    if t == "Q":
        return ("Q", v[1], v[2] + d, v[3])
    if t == "S":
        return ("S", v[1], v[2] + d)
    if t == "N":
        return ("N", (v[1] + d) & 0xFFFFFFFF)
    if t in ("M", "F"):
        return _affine(v[1], (v[2] if t == "F" else 0) + d)
    return None


class Engine:
    def __init__(self, binary, con, lay: Layout):
        self.binary = binary
        self.lay = lay
        funcs = con.execute("SELECT va, end, seed FROM func ORDER BY va"
                            ).fetchall()
        self.funcs = [(va, end) for va, end, seed in funcs
                      if seed not in ("jump-table", "text-data")]
        self.starts = {va: end for va, end in self.funcs}
        self.vtables = dict(con.execute("SELECT va, n_entries FROM vtable"))
        self.vtable_slots: dict[int, tuple | None] = {}
        self.vtable_summaries: dict[int, tuple | None] = {}
        self.relocs = self._pointer_cells()
        self.entry_sources: dict[int, list[int]] = collections.defaultdict(list)
        for src, dst in con.execute("SELECT src, dst FROM xref WHERE kind='call'"):
            self.entry_sources[dst].append(src)
        self.bodies: dict[int, list] = {}
        self.profiles: dict[int, Profile] = {}
        self.busy: set[int] = set()
        self.ev = Evidence()
        self.stats: collections.Counter = collections.Counter()

    # -- образ ------------------------------------------------------------

    def _pointer_cells(self) -> dict[int, int]:
        """Ячейка данных с указателем по `.reloc` -> его значение."""
        out = {}
        for site in self.binary.relocations():
            if self.lay.section(site) in ("rdata", "data"):
                v = self.binary.u32(site)
                if v is not None:
                    out[site] = v
        return out

    def load(self) -> None:
        starts = [va for va, _ in self.funcs]
        cur = None
        for i in stream_text(self.binary):
            k = bisect.bisect_right(starts, i.va) - 1
            if k < 0 or i.va >= self.funcs[k][1]:
                continue
            va = starts[k]
            if va != cur:
                cur = va
                self.bodies.setdefault(va, [])
            parts = tuple(p.strip() for p in _SPLIT.split(i.ops)) \
                if i.ops else ()
            self.bodies[va].append((i.va, i.mnem, parts))

        # A relocation alone can also describe unclassified callbacks/data.
        # Restrict code-pointer entry witnesses to validated vtable slots.
        relocated = {target for table in self.vtables
                     for j, target in enumerate(self._vtable_slots(table) or ())
                     if self.relocs.get(table + 4 * j) == target}
        aligned = {va for va, body in self.bodies.items()
                   if body and body[0][0] == va}
        callers = {}
        for va, end in self.funcs:
            body = self.bodies.get(va)
            if not body or body[0][0] == va:
                continue
            proven = va in relocated
            for site in self.entry_sources.get(va, ()) if not proven else ():
                k = bisect.bisect_right(starts, site) - 1
                if k < 0 or site + 5 > self.funcs[k][1]:
                    continue
                caller, stop = self.funcs[k]
                if caller not in aligned:
                    continue
                raw = self.binary.read(site, 5)
                if not raw or len(raw) != 5 or raw[0] not in (0xE8, 0xE9) or \
                        site + 5 + int.from_bytes(raw[1:], "little", signed=True) != va:
                    continue
                if caller not in callers:
                    callers[caller] = {i.va: i for i in disassemble(
                        self.binary, caller, stop) if i.end <= stop}
                ins = callers[caller].get(site)
                if ins and ins.size == 5 and ins.ops == f"0x{va:x}" and \
                        ins.mnem == ("call" if raw[0] == 0xE8 else "jmp"):
                    proven = True
                    break
            if not proven:
                continue
            # A whole-section decode can cross an inline table into this
            # entry. Restart only at an original transfer/code-pointer target.
            decoded = [i for i in disassemble(self.binary, va, end)
                       if i.end <= end]
            if decoded and decoded[0].va == va:
                self.bodies[va] = [(i.va, i.mnem, tuple(
                    p.strip() for p in _SPLIT.split(i.ops)) if i.ops else ())
                    for i in decoded]

    def data(self, a: int) -> bool:
        return self.lay.section(a) is not None

    def _vtable_slots(self, va: int):
        """Проверенные цели candidate row, без доказательства её границ."""
        if va in self.vtable_slots:
            return self.vtable_slots[va]
        n = self.vtables.get(va)
        result = None
        if n and all(self.lay.section(va + 4 * k) == "rdata"
                     for k in range(n)):
            slots = tuple(self.binary.u32(va + 4 * k) for k in range(n))
            if all(t in self.starts and self.binary.is_code(t) for t in slots):
                result = slots
        self.vtable_slots[va] = result
        return result

    def _vtable_summary(self, fn: int):
        """Гарантированные конечные записи только в прямолинейном теле.

        Ветви, вызовы, неизвестные/индексные приёмники и записи через разные
        аргументы не разбираются: они могут перезаписать выбранную vtable.
        Сохраняется аргумент и смещение действительного адреса записи.
        """
        if fn in self.vtable_summaries:
            return self.vtable_summaries[fn]
        self.vtable_summaries[fn] = None
        body = self.bodies.get(fn, ())
        safe = {"mov", "lea", "push", "pop", "add", "sub", "xor", "nop"}
        if not body or body[-1][1] != "ret" or any(
                nm not in safe for _va, nm, _parts in body[:-1]):
            return None
        regs = {"ecx": ("P", 0, 0), "esp": ("S", 0, 0)}
        stack = {}
        writes = {}
        argument = None
        for _va, nm, parts in body[:-1]:
            m = self.mem(parts[0]) if parts else None
            if m is not None:
                addr = self.address(m, regs)
                if nm != "mov" or addr is None:
                    return None
                if addr[0] != "S":
                    width = self.width(m, nm, parts, 0)
                    if addr[0] != "P" or width is None:
                        return None
                    arg, off = addr[1:]
                    if argument is not None and arg != argument:
                        return None
                    argument = arg
                    # A later overlapping store invalidates the earlier fact.
                    writes = {k: v for k, v in writes.items()
                              if not off < k[1] + 4 or not k[1] < off + width}
                    value = self._value(parts[1], regs, stack)
                    if width == 4 and value is not None and value[0] == "A":
                        slots = self._vtable_slots(value[1])
                        if slots is not None:
                            writes[(arg, off)] = (value[1], slots)
            self._effects(nm, parts, regs, stack)
        result = tuple((arg, off, vt, slots)
                       for (arg, off), (vt, slots) in sorted(writes.items()))
        self.vtable_summaries[fn] = result
        return result

    def _vtable_call(self, fn, site, target, args, tail):
        if site is None or target not in self.starts:
            return
        for arg, off, vt, slots in self._vtable_summary(target) or ():
            base = args.get(arg)
            if base is None or base[0] != "A":
                continue
            lo, hi = base[1] + off, base[1] + off + 3
            if self.lay.section(lo) not in ("data", "bss") or \
                    self.lay.section(lo) != self.lay.section(hi):
                continue
            self.ev.vtable_calls.add(VtableCall(fn, site, target, base[1],
                                                off, vt, slots, tail))

    # -- операнды ---------------------------------------------------------

    @staticmethod
    def mem(op: str):
        """(ширина, сегмент, база, индекс, масштаб, смещение) или None."""
        m = _MEM.match(op)
        if m is None:
            return None
        # A bare address literal is an immediate. Absolute memory operands
        # have brackets, an explicit size, or a segment prefix in objdump.
        if m[4] and not (m[1] or m[2]):
            return None
        width = _SIZE.get(m[1]) if m[1] else None
        if m[4]:
            return width, m[2], None, None, 1, int(m[4], 16)
        base = index = None
        scale, disp = 1, 0
        for sign, term in _TERM.findall(m[3]):
            if "*" in term:
                r, s = term.split("*")
                index, scale = r, int(s)
            elif term in _REGS:
                if base is None:
                    base = term
                else:
                    index, scale = term, 1
            elif _IMM.match(term):
                v = int(term, 0)
                disp += -v if sign == "-" else v
            else:
                return None
        return width, m[2], base, index, scale, disp

    def _fold(self, v):
        if v is not None and v[0] == "N" and self.data(v[1]):
            return ("A", v[1])
        return v

    def _imm(self, n: int):
        return ("A", n) if self.data(n) else ("N", n)

    def address(self, m, regs):
        """Значение эффективного адреса операнда памяти (и `lea`)."""
        _w, seg, base, index, scale, disp = m
        if seg in ("fs", "gs"):
            return None
        b = regs.get(base) if base else None
        x = regs.get(index) if index else None
        if index:
            if x is not None and x[0] == "N":
                off = x[1] * scale + disp
                if base is None:
                    return self._fold(("N", off & 0xFFFFFFFF))
                return self._fold(_shift(b, off)) if b else None
            if base == index and (x is None or x[0] in ("M", "F")
                                  or x[0] == "P" and x[2] == 0):
                # Both terms use one value. Keep its coefficient and offset;
                # P is only a raw argument expression, not a proven address.
                step = (scale + 1) * (x[1] if x and x[0] in ("M", "F")
                                      else 1)
                offset = disp + (scale + 1) * (x[2] if x and x[0] == "F"
                                              else 0)
                return ("I", offset, step) if self.data(offset) else \
                    _affine(step, offset)
            step = scale * (x[1] if x is not None and x[0] in ("M", "F")
                            else 1)
            if x is not None and x[0] == "F":
                disp += scale * x[2]
            if base is None:
                if self.data(disp):
                    return ("I", disp, step)
                if x is not None and x[0] in ("M", "F"):
                    return _affine(step, disp)
                return ("M", step) if not disp else None
            if b is None:
                # [r+idx*s+A]: the global is the base, r one more index.
                return ("I", disp, 0) if self.data(disp) else None
            if b[0] == "A":
                return ("I", b[1] + disp, step)
            if b[0] == "P":
                return ("Q", b[1], b[2] + disp, step)
            if b[0] == "N" and self.data(b[1] + disp):
                return ("I", b[1] + disp, step)
            if b[0] == "M" and self.data(disp):
                return ("I", disp, 0)
            if b[0] == "F" and self.data(disp + b[2]):
                return ("I", disp + b[2], 0)
            return None
        if base is None:
            return self._imm(disp)
        if b is None:
            return ("I", disp, 0) if self.data(disp) else None
        if b[0] in ("M", "F"):
            disp += b[2] if b[0] == "F" else 0
            return ("I", disp, b[1]) if self.data(disp) else \
                _affine(b[1], disp)
        if b[0] == "L":
            return ("R", b[1], disp)
        return self._fold(_shift(b, disp))

    # -- свидетельства ----------------------------------------------------

    @staticmethod
    def kind(mnem: str, pos: int, parts) -> str:
        if mnem in ("cvtsi2ss", "cvtsi2sd", "cvtpi2ps", "cvtdq2ps"):
            return SIGNED
        if mnem in _X87 or mnem.startswith("cvt"):
            return FLOAT
        if _SSE_FLOAT.match(mnem) and mnem not in ("movsd", "cmpsd") \
                or mnem in ("movsd", "cmpsd") and any("xmm" in p
                                                      for p in parts):
            return FLOAT
        if mnem in _X87INT or mnem in _SIGNED_OPS:
            return SIGNED
        if mnem in _UNSIGNED_OPS:
            return UNSIGNED
        if mnem in ("call", "jmp"):
            return CODE
        if mnem in _ARITH:
            return INTEGER
        if mnem in ("cmp", "test") and len(parts) == 2:
            other = parts[1 - pos]
            if _IMM.match(other) and int(other, 0) != 0:
                return INTEGER
        return WIDTH

    @staticmethod
    def width(m, mnem: str, parts, pos: int) -> int | None:
        if m[0]:
            return m[0]
        other = parts[1 - pos] if len(parts) == 2 else ""
        if other in _REGS:
            return 4
        if other in _SUB:
            return 1 if other[1] in "lh" else 2
        if mnem in ("push", "pop", "call", "jmp"):
            return 4
        if other.startswith("xmm") and mnem.endswith("ss"):
            return 4
        if other.startswith("xmm") and mnem.endswith("sd"):
            return 8
        return None

    def record(self, fn: int, prof: Profile, v, width, kind) -> None:
        if v is None or width is None:
            return
        t = v[0]
        if t == "A":
            if self.data(v[1]):
                self.ev.note("cells", v[1], (width, kind), fn)
        elif t == "I":
            if not self.data(v[1]):
                return
            if v[2]:
                self.ev.note("arrays", v[1], (v[2], width, kind), fn)
            else:
                self.stats["обращение по индексу без шага"] += 1
        elif t == "P":
            prof.uses.add((v[1], v[2], 0, width, kind))
        elif t == "Q":
            if v[3]:
                prof.uses.add((v[1], v[2], v[3], width, kind))
        elif t == "R":
            # [r+d] where r was read from a cell: the cell is a pointer,
            # and its target in the image is what is reached.
            self.ev.note("cells", v[1], (4, POINTER), fn)
            target = self.relocs.get(v[1])
            if target is not None and self.data(target + v[2]):
                self.ev.note("cells", target + v[2], (width, kind), fn)

    # -- тела -------------------------------------------------------------

    def profile(self, fn: int) -> Profile | None:
        prof = self.profiles.get(fn)
        if prof is not None:
            return prof
        if fn in self.busy or fn not in self.bodies:
            return None
        self.busy.add(fn)
        prof = Profile()
        try:
            self._run(fn, prof)
        finally:
            self.busy.discard(fn)
        self.profiles[fn] = prof
        return prof

    def _run(self, fn: int, prof: Profile) -> None:
        body = self.bodies[fn]
        at = {va: k for k, (va, _m, _p) in enumerate(body)}
        states: dict[int, tuple] = {
            0: ({"ecx": ("P", 0, 0), "esp": ("S", 0, 0)}, {})}
        visits: collections.Counter = collections.Counter()
        work = [0]
        done: set[int] = set()
        seeded = 0
        while True:
            while work:
                k = work.pop()
                regs, stack = states[k]
                visits[k] += 1
                if visits[k] > 8:
                    self.stats["виток без схождения"] += 1
                    continue
                done.add(k)
                for nk, nregs, nstack in self._step(fn, prof, body, k, at,
                                                    dict(regs),
                                                    dict(stack)):
                    old = states.get(nk)
                    new = (nregs, nstack) if old is None else self._merge(
                        old, nregs, nstack, nk)
                    if old is None or new != old:
                        states[nk] = new
                        work.append(nk)
            while seeded < len(body) and seeded in done:
                seeded += 1
            if seeded >= len(body):
                break
            self.stats["кусок тела без входа"] += 1
            states[seeded] = ({"esp": ("S", ("u", seeded), 0)}, {})
            work.append(seeded)

    @staticmethod
    def _widen(a, b):
        """Слияние двух значений регистра: равные -- то же; адрес, который
        цикл сдвинул на шаг, -- массив с этим шагом от меньшего."""
        if a == b:
            return a
        if a is None or b is None:
            return None
        # The first loop pass often has a constant index; later passes keep
        # its coefficient. Retain that progression only when the constant
        # belongs to it. Different constants or different progressions still
        # become unknown.
        if b[0] == "N" and a[0] in ("M", "F"):
            a, b = b, a
        if a[0] == "N" and b[0] in ("M", "F"):
            offset = b[2] if b[0] == "F" else 0
            return b if b[1] and (a[1] - offset) % b[1] == 0 else None
        if a[0] == b[0] and a[0] in ("I", "Q") and a[-1] == b[-1] \
                and a[-1] and a[:-2] == b[:-2] \
                and (a[-2] - b[-2]) % a[-1] == 0:
            return a[:-2] + (min(a[-2], b[-2]), a[-1])
        if a[0] == "I":
            a, b = b, a
        if a[0] == "A" and b[0] == "A":
            d = abs(a[1] - b[1])
            return ("I", min(a[1], b[1]), d) if d <= 0x1000 else None
        if a[0] == "A" and b[0] == "I" and b[2] and a[1] >= b[1] \
                and (a[1] - b[1]) % b[2] == 0:
            return b
        if a[0] == "P" and b[0] == "P" and a[1] == b[1]:
            d = abs(a[2] - b[2])
            return ("Q", a[1], min(a[2], b[2]), d) if d <= 0x1000 else None
        if a[0] == "Q":
            a, b = b, a
        if a[0] == "P" and b[0] == "Q" and a[1] == b[1] and b[3] \
                and a[2] >= b[2] and (a[2] - b[2]) % b[3] == 0:
            return b
        return None

    def _merge(self, old, nregs, nstack, k):
        oregs, ostack = old
        regs = {}
        for r, v in oregs.items():
            w = self._widen(v, nregs.get(r)) if r != "esp" else (
                v if nregs.get(r) == v else None)
            if w is not None:
                regs[r] = w
        stack = {s: v for s, v in ostack.items() if nstack.get(s) == v}
        if "esp" not in regs:
            regs["esp"] = ("S", ("j", k), 0)
            stack = {}
        return regs, stack

    def _step(self, fn, prof, body, k, at, regs, stack):
        _va, mnem, parts = body[k]
        nxt = [(k + 1, regs, stack)] if k + 1 < len(body) else []
        if mnem in _STRING or mnem.startswith(_STRING):
            for r in ("ecx", "esi", "edi", "eax"):
                regs.pop(r, None)
            return nxt
        if mnem not in ("lea", "nop") and not mnem.startswith("prefetch"):
            for pos, p in enumerate(parts):
                m = self.mem(p)
                if m is None:
                    continue
                v = self.address(m, regs)
                width = self.width(m, mnem, parts, pos)
                kind = self.kind(mnem, pos, parts)
                elem = None
                if kind == FLOAT and width == 16 and mnem[-2] == "p":
                    # A packed read is a vector of floats or doubles.
                    elem = 4 if mnem[-1] == "s" else 8
                elif kind == SIGNED and mnem in _PACKED_INT:
                    elem = 4          # a vector of int32 (cvtpi2ps, ...)
                if elem is not None and width in (8, 16):
                    for off in range(0, width, elem):
                        self.record(fn, prof, _shift(v, off), elem, kind)
                    continue
                self.record(fn, prof, v, width, kind)
        if mnem in ("ret", "iret"):
            n = int(parts[0], 0) if parts else 0
            if prof.pop is None:
                prof.pop = n
            r = regs.get("eax")
            if r is not None and r[0] in ("A", "P") and (
                    prof.rets == 0 or prof.ret == r):
                prof.ret = r
            else:
                prof.ret = None
            prof.rets += 1
            return []
        if mnem == "call":
            # Уборка cdecl сразу за вызовом: `call [r+off]; add esp,K`.
            # Слот vtable и импорт профиля не имеют, но уборка называет
            # размер аргументов не хуже `ret N`: без неё аргументы,
            # разложенные по стеку до вызова, после него не читаются.
            cleanup = None
            if k + 1 < len(body):
                _v2, nm2, pp2 = body[k + 1]
                if nm2 == "add" and len(pp2) == 2 and pp2[0] == "esp" \
                        and _IMM.match(pp2[1]):
                    cleanup = int(pp2[1], 0)
            self._call(fn, prof, parts, regs, stack, cleanup=cleanup, site=_va)
            return nxt
        if mnem == "jmp":
            t = parts[0] if parts else ""
            if _IMM.match(t):
                tv = int(t, 16)
                if tv in at and tv != fn:
                    return [(at[tv], regs, stack)]
                if tv in self.starts:
                    self._call(fn, prof, parts, regs, stack, tail=True, site=_va)
                return []
            self._call(fn, prof, parts, regs, stack, tail=True)
            return []
        if mnem.startswith("j") or mnem.startswith("loop"):
            t = parts[0] if parts else ""
            if _IMM.match(t) and int(t, 16) in at:
                nxt.append((at[int(t, 16)], dict(regs), dict(stack)))
            return nxt
        self._effects(mnem, parts, regs, stack)
        return nxt

    def _call(self, fn, prof, parts, regs, stack, tail=False,
              cleanup: int | None = None, site: int | None = None):
        esp = regs.get("esp")
        t = parts[0] if parts else ""
        target = int(t, 16) if _IMM.match(t) else None
        m = self.mem(t) if target is None else None
        if m is not None:
            v = self.address(m, regs)
            if v is not None and v[0] == "A":
                # call [A]: a pointer to code, or an import slot.
                target = self.relocs.get(v[1])
        # Arguments: ecx and the stack words above the return address.
        args = {0: regs.get("ecx")}
        if esp is not None and esp[0] == "S":
            lift = 0 if tail else -4
            for j in range(1, 17):
                key = (esp[1], esp[2] + 4 * j + lift)
                if key in stack:
                    args[j] = stack[key]
                elif esp[1] == 0 and key[1] > 0 and key[1] % 4 == 0:
                    args[j] = ("P", key[1] // 4, 0)
        if _IMM.match(t):
            self._vtable_call(fn, site, target, args, tail)
        callee = self.profile(target) if target in self.starts else None
        if callee is not None:
            for (j, off, step, width, kind) in callee.uses:
                v = args.get(j)
                if v is None:
                    continue
                if v[0] == "L":
                    self.ev.note("cells", v[1], (4, POINTER), fn)
                    p = self.relocs.get(v[1])
                    if p is None:
                        continue
                    v = ("A", p)
                if v[0] not in ("A", "P"):
                    continue
                if step:
                    w = ("I", v[1] + off, step) if v[0] == "A" else \
                        ("Q", v[1], v[2] + off, step)
                    self.record(fn, prof, w, width, kind)
                else:
                    self.record(fn, prof, _shift(v, off), width, kind)
        if tail:
            if callee is not None and prof.pop is None:
                prof.pop = callee.pop
            if callee is not None and callee.ret is not None:
                r = callee.ret
                ret = r if r[0] == "A" else _shift(args.get(r[1]), r[2])
                if ret is not None and ret[0] in ("A", "P") and (
                        prof.rets == 0 or prof.ret == ret):
                    prof.ret = ret
                else:
                    prof.ret = None
                prof.rets += 1
            return
        ret = None
        if callee is not None and callee.ret is not None:
            r = callee.ret
            ret = r if r[0] == "A" else _shift(args.get(r[1]), r[2])
            if ret is not None and ret[0] not in ("A", "P"):
                ret = None
        for r in ("eax", "ecx", "edx"):
            regs.pop(r, None)
        if ret is not None:
            regs["eax"] = ret
        if target == _ALLOCA:
            regs["esp"] = ("S", ("a", id(parts)), 0)
            stack.clear()
        elif callee is not None and callee.pop is not None \
                and esp is not None and esp[0] == "S":
            regs["esp"] = ("S", esp[1], esp[2] + callee.pop)
        elif cleanup is not None and esp is not None and esp[0] == "S":
            # Вызванная без профиля, но уборка за ней видна: `add esp,K`
            # сразу за `call` снимает те же K байт аргументов, что снял бы
            # её `ret K`. Слоты выше остаются, и аргументы после вызова
            # продолжают разрешаться.
            regs["esp"] = ("S", esp[1], esp[2] + cleanup)
        else:
            regs["esp"] = ("S", ("c", id(parts)), 0)
            stack.clear()
            self.stats["стек потерян у вызова"] += 1

    def _value(self, op, regs, stack):
        if op in _REGS:
            return regs.get(op)
        if _IMM.match(op):
            return self._imm(int(op, 0))
        m = self.mem(op)
        if m is None:
            return None
        v = self.address(m, regs)
        if v is None:
            return None
        if v[0] == "A":
            return ("L", v[1])
        if v[0] == "R":
            # A cell read through a pointer read from a cell.
            p = self.relocs.get(v[1])
            return ("L", p + v[2]) if p is not None and self.data(
                p + v[2]) else None
        if v[0] == "S":
            key = (v[1], v[2])
            if key in stack:
                return stack[key]
            if v[1] == 0 and v[2] > 0 and v[2] % 4 == 0:
                return ("P", v[2] // 4, 0)
        return None

    def _effects(self, mnem, parts, regs, stack):
        dst = parts[0] if parts else ""
        src = parts[1] if len(parts) > 1 else ""
        for r in _IMPLICIT.get(mnem, ()):
            regs.pop(r, None)
        if mnem == "push":
            esp = regs.get("esp")
            val = self._value(dst, regs, stack)
            if esp is not None and esp[0] == "S":
                esp = ("S", esp[1], esp[2] - 4)
                regs["esp"] = esp
                stack[(esp[1], esp[2])] = val
            return
        if mnem == "pop":
            esp = regs.get("esp")
            val = None
            if esp is not None and esp[0] == "S":
                val = stack.get((esp[1], esp[2]))
                regs["esp"] = ("S", esp[1], esp[2] + 4)
            if dst in _REGS and dst != "esp":
                regs[dst] = val
                if val is None:
                    regs.pop(dst)
            return
        if mnem == "leave":
            ebp = regs.get("ebp")
            if ebp is not None and ebp[0] == "S":
                regs["ebp"] = stack.get((ebp[1], ebp[2]))
                regs["esp"] = ("S", ebp[1], ebp[2] + 4)
                if regs["ebp"] is None:
                    regs.pop("ebp")
            else:
                regs.pop("ebp", None)
                regs["esp"] = ("S", ("l", id(parts)), 0)
                stack.clear()
            return
        if mnem in _NO_WRITE:
            return
        m = self.mem(dst)
        if m is not None:
            # A store: only the stack model cares.
            v = self.address(m, regs)
            if v is not None and v[0] == "S":
                key = (v[1], v[2])
                if mnem == "mov":
                    stack[key] = self._value(src, regs, stack)
                else:
                    stack.pop(key, None)
            return
        whole = dst if dst in _REGS else _SUB.get(dst)
        if whole is None:
            return
        if dst != whole:
            regs.pop(whole, None)
            if whole == "esp":
                regs["esp"] = ("S", ("p", id(parts)), 0)
                stack.clear()
            return
        cur = regs.get(dst)
        new = None
        if mnem == "mov":
            new = self._value(src, regs, stack)
        elif mnem == "lea":
            m = self.mem(src)
            new = self.address(m, regs) if m else None
            if new is not None and new[0] == "R":
                new = None
        elif mnem in ("xor", "sub") and src == dst:
            new = ("N", 0)
        elif mnem in ("add", "sub"):
            s = self._value(src, regs, stack)
            if s is not None and s[0] == "N" and cur is not None:
                new = self._fold(_shift(cur, s[1] if mnem == "add"
                                        else -s[1]))
            elif mnem == "add" and cur is not None and s is not None:
                new = self._combine(cur, s)
        elif mnem == "imul" and len(parts) == 3 and _IMM.match(parts[2]):
            src_v = self._value(src, regs, stack)
            n = int(parts[2], 0)
            if src_v is not None and src_v[0] == "N":
                new = ("N", (src_v[1] * n) & 0xFFFFFFFF)
            elif src_v is not None and src_v[0] == "F":
                new = _affine(src_v[1] * n, src_v[2] * n)
            else:
                new = ("M", n * (src_v[1] if src_v and src_v[0] == "M"
                                 else 1))
        elif mnem in ("shl", "sal") and _IMM.match(src):
            n = 1 << int(src, 0)
            if cur is not None and cur[0] == "N":
                new = ("N", (cur[1] * n) & 0xFFFFFFFF)
            elif cur is not None and cur[0] == "F":
                new = _affine(cur[1] * n, cur[2] * n)
            else:
                new = ("M", (cur[1] if cur and cur[0] == "M" else 1) * n)
        elif mnem == "xchg":
            other = src if src in _REGS else None
            b = regs.get(other) if other else None
            if other:
                if cur is None:
                    regs.pop(other, None)
                else:
                    regs[other] = cur
            new = b
        if dst == "esp":
            if new is None or new[0] != "S":
                new = ("S", ("e", id(parts)), 0)
                stack.clear()
        if new is None:
            regs.pop(dst, None)
        else:
            regs[dst] = new

    @staticmethod
    def _combine(a, b):
        """a + b, где одно -- индекс."""
        if a[0] in ("M", "F") and b[0] in ("A", "P"):
            a, b = b, a
        if b[0] == "F":
            if a[0] == "A":
                return ("I", a[1] + b[2], b[1])
            if a[0] == "P":
                return ("Q", a[1], a[2] + b[2], b[1])
        if b[0] == "A" and a[0] == "M":
            a, b = b, a
        if a[0] == "A" and b[0] == "M":
            return ("I", a[1], b[1])
        if a[0] == "P" and b[0] == "M":
            return ("Q", a[1], a[2], b[1])
        if a[0] == "M" and b[0] == "P":
            return ("Q", b[1], b[2], a[1])
        return None


def run(binary, con, lay: Layout) -> tuple[Evidence, collections.Counter]:
    """Свидетельства по всем телам оригинала."""
    eng = Engine(binary, con, lay)
    eng.load()
    sys.setrecursionlimit(1 << 20)
    threading.stack_size(1 << 29)
    err: list[BaseException] = []

    def work():
        try:
            for va in sorted(eng.bodies):
                eng.profile(va)
        except BaseException as e:        # pragma: no cover - передаётся
            err.append(e)
    t = threading.Thread(target=work)
    t.start()
    t.join()
    if err:
        raise err[0]
    eng.stats["тел"] = len(eng.bodies)
    eng.stats["профилей с обращениями"] = sum(
        1 for p in eng.profiles.values() if p.uses)
    eng.stats["фактов записи vtable у вызовов"] = len(eng.ev.vtable_calls)
    return eng.ev, eng.stats

"""Глубина обращения к глобали: слово или адрес слова.

Двадцать девятая проверка, заведённая 26 сентября 2026 после Tollbooth.

`__index` у `LuaAttribArrayInfo` (`0x0061BF00`) отдавал `0x00618DD0` в `ecx`
сам адрес `0x0091E0D8`, тогда как оригинал на `0x0061BFEC` делает
`mov ecx,DWORD PTR ds:0x91e0d8` — там лежит указатель на объект, а не объект.
Триггер платной дороги пропал из гонки, и найти это стоило одиннадцати шагов
половинного деления. Разовый проход по дереву тем же вопросом нашёл второе
такое место — `SoundAI_GetCustomized` (`0x007012E0`), где база таблицы машин
`0x009B09D8` бралась адресом, а не словом (`0x0070145F`).

Молчат все прочие проверки, и не по недосмотру: адрес один и тот же при обоих
прочтениях, поэтому `consts` его находит у оригинала; соглашение, арность,
регистры и границы записи сходятся. Расходится лишь **число разыменований**.

Вопрос задаётся так, чтобы остаток был пуст по построению:

* **наша сторона** — собранный модуль. Адрес `A` «уходит значением», если
  попадает в `push`, остаётся в `eax`/`ecx`/`edx` у `call`, пишется в память
  вне кадра либо служит базой индексной адресации. Слот кадра значение
  переносит, а не выпускает: GCC кладёт адреса в локальный массив и читает
  их оттуда (`ShutdownTypes`). Константа **внутри** индексного смещения
  (`[ecx+0x9b3964]`) взятием адреса не считается — туда GCC сворачивает поле
  развёрнутой MSVC таблицы;
* **оригинал** читает в этом теле слово `ds:A` и **нигде во всём образе** не
  берёт `A` адресом: ни непосредственным операндом, ни базой индексной
  адресации, ни словом-указателем в `.rdata`/`.data`. Это и отличает скаляр,
  который держит указатель, от массива и структуры, чьи поля MSVC развернул
  в `ds:`-обращения;
* **обратное направление** — оригинал отдаёт `A` значением, а мы только
  читаем слово по нему и адреса не берём нигде в теле.

Помощники своего модуля без `NFS_BIND_CODE` разворачиваются в тело-потребитель
на глубину два: у оригинала эти места написаны внутри него.
"""

from __future__ import annotations

import re
from pathlib import Path

LO, HI = 0x008EA000, 0x009C6E10

_R32 = ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp")
_MEM = re.compile(r"\[([^\]]*)\]")
_HEX = re.compile(r"0x([0-9a-f]+)\b")
_FRAME = re.compile(r"^\[(esp|ebp)(?:[+-]0x[0-9a-f]+)?\]$")
_IMM = re.compile(r"^0x[0-9a-f]+$")

# Мнемоники, которые пишут в первый операнд-регистр что-то своё.
_WRITES = ("mov", "movzx", "movsx", "lea", "pop", "xor", "sub", "add", "and",
           "or", "imul", "shl", "shr", "sar", "neg", "not", "inc", "dec",
           "sbb", "adc", "xchg", "cmove", "cmovne", "sete", "setne")


def _in(a: int) -> bool:
    return LO <= a < HI


def _slot(operand: str) -> str:
    return operand.split("PTR ")[-1]


def image_taken(insns, sections) -> set[int]:
    """Адреса `.data`, которые образ где-либо берёт значением.

    `insns` — (мнемоника, операнды) по всему исполняемому коду; `sections` —
    байты `.rdata` и `.data`, где слово-указатель тоже взятие адреса.
    """
    taken: set[int] = set()
    for _, ops in insns:
        for m in _MEM.finditer(ops):
            inner = m.group(1)
            if re.search(r"[a-z]{3}", inner):
                for c in _HEX.findall(inner):
                    taken.add(int(c, 16))
        rest = re.sub(r"ds:0x[0-9a-f]+|\[[^\]]*\]", "", ops)
        for c in _HEX.findall(rest):
            taken.add(int(c, 16))
    for data in sections:
        for i in range(0, len(data) - 3, 4):
            v = int.from_bytes(data[i:i + 4], "little")
            if _in(v):
                taken.add(v)
    return taken


def words_read(ops_list) -> set[int]:
    """Адреса, по которым тело читает или пишет слово `ds:A`."""
    out: set[int] = set()
    for _, ops in ops_list:
        for c in re.findall(r"ds:0x([0-9a-f]+)\b", ops):
            a = int(c, 16)
            if _in(a):
                out.add(a)
    return out


_NOP_LEA = re.compile(r"^(e[a-z]{2}),(?:[a-z]{2}:)?\[\1(?:\+eiz\*\d)?\+0x0\]$")


def _step(state, m: str, o: str, out: set[int],
          reads: set[int] | None = None) -> None:
    """Одна инструкция: переход состояния и выпуск адресов в `out`.

    В `reads` уходят слова, прочитанные через регистр с известным адресом:
    `[esi]` при `esi == A` — то же чтение `A`, что `ds:A` у оригинала.
    """
    rc, fresh, slots = state

    def value(x: str) -> int | None:
        if _IMM.match(x):
            v = int(x, 16)
            return v if _in(v) else None
        if x in rc:
            return rc[x]
        if _FRAME.match(_slot(x)):
            return slots.get(_slot(x))
        return None

    if m == "call":
        # `call DWORD PTR [eax]` и `call eax` регистр цели разыменовывают или
        # исполняют, а не отдают: аргументом он не становится.
        target = set(re.findall(r"\b(eax|ecx|edx)\b", o))
        for r in ("eax", "ecx", "edx"):
            if r in rc and r in fresh and r not in target:
                out.add(rc[r])
            rc.pop(r, None)
            fresh.discard(r)
        return
    if m.startswith("j") or m.startswith("ret") or not o:
        return
    # `lea esi,[esi+eiz*1+0x0]` — многобайтный NOP выравнивания, а не
    # индексная адресация.
    if m == "lea" and _NOP_LEA.match(o.replace(" ", "")):
        return
    parts = [p.strip() for p in o.split(",")]
    if m == "push":
        v = value(parts[0])
        if v is not None:
            out.add(v)
        return
    # База индексной адресации из известного регистра.
    for p in parts:
        mm = _MEM.search(p)
        if mm is None:
            continue
        inner = mm.group(1)
        regs = re.findall(r"\b(eax|ebx|ecx|edx|esi|edi|ebp|esp)\b", inner)
        known = [r for r in regs if r in rc]
        if known and (len(regs) > 1 or "*" in inner):
            for r in known:
                out.add(rc[r])
        elif known and reads is not None and m != "lea":
            rm = re.fullmatch(r"(e[a-z]{2})([+-]0x[0-9a-f]+)?", inner)
            if rm:
                off = int(rm.group(2).lstrip("+-"), 16) if rm.group(2) else 0
                if rm.group(2) and rm.group(2).startswith("-"):
                    off = -off
                reads.add(rc[rm.group(1)] + off)
        # Разыменован адрес — разыменованы все его копии: барьер у GCC бывает
        # `mov esi,edx` и чтение `[esi]`, а `edx` доживает до вызова.
        for r in known:
            fresh.difference_update(
                [q for q in list(fresh) if rc.get(q) == rc[r]])
        fresh.difference_update(known)
    dst = parts[0]
    src = parts[1] if len(parts) > 1 else ""
    if m == "mov" and _MEM.search(dst):
        v = value(src)
        if v is not None:
            if _FRAME.match(_slot(dst)):
                slots[_slot(dst)] = v
            else:
                out.add(v)
        return
    if dst not in _R32:
        return
    if m == "mov":
        v = value(src)
        if v is not None:
            was_fresh = src in fresh or src not in rc
            rc[dst] = v
            if was_fresh:
                fresh.add(dst)
            else:
                fresh.discard(dst)
        else:
            rc.pop(dst, None)
            fresh.discard(dst)
        return
    if m == "lea":
        mm = _MEM.search(src)
        inner = mm.group(1) if mm else ""
        if _IMM.match(inner) and _in(int(inner, 16)):
            rc[dst] = int(inner, 16)
            fresh.add(dst)
            return
        rm = re.fullmatch(r"(e[a-z]{2})([+-]0x[0-9a-f]+)?", inner)
        if rm and rm.group(1) in rc:
            off = int(rm.group(2), 16) if rm.group(2) else 0
            if rm.group(2) and rm.group(2).startswith("-"):
                off = -int(rm.group(2)[1:], 16)
            rc[dst] = rc[rm.group(1)] + off
            fresh.add(dst)
            return
        rc.pop(dst, None)
        fresh.discard(dst)
        return
    # `cmovCC dst,src`: адрес источника становится одним из значений
    # приёмника, и дальше его судьба -- судьба приёмника. GCC выбирает так
    # указатель между полем и глобалью и читает через выбранный
    # (`Update_482ec0`, 0x008EE378): это чтение слова, а не выпуск адреса.
    if m.startswith("cmov"):
        if src in rc:
            # Источник остаётся свежим: разыменование приёмника гасит все
            # копии адреса разом (выше), а выпуск источника -- выпуск.
            rc[dst] = rc[src]
            if src in fresh:
                fresh.add(dst)
        else:
            rc.pop(dst, None)
            fresh.discard(dst)
        return
    if m in ("add", "sub") and src in rc:
        out.add(rc[src])
    if m in ("add", "sub") and dst in rc and src in _R32:
        out.add(rc[dst])
    if m in ("cmp", "test"):
        return
    if m in _WRITES:
        if m == "xchg" and src in _R32:
            rc.pop(src, None)
            fresh.discard(src)
        rc.pop(dst, None)
        fresh.discard(dst)


def _target(ops: str) -> int | None:
    head = ops.split()[0] if ops else ""
    if re.fullmatch(r"(?:0x)?[0-9a-f]+", head):
        return int(head, 16)
    return None


def _meet(a, b):
    rc = {r: v for r, v in a[0].items() if b[0].get(r) == v}
    fresh = a[1] & b[1] & set(rc)
    slots = {k: v for k, v in a[2].items() if b[2].get(k) == v}
    return rc, fresh, slots


def _copy(state):
    return dict(state[0]), set(state[1]), dict(state[2])


def escapes(ops_list, addrs=None) -> set[int]:
    return flow(ops_list, addrs)[0]


def flow(ops_list, addrs=None) -> tuple[set[int], set[int]]:
    """Адреса `.data`, которые тело отдаёт значением (см. шапку).

    Состояние регистров считается **по потоку управления**: значение не
    переживает `ret` и безусловный `jmp`, в точке схода остаётся лишь то,
    что одинаково на всех приходящих путях. Линейный проход нёс адрес из
    блока, кончившегося `ret`, в соседний по тексту (`0x007DC820`: `mov
    eax,0x907148; ...; ret`, следом `lea eax,[eax+edi*8]`) и между телами,
    которые `ours()` склеивает подряд. Переход «к следующей инструкции» идёт
    только к адресу не дальше пятнадцати байт вперёд: за `jmp` лежит NOP
    выравнивания, и по списку он «проваливается» в чужое тело, стирая при
    сходе всё, что туда принёс настоящий переход. Без `addrs` — линейный
    проход.
    """
    ops_list = list(ops_list)
    n = len(ops_list)
    reads: set[int] = set()
    if addrs is None:
        out: set[int] = set()
        state = ({}, set(), {})
        for m, o in ops_list:
            _step(state, m, o, out, reads)
        return out, reads
    index = {a: k for k, a in enumerate(addrs)}
    succ: list[list[int]] = []
    for k, (m, o) in enumerate(ops_list):
        s: list[int] = []
        if m.startswith("ret"):
            pass
        elif m.startswith("j"):
            t = _target(o)
            if t is not None and t in index:
                s.append(index[t])
            if m != "jmp" and k + 1 < n and 0 < addrs[k + 1] - addrs[k] <= 15:
                s.append(k + 1)
        elif k + 1 < n and 0 < addrs[k + 1] - addrs[k] <= 15:
            s.append(k + 1)
        succ.append(s)
    state_in: list = [None] * n
    for seed in range(n):
        if state_in[seed] is not None:
            continue
        state_in[seed] = ({}, set(), {})
        work = [seed]
        while work:
            k = work.pop()
            st = _copy(state_in[k])
            _step(st, *ops_list[k], set())
            for q in succ[k]:
                if state_in[q] is None:
                    state_in[q] = _copy(st)
                    work.append(q)
                    continue
                merged = _meet(state_in[q], st)
                if merged != state_in[q]:
                    state_in[q] = merged
                    work.append(q)
    out = set()
    for k in range(n):
        st = _copy(state_in[k])
        _step(st, *ops_list[k], out, reads)
    return out, reads


def load_baseline(path: Path) -> set[tuple[int, int]]:
    """Пары (функция, адрес) разобранного остатка. Заведён пустым."""
    out: set[tuple[int, int]] = set()
    if not path.exists():
        return out
    for line in path.read_text().splitlines():
        line = line.split("#")[0].strip()
        if line:
            f, a = line.split()[:2]
            out.add((int(f, 16), int(a, 16)))
    return out

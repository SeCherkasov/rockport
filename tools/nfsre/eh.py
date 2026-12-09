"""Обвязка исключений C++: чья она и жива ли.

MSVC выносит из тела с `try` или с локальным объектом, у которого есть
деструктор, два вида кода, которых в исходнике нет:

- **обработчик кадра** -- `mov eax, FuncInfo; jmp __CxxFrameHandler`
  (`0x007C4CD0`); родитель кладёт его адрес `push`-ем в кадр SEH;
- **функции размотки и `catch`** -- их адреса лежат в FuncInfo: `action` в
  карте размотки и `addressOfHandler` в массиве обработчиков блока `try`.

Всё это исполняется только тогда, когда исключение идёт через кадр
родителя. Кадр строит пролог родителя, а пролог подменённого родителя --
наш `E9`: оригинальное тело не исполняется, кадр не строится, и FuncInfo на
наши кадры не ссылается никогда. Значит, обвязка подменённого родителя
мертва, и писать ей исходную форму нечего -- её нет.

Родитель берётся по `push <адрес обработчика>`: у каждого из 2 927
обработчиков он ровно один. Функция размотки мертва, только если мертвы все
кадры, которые на неё ссылаются.

Ответ -- о подмене в исходниках, а не о рантайме: `skip`, уступка и `yield`
возвращают родителя, а с ним и его обвязку.
"""
from __future__ import annotations

import bisect
import sqlite3
import struct
from dataclasses import dataclass, field

from .binary import Binary

# __CxxFrameHandler; every handler stub in the image jumps here.
FRAME_HANDLER = 0x007C4CD0
_MAGIC = {0x19930520, 0x19930521, 0x19930522}


@dataclass
class Scaffolding:
    # handler stub -> its FuncInfo
    stubs: dict[int, int] = field(default_factory=dict)
    # handler stub -> the function whose prologue pushes it
    parent: dict[int, int] = field(default_factory=dict)
    # unwind action or catch block -> the stubs whose FuncInfo names it
    pieces: dict[int, set[int]] = field(default_factory=dict)
    # piece -> "unwind" | "catch"
    kind: dict[int, str] = field(default_factory=dict)


def scan(binary: Binary, con: sqlite3.Connection) -> Scaffolding:
    text = next(s for s in binary.sections if s.name == ".text")
    data = binary.read(text.va, text.vsize)
    out = Scaffolding()

    # `B8 imm32 E9 rel32` landing on the frame handler, with a FuncInfo
    # magic behind the immediate.
    i = 0
    while True:
        i = data.find(b"\xb8", i)
        if i < 0 or i + 10 > len(data):
            break
        if data[i + 5] == 0xE9:
            rel = struct.unpack_from("<i", data, i + 6)[0]
            info = struct.unpack_from("<I", data, i + 1)[0]
            if (text.va + i + 10 + rel == FRAME_HANDLER
                    and binary.u32(info) in _MAGIC):
                out.stubs[text.va + i] = info
        i += 1

    for stub, info in out.stubs.items():
        states, unwind, tries, trymap = struct.unpack(
            "<IIII", binary.read(info + 4, 16))
        for k in range(states):
            _, action = struct.unpack("<iI", binary.read(unwind + 8 * k, 8))
            if action:
                out.pieces.setdefault(action, set()).add(stub)
                out.kind.setdefault(action, "unwind")
        for k in range(tries):
            _, _, _, count, handlers = struct.unpack(
                "<iiiiI", binary.read(trymap + 20 * k, 20))
            for c in range(count):
                block = struct.unpack(
                    "<IIiI", binary.read(handlers + 16 * c, 16))[3]
                out.pieces.setdefault(block, set()).add(stub)
                out.kind[block] = "catch"

    starts = [r[0] for r in con.execute("SELECT va FROM func ORDER BY va")]
    for stub in out.stubs:
        pattern = b"\x68" + struct.pack("<I", stub)
        j = data.find(pattern)
        while j >= 0:
            k = bisect.bisect_right(starts, text.va + j) - 1
            if k >= 0:
                if out.parent.setdefault(stub, starts[k]) != starts[k]:
                    raise SystemExit(
                        f"обработчик 0x{stub:08x}: два родителя, "
                        f"0x{out.parent[stub]:08x} и 0x{starts[k]:08x}")
            j = data.find(pattern, j + 1)
    return out


def classify(eh: Scaffolding, done: set[int]) -> dict[int, str]:
    """Начало обвязки -> `stub`/`unwind`/`catch` с суффиксом `-dead`/`-live`.

    Обработчик без найденного родителя считается живым: доказательства
    смерти нет.
    """
    def dead(stub: int) -> bool:
        return eh.parent.get(stub) in done

    out: dict[int, str] = {}
    for stub in eh.stubs:
        out[stub] = "stub-" + ("dead" if dead(stub) else "live")
    for piece, stubs in eh.pieces.items():
        state = "dead" if all(dead(s) for s in stubs) else "live"
        out[piece] = f"{eh.kind[piece]}-{state}"
    return out


# _except_handler3; every SEH frame of the CRT names it.
EXCEPT_HANDLER3 = 0x007CD5E4


@dataclass
class SehFrames:
    """Куски SEH-кадров рантайма, которые принадлежат телу родителя.

    Кадр `_except_handler3` строит пролог родителя: `push -1; push <таблица
    областей>; push 0x007CD5E4`. В таблице на каждый уровень `try` три слова:
    объемлющий уровень, фильтр и обработчик; фильтр ноль -- обработчик есть
    блок `__finally`. MSVC кладёт эти блоки в тело родителя, а за ними --
    остаток родителя, куда тот прыгает через блок. База режет всё это на
    отдельные тела: у блока затравка `call-target`, у остатка -- ручная.

    Ни фильтр, ни блок `__except`, ни остаток не функции: у них нет своего
    кадра, они читают кадр родителя через `ebp`. Кадр строит пролог
    родителя, и у подменённого родителя там наш `E9` -- куски мертвы так же,
    как обвязка C++ EH. Блок `__finally`, кадра не читающий (`push N; call
    _unlock; ret`), -- обычная функция, и наш код зовёт её по адресу; она
    пишется подменой, а не списывается.
    """
    # piece -> the parents whose frames reach it
    parents: dict[int, set[int]] = field(default_factory=dict)
    # piece -> "finally" | "filter" | "except" | "tail"
    kind: dict[int, str] = field(default_factory=dict)
    # pieces that read no parent frame: functions in their own right
    frameless: set[int] = field(default_factory=set)
    # every body of a frame: the parent and its pieces
    frames: dict[int, set[int]] = field(default_factory=dict)


def _borrows_frame(insns) -> bool:
    """Читает ли код `ebp`, не построив его: кадр тогда чужой."""
    for ins in insns:
        if ins.mnem == "push" and ins.ops == "ebp":
            return False
        if ins.mnem == "mov" and ins.ops.startswith("ebp,"):
            return False
        if "ebp" in ins.ops:
            return True
        # Linear past a `jmp`: the rest of a parent may open with one
        # (0x007DCCF0 `jmp 0x007DCDC4`), and a function of its own never
        # reads ebp before building it anyway.
        if ins.mnem.startswith("ret"):
            return False
    return False


def seh_scan(binary: Binary, con: sqlite3.Connection) -> SehFrames:
    from .disasm import disassemble

    text = next(s for s in binary.sections if s.name == ".text")
    data = binary.read(text.va, text.vsize)
    funcs = con.execute("SELECT va, end FROM func ORDER BY va").fetchall()
    starts = [f[0] for f in funcs]
    ends = dict(funcs)

    def body_at(va: int) -> int | None:
        k = bisect.bisect_right(starts, va) - 1
        if k >= 0 and funcs[k][0] <= va < funcs[k][1]:
            return funcs[k][0]
        return None

    out = SehFrames()
    tail = b"\x68" + struct.pack("<I", EXCEPT_HANDLER3)
    j = data.find(tail)
    while j >= 0:
        at = text.va + j
        j = data.find(tail, j + 1)
        if data[at - text.va - 5] != 0x68:
            continue
        table = struct.unpack_from("<I", data, at - text.va - 4)[0]
        parent = body_at(at)
        if parent is None:
            continue
        # How many levels: the largest trylevel the parent stores in
        # [ebp-4]. Reading the table until it looks wrong would walk into
        # the next one, which starts with -1 all the same.
        levels = 0
        for ins in disassemble(binary, parent, ends[parent]):
            if (ins.mnem == "mov"
                    and ins.ops.startswith("DWORD PTR [ebp-0x4],0x")):
                value = int(ins.ops.rsplit(",", 1)[1], 16)
                if value < 0x80000000:
                    levels = max(levels, value + 1)
        frame = [parent]
        for k in range(max(levels, 1)):
            _, filt, handler = struct.unpack(
                "<iII", binary.read(table + 12 * k, 12))
            pairs = [(handler, "finally" if filt == 0 else "except")]
            if filt:
                pairs.append((filt, "filter"))
            for piece, kind in pairs:
                if not text.va <= piece < text.va + text.vsize:
                    continue
                out.parents.setdefault(piece, set()).add(parent)
                out.kind.setdefault(piece, kind)
                if piece in ends:
                    frame.append(piece)
        # The rest of the parent: bodies its code jumps into that read the
        # parent's frame. A walk, since a tail may jump on to another.
        seen = set(frame)
        while frame:
            src = frame.pop()
            for ins in disassemble(binary, src, ends[src]):
                if not ins.mnem.startswith("j"):
                    continue
                try:
                    target = int(ins.ops, 16)
                except ValueError:
                    continue
                # A jump lands in the middle of a body as often as at its
                # start: the database cut the parent where a seed fell.
                target = body_at(target)
                if target is None or target in seen:
                    continue
                if not _borrows_frame(
                        disassemble(binary, target, ends[target])):
                    continue
                seen.add(target)
                frame.append(target)
                out.parents.setdefault(target, set()).add(parent)
                out.kind.setdefault(target, "tail")
        out.frames.setdefault(parent, set()).update(seen)

    for piece in out.parents:
        if piece in ends and not _borrows_frame(
                disassemble(binary, piece, ends[piece])):
            out.frameless.add(piece)
    return out


def seh_records(con: sqlite3.Connection, seh: SehFrames, done: set[int],
                called: set[int]) -> dict[int, tuple[int, str]]:
    """Запись базы, начинающаяся с куска SEH-кадра -> (размер, вид).

    Мёртв кусок, читающий кадр родителя, если подменены все родители и ни
    наш код, ни чужой не зовёт его сам: ссылка снаружи кадра --
    свидетельство, что это не кусок, а функция. Кусок без чтения кадра
    живым считается всегда: он функция, и писать его надо.
    """
    funcs = con.execute("SELECT va, end FROM func ORDER BY va").fetchall()
    starts = [f[0] for f in funcs]

    def body_at(va: int) -> int | None:
        k = bisect.bisect_right(starts, va) - 1
        if k >= 0 and funcs[k][0] <= va < funcs[k][1]:
            return funcs[k][0]
        return None

    out: dict[int, tuple[int, str]] = {}
    for va, size in con.execute("SELECT va, size FROM func"):
        if va not in seh.parents:
            continue
        mine = set().union(*(seh.frames[p] for p in seh.parents[va]))
        foreign = [src for (src,) in con.execute(
                       "SELECT src FROM xref WHERE dst = ? AND kind IN "
                       "('call', 'funcptr', 'vtable', 'data')", (va,))
                   if body_at(src) not in mine]
        dead = (va not in seh.frameless and va not in called
                and not foreign and seh.parents[va] <= done)
        out[va] = (size, f"seh-{seh.kind[va]}-{'dead' if dead else 'live'}")
    return out


def records(con: sqlite3.Connection,
            state: dict[int, str]) -> dict[int, tuple[int, str]]:
    """Запись базы, начинающаяся с обвязки -> (размер, вид).

    Вид записи -- вид её начала; `-dead` только если мертвы все куски
    обвязки внутри неё: запись бывает склейкой нескольких функций размотки,
    и одна живая оставляет живой всю запись.
    """
    pieces = sorted(state)
    out: dict[int, tuple[int, str]] = {}
    for va, end, size in con.execute("SELECT va, end, size FROM func"):
        if va not in state:
            continue
        lo = bisect.bisect_left(pieces, va)
        hi = bisect.bisect_left(pieces, end)
        kind = state[va].rsplit("-", 1)[0]
        alive = any(state[p].endswith("-live") for p in pieces[lo:hi])
        out[va] = (size, f"{kind}-{'live' if alive else 'dead'}")
    return out

"""Формы: функции с одинаковым скелетом инструкций.

`twins` находит копии, совпадающие байт в байт. Их мало по сравнению с тем,
что оставил MSVC на самом деле: один и тот же шаблон, инстанцированный по
разным смещениям, даёт функции, у которых совпадает ВСЁ, кроме чисел —
мнемоники, порядок, регистры, формы операндов. Такая группа пишется одной
реализацией с параметрами, ровно как `src/game/stl/legacy/tinyleaves.cpp`, где
семьдесят форм закрывают около тысячи функций.

Скелет получается вычёркиванием: каждое шестнадцатеричное число в операндах
заменяется на `#`, остальное остаётся как есть. Числа при этом не теряются —
они складываются рядом, чтобы по группе было видно, один это шаблон с разными
смещениями или разные функции, случайно совпавшие формой.

Проверка ничего не утверждает и ничего не ломает: она показывает, где лежит
работа, и сортирует её по числу вызывающих.
"""

from __future__ import annotations

import re
from collections import defaultdict

from .binary import Binary
from .disasm import disassemble

_HEX = re.compile(r"0x[0-9a-fA-F]+")

# Меньше пяти байт не подменить, больше двухсот — уже не форма, а функция.
_MIN_SIZE = 5
_MAX_SIZE = 200


def _skeleton(binary: Binary, va: int, end: int) -> tuple[str, tuple]:
    """(скелет, числа) одной функции."""
    parts: list[str] = []
    numbers: list[int] = []
    for insn in disassemble(binary, va, end):
        ops = insn.ops or ""
        for hit in _HEX.finditer(ops):
            numbers.append(int(hit.group(0), 16))
        parts.append(insn.mnem + " " + _HEX.sub("#", ops))
    return "; ".join(parts), tuple(numbers)


def groups(db, binary: Binary, replaced: set[int], limit: int = 40):
    """Группы одинаковой формы, где есть неподменённые функции."""
    rows = db.execute(
        "SELECT va, end, size, calls_in FROM func "
        "WHERE size BETWEEN ? AND ? ORDER BY va", (_MIN_SIZE, _MAX_SIZE)
    ).fetchall()

    by_shape: dict[str, list[tuple]] = defaultdict(list)
    for va, end, size, calls_in in rows:
        if binary.read(va, size) is None:
            continue
        shape, numbers = _skeleton(binary, va, end)
        if not shape:
            continue
        by_shape[shape].append((va, size, calls_in, numbers))

    out = []
    for shape, members in by_shape.items():
        todo = [m for m in members if m[0] not in replaced]
        if not todo:
            continue
        done = [m for m in members if m[0] in replaced]
        # Сколько чисел в форме вообще меняется от копии к копии.
        varying = 0
        if len(members) > 1:
            width = len(members[0][3])
            if all(len(m[3]) == width for m in members):
                varying = sum(
                    1 for i in range(width)
                    if len({m[3][i] for m in members}) > 1)
            else:
                varying = -1        # разной длины: форма совпала случайно
        out.append({
            "shape": shape,
            "todo": todo,
            "done": done,
            "varying": varying,
            "weight": sum(m[2] for m in todo),
        })

    out.sort(key=lambda g: (-len(g["todo"]), -g["weight"]))
    return out[:limit], len(by_shape)

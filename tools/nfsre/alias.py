"""Сверка общих указателей: что оригинал разрешает вызывать на месте.

Шестая механическая проверка, заведённая после чёрного мира 28 августа.

`ChangeBasis` (0x0045e1a0) меняет руку координат матрицы 4×4 и вызывается
на месте — `ChangeBasis(m, m)` из 0x0044b08d. Оригинал ради этого случая
открывает восемь байт на стеке в самом начале и вычитывает туда всю вторую
строку исходной матрицы, прежде чем записать хоть одно поле ответа. Мы писали
в том же порядке, но без этой оговорки: первый же оператор затирал `source[4]`,
и вся первая строка результата собиралась из уже испорченных значений. Ни
`abi`, ни `consts`, ни `regs` такого не видят — соглашения целы, адреса целы,
регистры целы; в игре исчезает мир, а в катсцене остаётся.

Проверка ищет в оригинале вызовы, где одно и то же значение уходит двумя
разными аргументами, и оставляет из них те, чья цель у нас подменена. Дальше
смотреть глазами: если в нашей подмене запись в ответ стоит раньше чтения
источника, это тот же дефект. Лечится тем же, чем лечит его оригинал, —
локальной копией того, что будет затёрто.

Значения прослеживаются символически и только там, где след однозначен:
`lea r,[esp+d]` даёт адрес кадра, `mov r1,r2` его переносит, любая другая
запись в регистр делает значение неизвестным и из сравнения выпадает. Поэтому
ложных срабатываний тут не бывает, а пропуски — бывают: указатель, пришедший
из памяти или посчитанный арифметикой, проверка не сведёт.

Номера аргументов в отчёте — это номера `push`, а не номера в объявлении:
порядок обратный, и лишний `push` сохранения регистра их сдвигает. Значащ сам
факт совпадения, а не индексы.

`data/alias-baseline.txt` перечисляет цели, про которые уже прочитано, что
вызов на месте им не вредит; гасится по цели, а не по вызову. В нём только
случаи, где совпали два стековых аргумента: они разобраны все. Вызовы вида
`this == аргумент` у thiscall — вторая половина находки — разобрана 29
августа: все цели оказались cdecl-функциями, чьи оригиналы ecx не читают,
и занесены в остаток. Проверка печатает число неразобранных каждый раз,
чтобы это не забылось.
"""

from __future__ import annotations

import re
from pathlib import Path

from .disasm import disassemble

REGS = ("eax", "ecx", "edx", "ebx", "esi", "edi", "ebp")

_LEA_ESP = re.compile(r"^(\w+),\[esp(?:\+(0x[0-9a-f]+))?\]$")
_MOV_RR = re.compile(r"^(\w+),(\w+)$")
_CALL_ABS = re.compile(r"^0x([0-9a-f]+)$")


class Unknown:
    """Неизвестное значение: у каждой записи в регистр своё, ни с чем не равно."""

    __slots__ = ()


def _dest(ops: str) -> str | None:
    head = ops.split(",", 1)[0].strip()
    return head if head in REGS else None


# Запись в слот, который уже положили на стек. Оригинал делает так там, где
# значение считается после того, как под него занято место: `push ecx` держит
# слот, `fstp DWORD PTR [esp]` кладёт в него число. Без этого шага слот так и
# остаётся прослеженным указателем, и два разных аргумента выглядят одним.
_ESP_SLOT = re.compile(r"^(?:[A-Z]+ PTR )?\[esp(?:\+0x([0-9a-f]+))?\]$")

# Мнемоники x87, у которых единственный операнд — приёмник.
_FPU_STORES = frozenset(("fstp", "fst", "fistp", "fist", "fbstp"))


def _slot_written(mnem: str, ops: str) -> int | None:
    """Смещение от esp, куда пишет инструкция, или None."""
    if mnem in ("cmp", "test", "push"):
        return None
    if mnem in _FPU_STORES:
        first = ops.strip()
    elif "," in ops:
        first = ops.split(",", 1)[0].strip()
    else:
        return None
    hit = _ESP_SLOT.match(first)
    if hit is None:
        return None
    return int(hit.group(1), 16) if hit.group(1) else 0


def scan(binary, con, targets: set[int]) -> list[tuple[int, int, bool, str]]:
    """[(адрес вызова, цель, это ли ecx, чем совпали)] по всему образу."""
    if not targets:
        return []

    # xref.src — адрес самой инструкции call, а не начало функции.
    callers: dict[int, int] = {}
    for row in con.execute(
            "SELECT DISTINCT src FROM xref WHERE kind='call' AND dst IN (%s)"
            % ",".join(str(t) for t in targets)):
        owner = con.execute(
            "SELECT va, end FROM func WHERE va <= ? ORDER BY va DESC LIMIT 1",
            (row[0],)).fetchone()
        if owner is not None and row[0] < owner["end"]:
            callers[owner["va"]] = owner["end"]

    hits: list[tuple[int, int, bool, str]] = []
    for va, end in sorted(callers.items()):
        hits.extend(_walk(binary, va, end, targets))
    return hits


def _walk(binary, va: int, end: int,
          targets: set[int]) -> list[tuple[int, int, bool, str]]:
    reg: dict[str, object] = {r: Unknown() for r in REGS}
    depth = 0                    # байт на стеке сверх кадра входа
    pushes: list[object] = []
    found: list[tuple[int, int, bool, str]] = []

    for insn in disassemble(binary, va, end):
        mnem, ops = insn.mnem, (insn.ops or "")

        if mnem == "push":
            pushes.append(reg[ops] if ops in REGS else Unknown())
            depth += 4
            continue

        written = _slot_written(mnem, ops)
        if written is not None and pushes:
            # Слоты нумеруются от вершины: [esp] — последний push.
            index = len(pushes) - 1 - written // 4
            if 0 <= index < len(pushes):
                pushes[index] = Unknown()
            else:
                # Запись мимо разобранных слотов: считать прослеженным больше
                # нечего, всё, что лежит ниже, могло сдвинуться.
                pushes = [Unknown()] * len(pushes)

        if mnem == "call":
            hit = _CALL_ABS.match(ops)
            if hit is not None and int(hit.group(1), 16) in targets:
                found.extend(
                    _duplicates(insn.va, int(hit.group(1), 16),
                                pushes + [reg["ecx"]]))
            pushes = []
            for scratch in ("eax", "ecx", "edx"):
                reg[scratch] = Unknown()
            continue

        if mnem == "lea":
            hit = _LEA_ESP.match(ops.replace(" ", ""))
            if hit is not None and hit.group(1) in REGS:
                offset = int(hit.group(2), 16) if hit.group(2) else 0
                reg[hit.group(1)] = f"S{offset - depth:+d}"
                continue

        if mnem == "mov":
            hit = _MOV_RR.match(ops.replace(" ", ""))
            if hit is not None and hit.group(1) in REGS \
                    and hit.group(2) in REGS:
                reg[hit.group(1)] = reg[hit.group(2)]
                continue

        if mnem == "pop":
            depth -= 4
        elif mnem == "sub" and ops.startswith("esp,0x"):
            depth += int(ops.split(",", 1)[1], 16)
        elif mnem == "add" and ops.startswith("esp,0x"):
            depth -= int(ops.split(",", 1)[1], 16)

        target = _dest(ops)
        if target is not None and mnem not in ("cmp", "test", "push"):
            reg[target] = Unknown()

    return found


def _duplicates(site: int, target: int,
                args: list[object]) -> list[tuple[int, int, bool, str]]:
    """Пары аргументов, несущих одно и то же прослеженное значение."""
    last = len(args) - 1          # псевдоаргумент: ecx, он же this
    out: list[tuple[int, int, bool, str]] = []
    for index, value in enumerate(args):
        if isinstance(value, Unknown):
            continue
        for other in range(index):
            if args[other] == value:
                where = "this" if index == last else f"push {index}"
                out.append((site, target, index == last,
                            f"{where} == push {other}  ({value})"))
                break
    return out


def load_baseline(path: Path) -> set[int]:
    """Цели, про которые уже известно, что вызов на месте им не вредит."""
    out: set[int] = set()
    if not path.exists():
        return out
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.split("#", 1)[0].strip()
        if line:
            out.add(int(line.split()[0], 16))
    return out

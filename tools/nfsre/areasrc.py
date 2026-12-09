"""Модель области на месте `.text` оригинала для `make trampolines`.

Только стандартная библиотека. Кода оригинала в своём exe с 30 сентября
2026 нет: тела короче пяти байт пишутся на C++ под `NFS_BIND_ENTRY`
(core/hook.h), входы посреди тел -- метками `NFS_ASM_ENTRY` в наших голых
копиях (core/original.h). Данных в `.text` у него тоже нет: единственные
записи `src/selfboot/textdata.S` (блоки `nfs_at НАЧАЛО, КОНЕЦ`), три
массива DIOBJECTDATAFORMAT, мертвы с того же дня -- форматы DirectInput
даёт libdinput8 (src/game/input/legacy/dataformats.h), и файл снят. Читатель
блоков остался: новый блок в textdata.S сверит `make trampolines`.

`write_area` пишет модель области на месте `.text` оригинала
(`0x00401000`..`0x0088F2A5`), которую сверяет `make trampolines`; в exe
её нет.
"""
from __future__ import annotations

import re
from pathlib import Path

TEXT_START = 0x00401000
TEXT_END = 0x0088F2A5          # .text оригинала: vsize 0x48E2A5
TEXTDATA_SOURCE = (Path(__file__).resolve().parents[2]
                   / "build/legacy-data/textdata.S")

_AT = re.compile(r"^nfs_at\s+0x([0-9a-fA-F]+)\b(?:\s*,\s*0x([0-9a-fA-F]+)\b)?")

Blocks = dict[int, tuple[int, list[str]]]


def _read_blocks(path: Path) -> tuple[dict[int, list[str]],
                                      dict[int, int], list[str]]:
    """Блоки `nfs_at АДРЕС[, КОНЕЦ]`: строки, концы и ошибки разбора. Блок
    -- строки до следующего `nfs_at`; комментарии в его хвосте относятся
    уже к следующему."""
    blocks: dict[int, list[str]] = {}
    ends: dict[int, int] = {}
    errors: list[str] = []
    current: list[str] | None = None
    for n, line in enumerate(path.read_text().splitlines(), 1):
        m = _AT.match(line)
        if m is not None:
            va = int(m.group(1), 16)
            if va in blocks:
                errors.append(f"{path}:{n}: второй блок 0x{va:08x}")
            if m.group(2):
                ends[va] = int(m.group(2), 16)
                if ends[va] <= va:
                    errors.append(f"{path}:{n}: конец не дальше начала")
            current = blocks.setdefault(va, [])
            current.append(line)
        elif current is not None:
            current.append(line)
        elif line.strip() and not line.lstrip().startswith("#"):
            errors.append(f"{path}:{n}: код до первого nfs_at")
    for lines in blocks.values():
        while lines and (not lines[-1].strip()
                         or lines[-1].lstrip().startswith("#")):
            lines.pop()
    return blocks, ends, errors


def read_code(path: Path) -> tuple[Blocks, list[str]]:
    """Блоки с диапазоном: у каждого обязан быть конец."""
    blocks, ends, errors = _read_blocks(path)
    out: Blocks = {}
    for va, lines in blocks.items():
        if va not in ends:
            errors.append(f"{path}: у блока 0x{va:08x} нет конца")
            continue
        out[va] = (ends[va], lines)
    return out, errors


def _disjoint(blocks: Blocks) -> list[str]:
    ranges = sorted((va, end) for va, (end, _) in blocks.items())
    return [f"участки 0x{a:08x} и 0x{b:08x} пересекаются"
            for (a, a_end), (b, _) in zip(ranges, ranges[1:]) if b < a_end]


def read_textdata(path: Path = TEXTDATA_SOURCE) -> tuple[Blocks, list[str]]:
    """Записи данных в `.text`: адрес -> (конец, строки). Нет файла -- нет
    записей."""
    if not path.exists():
        return {}, []
    blocks, errors = read_code(path)
    return blocks, errors + _disjoint(blocks)


def write_area(path: Path, data: Blocks,
               jumps: dict[int, str] | None = None) -> None:
    """`.S` модели области: `int3` и блоки по `.org`, с `jumps` (адрес ->
    символ тела) на месте каждого перехода -- `jmp "символ"`. Её сверяет
    `make trampolines`; в exe она не входит."""
    jumps = jumps or {}
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w") as fh:
        fh.write("# Сгенерировано tools/nfsre/areasrc.py, руками не править.\n")
        fh.write("# Область переходников на месте .text speed.exe: "
                 f"0x{TEXT_START:08X}..0x{TEXT_END:08X}.\n")
        fh.write('\t.section .otext,"xr"\n')
        fh.write("nfs_otext:\n")
        fh.write("\t.macro nfs_at va, end=0\n"
                 f"\t.org \\va - 0x{TEXT_START:x}, 0xcc\n"
                 "\t.endm\n")
        for original in sorted(set(jumps) | set(data)):
            if original in jumps:
                fh.write(f"\t.org 0x{original - TEXT_START:x}, 0xcc\n")
                fh.write(f'\tjmp "{jumps[original]}"\t'
                         f"# 0x{original:08x}\n")
                continue
            fh.write("\n".join(data[original][1]) + "\n")
            fh.write(f"nfs_end_{original:08x}:\n")
        fh.write(f"\t.org 0x{TEXT_END - TEXT_START:x}, 0xcc\n")

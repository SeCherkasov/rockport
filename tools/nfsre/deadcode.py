"""Тела, мёртвые в самом оригинале.

Заведено 28 сентября 2026, когда разводка долга `unknown/` упёрлась в тела,
о которых граф не говорит ничего: на них нет ни вызова, ни ссылки. MSVC
собирал игру без `/OPT:REF`, и неиспользуемые функции единиц трансляции
остались в образе; наша подмена такого тела не исполняется никогда, и
подсистему ему не доказать ни вызывающими, ни соседями по vtable.

Тело мёртво, если сразу всё:

- в базе на него нет ни одного ребра `xref` любого вида и оно не стоит в
  слоте vtable;
- его адрес не встречается в образе ни одним 32-битным словом с любого
  смещения (таблица указателей, литерал в коде, данные в `.text`);
- ни одна пара `E8`/`E9 rel32` и `0F 8x rel32` с любого смещения `.text` на
  него не указывает — так ловится вызов из кода, который разметка не нашла.

Затем замыкание: тело, все ссылки на которое приходят из мёртвых тел, тоже
мертво, если его адреса нет словом в образе и нет в vtable. Ссылкой здесь
считается и `rel32` из байтового скана: в базе рёбер переходов нет, и до
28 сентября 2026 замыкание их не видело — тело, которое зовут только мёртвые,
а хвостом в него прыгает живое, числилось мёртвым (семь таких в `dead/`). Ссылка, чей
источник не лежит ни в одном теле (данные, неразмеченный код), делает тело
живым. Всё несовпадение идёт в сторону жизни: случайное слово в данных
оставит мёртвое тело живым, но не наоборот.

Не видно отсюда одно: адрес, вычисленный на ходу из базы и смещения. Такого
приёма у этого компилятора для кода мы не встречали, но проверки ему нет.
"""

from __future__ import annotations

import bisect
import collections
import re
import sqlite3
import struct

import pefile

from . import subsys


def dead_bodies(con: sqlite3.Connection, exe) -> set[int]:
    pe = pefile.PE(str(exe))
    base = pe.OPTIONAL_HEADER.ImageBase
    image = pe.get_memory_mapped_image()

    words: set[int] = set()
    for shift in range(4):
        tail = (len(image) - shift) // 4 * 4
        words.update(v for (v,) in
                     struct.iter_unpack("<I", image[shift:shift + tail]))

    # rel32 target -> addresses of the E8/E9/0F 8x bytes that name it. The
    # database has no edges for jumps, so a tail jump is seen only here.
    targets: dict[int, set[int]] = collections.defaultdict(set)
    for section in pe.sections:
        if not section.Name.rstrip(b"\0").startswith(b".text"):
            continue
        lo = section.VirtualAddress
        code = image[lo:lo + section.Misc_VirtualSize]
        for m in re.finditer(rb"[\xe8\xe9]", code, re.S):
            i = m.start()
            if i + 5 <= len(code):
                rel = struct.unpack_from("<i", code, i + 1)[0]
                targets[(base + lo + i + 5 + rel) & 0xFFFFFFFF].add(
                    base + lo + i)
        for m in re.finditer(rb"\x0f[\x80-\x8f]", code, re.S):
            i = m.start()
            if i + 6 <= len(code):
                rel = struct.unpack_from("<i", code, i + 2)[0]
                targets[(base + lo + i + 6 + rel) & 0xFFFFFFFF].add(
                    base + lo + i)

    slots = {t for (t,) in con.execute("SELECT target FROM vtable_entry")}
    owner = subsys._owner_of(con)
    sources: dict[int, set] = collections.defaultdict(set)
    for src, dst in con.execute("SELECT src, dst FROM xref"):
        sources[dst].add(owner(src))
    for dst, srcs in targets.items():
        sources[dst].update(owner(src) for src in srcs)
    funcs = [va for (va,) in con.execute("SELECT va FROM func")]

    dead = {va for va in funcs
            if va not in sources and va not in slots
            and va not in words and va not in targets}
    grew = True
    while grew:
        grew = False
        for va in funcs:
            if va in dead or va in slots or va in words:
                continue
            refs = sources.get(va)
            if refs and None not in refs and \
                    all(r in dead for r in refs if r != va):
                dead.add(va)
                grew = True
    return dead


def orphaned(con: sqlite3.Connection, binary, gone: set[int],
             removed: list[tuple[int, int, str]]) -> set[int]:
    """Тела, до которых в своём exe нет пути: сироты подмен.

    Заведено 30 сентября 2026 ради точного счёта кода. Тело — сирота, если
    на него есть ссылки, но каждая приходит из тела в `gone` (подменённого,
    мёртвого в оригинале, мёртвой обвязки EH/SEH) или из объекта данных,
    снятого как мёртвый (`src/selfboot/data/removed.txt`); затем
    замыкание — сирота сироты тоже сирота. Ссылки те же, что у
    `dead_bodies`, но слово в образе считается ссылкой только там, где его
    называет `.reloc` оригинала: невыровненное `0x007F8500` по
    `0x008F15BF` — два соседних шорта таблицы, а не указатель, и тело без
    единой такой ссылки (кроме точки входа) тоже здесь.

    Довод, почему такое тело не исполняется: наш код зовёт тела оригинала
    только по имени `nfs_code_N`, а имени неподменённого тела в exe нет —
    сборка упала бы на неразрешённой ссылке. Живой код оригинала на него не
    ведёт по построению. Остаётся одно, чего отсюда не видно: адрес,
    вычисленный на ходу, — как и у `dead_bodies`.
    """
    starts = [va for (va,) in con.execute("SELECT va FROM func ORDER BY va")]
    sizes = dict(con.execute("SELECT va, size FROM func"))

    def owner(a: int):
        i = bisect.bisect_right(starts, a) - 1
        if i < 0:
            return None
        va = starts[i]
        return va if a < va + max(sizes[va], 1) else None

    cut = sorted((a, a + n) for a, n, _ in removed)
    cut_starts = [a for a, _ in cut]

    def in_removed(a: int) -> bool:
        i = bisect.bisect_right(cut_starts, a) - 1
        return i >= 0 and a < cut[i][1]

    live = object()
    sources: dict[int, set] = collections.defaultdict(set)
    for src, dst in con.execute("SELECT src, dst FROM xref"):
        sources[dst].add(owner(src))
    pe = pefile.PE(str(binary.path))
    base = pe.OPTIONAL_HEADER.ImageBase
    image = pe.get_memory_mapped_image()
    for section in pe.sections:
        if not section.Name.rstrip(b"\0").startswith(b".text"):
            continue
        lo = section.VirtualAddress
        code = image[lo:lo + section.Misc_VirtualSize]
        for m in re.finditer(rb"[\xe8\xe9]", code, re.S):
            i = m.start()
            if i + 5 <= len(code):
                rel = struct.unpack_from("<i", code, i + 1)[0]
                sources[(base + lo + i + 5 + rel) & 0xFFFFFFFF].add(
                    owner(base + lo + i))
        for m in re.finditer(rb"\x0f[\x80-\x8f]", code, re.S):
            i = m.start()
            if i + 6 <= len(code):
                rel = struct.unpack_from("<i", code, i + 2)[0]
                sources[(base + lo + i + 6 + rel) & 0xFFFFFFFF].add(
                    owner(base + lo + i))
    for site in binary.relocations():
        value = binary.u32(site)
        if not binary.is_code(value):
            continue
        if binary.is_code(site):
            sources[value].add(owner(site))
        elif in_removed(site):
            sources[value].add("removed")
        else:
            sources[value].add(live)

    out: set[int] = set()
    grew = True
    while grew:
        grew = False
        for va in starts:
            if va in gone or va in out:
                continue
            refs = sources.get(va)
            if not refs:
                # Ни ребра, ни `rel32`, ни слова по `.reloc`: `dead_bodies`
                # держит такое тело живым из-за случайного слова в данных.
                if va != binary.entry_point:
                    out.add(va)
                    grew = True
                continue
            if all(r == "removed" or r == va or r in gone or r in out
                   for r in refs):
                out.add(va)
                grew = True
    return out

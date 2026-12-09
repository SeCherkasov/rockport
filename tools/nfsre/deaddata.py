"""Отчёт о мёртвых объектах копии данных оригинала.

Копия (src/**/original_data/) написана с оригинала целиком, объект за
объектом карты `make globals`. Часть её свой exe не читает никогда: код,
который её читал, заменён нашим и лежит в резерве. Снимается только то,
у чего есть **свидетельство** мёртвости, а не одно лишь «никто не
называет»: объект карты бывает куском массива, до которого живой сосед
доходит смещением, и такое отсутствие ссылки ничего не доказывает.

Живое -- замыкание от корней по указателям оригинала (его `.reloc`) и RVA
каталога импорта: корни -- объекты, куда ведут имена `nfs_data_N` нашей
библиотеки; записи src/selfboot/textdata.S живы, пока на них указывает
живой объект. Из неживого снимается:

- **eh** -- объект держит указатель на код без имени и ни одного на код с
  именем: таблицы C++ EH и SEH подменённых родителей (`make codeptrs`,
  `make eh`), их заглушки и funclet'ы исходной формы не имеют; либо сам
  объект -- таблица кадра (FuncInfo, карта размотки, карта try,
  обработчики catch, таблица областей SEH) или таблица `switch`, чей
  читатель мёртв по `make codeptrs` (`Report.dead_tables`), и не шире её;
- **импорт** -- каталог импорта оригинала, его таблицы имён и адресов,
  записи «подсказка, имя» и имена DLL: свой exe берёт импорт из таблицы
  компоновщика (src/platform/win32/import_slots.txt), и слоты оригинала никто не
  называет;
- **прочтено** -- объекты `READ`, каждый со своим обоснованием;
- **за мёртвым** -- неживой объект, на который указывает снятый (или
  снятая запись textdata.S): до неподвижной точки.

Неживое без свидетельства остаётся и печатается числом.
"""
from __future__ import annotations

import bisect
import csv
import hashlib
import json
import re
import struct
from dataclasses import dataclass, field
from pathlib import Path

from .binary import Binary
from .datanames import LABEL_CPP
from .datasrc import IMAGE_BASE, ORIGINAL, rva_cells

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "src"
TEXTDATA = ROOT / "build/legacy-data/textdata.S"
REMOVED = SOURCE / "core" / "original_data" / "removed.txt"

CODE = (0x00401000, 0x00890000)

# Objects read dead by hand, each with its reason.
READ = {
    0x008C152C: "DIDATAFORMAT c_dfDIJoystick2: свой exe берёт объект "
                "libdinput8 (src/game/input/legacy/dataformats.h)",
    0x008C817C: "DIDATAFORMAT c_dfDIMouse2: то же",
    0x008C8194: "DIDATAFORMAT c_dfDIKeyboard: то же",
}

_LABEL = re.compile(r"^((rdata|data|bss)_([0-9A-F]{8})):\s*$")
_NFS_AT = re.compile(r"^nfs_at\s+0x([0-9a-f]+),\s*0x([0-9a-f]+)")
_REF = re.compile(r"\b(?:rdata|data|bss)_([0-9A-F]{8})\b")


@dataclass
class Obj:
    kind: str
    addr: int
    size: int
    path: Path
    edges: set[int] = field(default_factory=set)   # objects it points to
    pieces: set[int] = field(default_factory=set)  # textdata records
    named_code: int = 0
    unnamed_code: int = 0


READ_PROOFS = Path(__file__).with_name("deaddata_read_proofs.json")


def verified_read_points(original: Binary, objs: list[Obj], names: set[int],
                         wanted: set[int], built: Path, view: Path,
                         library: Path, registry: Path = READ_PROOFS
                         ) -> tuple[set[int], str]:
    """Apply manually proved reads only to the exact reviewed input snapshot.

    This is a consumer of reviewed witnesses, not inference from adjacent
    addresses. A changed binary (even a timestamp), owner, reader or root
    invalidates the entire snapshot. Revalidation requires a new manual
    machine-code proof; copying new hashes alone is not revalidation.
    """
    try:
        proof = json.loads(registry.read_text(encoding="utf-8"))
        if proof["version"] != 1:
            raise ValueError("версия реестра")
        expected = proof["sha256"]
        if original.sha256 != expected["original"]:
            raise ValueError("оригинал")
        for label, path in (("built", built), ("view", view),
                            ("library", library)):
            if hashlib.sha256(path.read_bytes()).hexdigest() != expected[label]:
                raise ValueError(label)
        by_addr = {o.addr: o for o in objs}
        points = set()
        owners = set()
        for row in proof["reads"]:
            owner, point = int(row["owner"], 16), int(row["point"], 16)
            width = row["width"]
            obj = by_addr.get(owner)
            if (obj is None or obj.size != row["size"]
                    or obj.kind != row["section"] or owner in owners):
                raise ValueError(f"владелец 0x{owner:08X}")
            if not (isinstance(width, int) and width > 0
                    and owner <= point < point + width <= owner + obj.size):
                raise ValueError(f"границы чтения 0x{point:08X}")
            # Reject overlapping source ownership, not just a matching label.
            if any(o.addr != owner and o.addr < point + width
                   and point < o.addr + o.size for o in objs):
                raise ValueError(f"перекрытие 0x{point:08X}")
            if int(row["reader"], 16) not in names:
                raise ValueError(f"читатель {row['reader']}")
            if int(row["base"], 16) not in wanted:
                raise ValueError(f"корень {row['base']}")
            data = original.read(owner, obj.size)
            if data is None or hashlib.sha256(data).hexdigest() != row["owner_sha256"]:
                raise ValueError(f"байты владельца 0x{owner:08X}")
            points.add(point)
            owners.add(owner)
        return points, f"проверены {len(points)} read-point свидетельства"
    except (OSError, ValueError, KeyError, TypeError) as error:
        return set(), f"read-point свидетельства не применены: {error}"


def removed(path: Path = REMOVED) -> list[tuple[int, int, str]]:
    """Снятые объекты: (адрес, длина, свидетельство), по адресу."""
    if not path.exists():
        return []
    out = []
    for line in path.read_text().splitlines():
        if not line.strip() or line.startswith("#"):
            continue
        addr, size, reason = line.split(None, 2)
        out.append((int(addr, 16), int(size), reason))
    out.sort()
    return out


def objects(data: Path = SOURCE) -> list[Obj]:
    """Объекты копии по меткам исходника; длина -- до следующей метки или
    снятого объекта той же части (rdata, data, bss)."""
    rows = []
    asm = "**/original_data/**/*.S" if data == SOURCE else "**/*.S"
    cpp = "**/original_data/**/*.cpp" if data == SOURCE else "**/*.cpp"
    for path in sorted(data.glob(asm)):
        for line in path.read_text().splitlines():
            m = _LABEL.match(line)
            if m:
                rows.append((m.group(2), int(m.group(3), 16), path))
    for path in sorted(data.glob(cpp)):
        for m in LABEL_CPP.finditer(path.read_text()):
            rows.append((m.group(2), int(m.group(3), 16), path))
    removed_file = REMOVED if data == SOURCE else data / REMOVED.name
    gone = [a for a, _, _ in removed(removed_file)]
    bounds = {kind: sorted([a for k, a, _ in rows if k == kind]
                           + [a for a in gone if lo <= a < hi] + [hi])
              for kind, (lo, hi) in ORIGINAL.items()}
    out = []
    for kind, addr, path in rows:
        b = bounds[kind]
        out.append(Obj(kind, addr, b[bisect.bisect_right(b, addr)] - addr,
                       path))
    out.sort(key=lambda o: o.addr)
    return out


def textdata_records(path: Path = TEXTDATA
                     ) -> dict[int, tuple[int, set[int]]]:
    """Запись textdata.S -> (конец, объекты копии, которые она называет)."""
    out: dict[int, tuple[int, set[int]]] = {}
    if not path.exists():
        return out
    cur = None
    for line in path.read_text().splitlines():
        m = _NFS_AT.match(line)
        if m:
            cur = int(m.group(1), 16)
            out[cur] = (int(m.group(2), 16), set())
            continue
        if cur is not None and not line.startswith("#"):
            out[cur][1].update(int(a, 16) for a in _REF.findall(line))
    return out


@dataclass
class Verdict:
    live: set[int]
    dead: dict[int, str]       # object -> evidence
    unproven: list[int]        # not live, no evidence
    mixed: list[int]           # not live, points to named and unnamed code
    records: list[int]         # textdata.S records reached only when dead


def write_unproven_ledger(path: Path, verdict: Verdict, objs: list[Obj]) -> int:
    """Export retained objects without changing their classification."""
    by_addr = {o.addr: o for o in objs}
    rows = [(a, by_addr[a].size, by_addr[a].kind)
            for a in sorted(verdict.unproven)]
    with path.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.writer(stream, delimiter="\t", lineterminator="\n")
        writer.writerow(("address", "size", "section", "reason"))
        for address, size, section in rows:
            writer.writerow((f"0x{address:08X}", size, section,
                             "нет достижимости от корней модели и "
                             "свидетельства мёртвости; объект сохранён"))
    return len(rows)


def _within(original: Binary, o: Obj, end: int) -> bool:
    """Объект не шире таблицы: за её концом у него разве что нули
    выравнивания (меньше 16 байт)."""
    extra = o.addr + o.size - end
    return extra <= 0 or (extra < 16
                          and not any(original.read(end, extra)))


def classify(original: Binary, objs: list[Obj], names: set[int],
             wanted: set[int], slots: set[int],
             tables: dict[int, int] | None = None) -> Verdict:
    """`names` -- адреса кода с именем в exe, `wanted` -- адреса
    `nfs_data_N` библиотеки, `slots` -- слоты импорта оригинала
    (src/platform/win32/import_slots.txt: имена ведут в таблицу компоновщика)."""
    tables = tables or {}
    starts = [o.addr for o in objs]
    by_addr = {o.addr: o for o in objs}

    def owner(va: int) -> int | None:
        # A pointer to the end of an object is still its own.
        k = bisect.bisect_right(starts, va) - 1
        if k >= 0 and va <= objs[k].addr + objs[k].size:
            return objs[k].addr
        return None

    records = textdata_records()
    rec_starts = sorted(records)

    def record(va: int) -> int | None:
        k = bisect.bisect_right(rec_starts, va) - 1
        if k >= 0 and va < records[rec_starts[k]][0]:
            return rec_starts[k]
        return None

    relocs = sorted(original.relocations())
    for o in objs:
        if o.kind == "bss":
            continue
        k = bisect.bisect_left(relocs, o.addr)
        while k < len(relocs) and relocs[k] <= o.addr + o.size - 4:
            value = original.u32(relocs[k])
            k += 1
            if CODE[0] <= value < CODE[1]:
                r = record(value)
                if r is not None:
                    o.pieces.add(r)
                elif value in names:
                    o.named_code += 1
                else:
                    o.unnamed_code += 1
                continue
            t = owner(value)
            if t is not None and t != o.addr:
                o.edges.add(t)

    import_objects: set[int] = set()
    for cell, target in rva_cells(original).items():
        a, t = owner(cell), owner(target)
        if a is not None and t is not None and a != t:
            by_addr[a].edges.add(t)
        # The debug directory's RVA lies in .rdata too, but it is not an
        # import; only the import directory's cells mark imports.
    dirs = original.pe.OPTIONAL_HEADER.DATA_DIRECTORY
    import_cells = {c for c in rva_cells(original)
                    if not (IMAGE_BASE + dirs[6].VirtualAddress <= c
                            < IMAGE_BASE + dirs[6].VirtualAddress
                            + dirs[6].Size)}
    # What an import cell names -- a hint-name entry (two bytes of hint,
    # then the name) or a DLL name -- is taken whole: the map starts an
    # object at the name, so the hint lies in the object before it.
    spans = []
    for c in list(import_cells):
        v = original.u32(c)
        if v and not v & 0x80000000:
            at = IMAGE_BASE + v
            end = at + 2
            while original.read(end, 1) != b"\0":
                end += 1
            spans.append((at, end + 1))
    # The name and address tables of every import, their closing zero
    # included: an import by ordinal has no RVA cell, and the address
    # table of an executable that is not bound holds the same words.
    at = IMAGE_BASE + dirs[1].VirtualAddress
    while True:
        oft, _stamp, _fwd, name, ft = struct.unpack("<5I",
                                                    original.read(at, 20))
        if not (oft or name or ft):
            break
        for table in (oft, ft):
            cell = IMAGE_BASE + table
            while True:
                import_cells.add(cell)
                if not original.u32(cell):
                    break
                cell += 4
        at += 20
    for c in import_cells:
        k = bisect.bisect_right(starts, c) - 1
        if k >= 0 and c < objs[k].addr + objs[k].size:
            import_objects.add(objs[k].addr)
    for lo, hi in spans:
        k = max(0, bisect.bisect_right(starts, lo) - 1)
        while k < len(objs) and objs[k].addr < hi:
            if objs[k].addr + objs[k].size > lo:
                import_objects.add(objs[k].addr)
            k += 1
    lo = IMAGE_BASE + dirs[1].VirtualAddress
    for o in objs:
        if o.addr < lo + dirs[1].Size and o.addr + o.size > lo:
            import_objects.add(o.addr)
    # The debug directory and the CodeView record it names: our executable
    # carries its own headers, and nothing reads the original's.
    debug_objects: set[int] = set()
    lo = IMAGE_BASE + dirs[6].VirtualAddress
    for k in range(dirs[6].Size // 28):
        size, rva = struct.unpack("<2I", original.read(lo + 28 * k + 16, 8))
        for a, n in ((lo + 28 * k, 28), (IMAGE_BASE + rva, size)):
            for o in objs:
                if o.addr < a + n and o.addr + o.size > a:
                    debug_objects.add(o.addr)

    roots = {owner(a) for a in wanted if a not in slots} - {None}
    live: set[int] = set()
    rec_live: set[int] = set()
    todo = list(roots)
    while todo:
        a = todo.pop()
        if a in live:
            continue
        live.add(a)
        o = by_addr[a]
        todo.extend(o.edges)
        for r in o.pieces:
            if r not in rec_live:
                rec_live.add(r)
                todo.extend(records[r][1])

    dead: dict[int, str] = {}
    mixed = []
    for o in objs:
        if o.addr in live or o.kind == "bss":
            continue
        if o.addr in READ:
            dead[o.addr] = "прочтено: " + READ[o.addr]
        elif o.addr in import_objects:
            dead[o.addr] = "импорт: каталог, таблицы и имена импорта оригинала"
        elif o.addr in debug_objects:
            dead[o.addr] = "отладка: каталог отладки оригинала и запись CodeView"
        elif o.addr in tables and _within(original, o, tables[o.addr]):
            dead[o.addr] = ("eh: таблица кадра или switch, чей читатель "
                            "мёртв (make codeptrs)")
        elif o.unnamed_code and not o.named_code:
            dead[o.addr] = (f"eh: {o.unnamed_code} указателей на код без "
                            "имени, ни одного на код с именем")
        elif o.unnamed_code:
            mixed.append(o.addr)
    changed = True
    while changed:
        changed = False
        for a in list(dead):
            o = by_addr[a]
            targets = set(o.edges)
            for r in o.pieces:
                if r not in rec_live:
                    targets |= records[r][1]
            for t in sorted(targets):
                if (t not in live and t not in dead
                        and by_addr[t].kind != "bss"):
                    dead[t] = (f"за мёртвым: на него указывает "
                               f"{o.kind}_{a:08X}")
                    changed = True
    unproven = [o.addr for o in objs if o.addr not in live
                and o.addr not in dead and o.kind != "bss"]
    return Verdict(live, dead, unproven, mixed,
                   sorted(set(records) - rec_live))

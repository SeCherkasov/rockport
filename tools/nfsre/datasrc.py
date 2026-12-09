"""Сверка исходных данных с оригиналом по меткам и границам объектов.

Указатели и RVA сравниваются по цели. Историческое расстояние между
независимыми объектами не является требованием к новой компоновке.
"""
from __future__ import annotations

import bisect
import re
import struct
from dataclasses import dataclass
from pathlib import Path

from . import datanames, dataruns
from .binary import Binary

IMAGE_BASE = 0x00400000


def rva_cells(binary: Binary) -> dict[int, int]:
    """Ячейка -> VA, на который указывает её RVA: импорт и отладочный каталог."""
    out: dict[int, int] = {}

    def rva(cell: int) -> None:
        v = binary.u32(cell)
        if v:
            out[cell] = IMAGE_BASE + v

    dirs = binary.pe.OPTIONAL_HEADER.DATA_DIRECTORY
    at = IMAGE_BASE + dirs[1].VirtualAddress
    while True:
        oft, _stamp, _fwd, name, ft = struct.unpack(
            "<5I", binary.read(at, 20))
        if not (oft or name or ft):
            break
        for cell in (at, at + 12, at + 16):
            rva(cell)
        # Таблица имён: слово без старшего бита -- RVA записи «подсказка,
        # имя». Таблица адресов в файле та же, пока не связана; связанная
        # держит чужие адреса, и они -- просто числа.
        t, f = IMAGE_BASE + oft, IMAGE_BASE + ft
        while True:
            v = binary.u32(t)
            if not v:
                break
            if not v & 0x80000000:
                rva(t)
                if binary.u32(f) == v:
                    rva(f)
            t += 4
            f += 4
        at += 20
    dbg = dirs[6]
    at = IMAGE_BASE + dbg.VirtualAddress
    for k in range(dbg.Size // 28):
        rva(at + 28 * k + 20)          # AddressOfRawData
    return out


# Where each part of the original's data lay in the original. Our copy of
# it lies wherever the linker puts it; the labels
# (`rdata_0089ABCD`) say where.
ORIGINAL = {"rdata": (0x00890000, 0x008E971D), "data": (0x008EA000, 0x0090E000),
            "bss": (0x0090E000, 0x009C6E10)}
# The original's sections by the parts of our copy they hold.
SECTIONS_OF_ORIGINAL = {".rdata": {"rdata"}, ".data": {"data", "bss"}}
IMPORTS = (Path(__file__).resolve().parents[2]
           / "src/platform/win32/import_slots.txt")
_OBJECT = re.compile(r"^(rdata|data|bss)_([0-9A-F]{8})$")
_COPY_SECTION = re.compile(rb"^\.(ordata|odata|obss)\$(0x[0-9A-Fa-f]{8})$")
_COPY_KIND = {b"ordata": "rdata", b"odata": "data", b"obss": "bss"}
_CODE_LABEL = re.compile(r"nfs_code_([0-9]+)$")
_CODE_PAIR = re.compile(r"nfs_pair:([0-9]+):(.+)$")


@dataclass
class Placed:
    kind: str       # rdata, data, bss
    orig: int       # адрес у оригинала
    size: int       # до следующей границы оригинала, не дальше своей подсекции
    ours: int       # адрес в собранном exe


@dataclass
class DataExtent:
    ours: int
    size: int
    original: tuple[str, int] | None


def _coff_data_extents(built: Binary) -> list[DataExtent]:
    """Начало и размер вкладов .o по AUX-записям секций в таблице COFF."""
    header = built.pe.FILE_HEADER
    start, count = header.PointerToSymbolTable, header.NumberOfSymbols
    data = built.data
    strings = start + count * 18
    if not start or strings + 4 > len(data):
        return []
    strings_end = min(strings + struct.unpack_from("<I", data, strings)[0], len(data))
    out = []
    k = 0
    while k < count:
        at = start + k * 18
        value, section, symbol_type, storage, aux = struct.unpack_from(
            "<IhHBB", data, at + 8)
        if (storage == 3 and not symbol_type and aux and k + aux < count
                and 0 < section <= len(built.sections)):
            name = data[at:at + 8].rstrip(b"\0")
            if name.startswith(b"\0" * 4):
                offset = strings + struct.unpack_from("<I", data, at + 4)[0]
                end = data.find(b"\0", offset, strings_end) if offset >= strings + 4 else -1
                name = data[offset:end] if end != -1 else b""
            match = _COPY_SECTION.fullmatch(name)
            size = struct.unpack_from("<I", data, at + 18)[0]
            if size and (match or name.partition(b"$")[0] in
                         (b".rdata", b".data", b".bss")):
                original = (_COPY_KIND[match[1]], int(match[2], 16)) if match else None
                out.append(DataExtent(built.sections[section - 1].va + value,
                                      size, original))
        k += aux + 1
    return out


def symbols(exe: Path) -> dict[str, int]:
    """Символ -> адрес в собранном exe (`nm`)."""
    import subprocess
    out = subprocess.run(["i686-w64-mingw32-nm", str(exe)],
                         capture_output=True, text=True, check=True).stdout
    names: dict[str, int] = {}
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 3:
            names[parts[2]] = int(parts[0], 16)
    return names


def code_labels(syms: dict[str, int]) -> dict[int, int]:
    return {int(match.group(1)): va for name, va in syms.items()
            if (match := _CODE_LABEL.fullmatch(name))}


def _code_targets(syms: dict[str, int]) -> tuple[dict[int, int], list[str]]:
    targets = code_labels(syms)
    candidates: dict[int, set[int]] = {}
    # PROVIDE does not emit unused aliases. Direct C++ pointers still have
    # an exact original identity in the registration pair from NFS_BIND_CODE.
    for name in syms:
        if match := _CODE_PAIR.fullmatch(name):
            address, body = int(match.group(1)), match.group(2)
            if address not in targets and body in syms:
                candidates.setdefault(address, set()).add(syms[body])
    errors = []
    for address, bodies in sorted(candidates.items()):
        if len(bodies) != 1:
            errors.append(f"0x{address:08X}: регистрация указывает на разные тела")
        else:
            targets[address] = next(iter(bodies))
    return targets, errors


def removed_objects() -> list[tuple[int, int]]:
    """Объекты копии, снятые как мёртвые: (адрес у оригинала, длина)."""
    from .deaddata import removed
    return [(a, n) for a, n, _why in removed()]


def placed(syms: dict[str, int],
           gone: list[tuple[int, int]] | None = None, *,
           data_extents: list[DataExtent] | None = None,
           short: list[tuple[Placed, int]] | None = None) -> list[Placed]:
    """Объекты по меткам и начала подсекций без метки исходного адреса."""
    if gone is None:
        gone = removed_objects()
    out: list[Placed] = []
    gone_starts = {a for a, _ in gone}
    contributions = sorted(data_extents or [], key=lambda s: s.ours)
    addresses = [s.ours for s in contributions]
    for kind, (lo, hi) in ORIGINAL.items():
        labels = {int(m.group(2), 16): va for name, va in syms.items()
                  if (m := _OBJECT.match(name)) and m.group(1) == kind}
        for s in contributions:
            if s.original is not None:
                section_kind, orig = s.original
                if section_kind == kind and orig not in gone_starts:
                    labels.setdefault(orig, s.ours)
        bounds = sorted(list(labels)
                        + [a for a, _ in gone if lo <= a < hi] + [hi])
        for orig, ours in sorted(labels.items()):
            end = bounds[bisect.bisect_right(bounds, orig)]
            size = end - orig
            i = bisect.bisect_right(addresses, ours) - 1
            if contributions:
                section = contributions[i] if i >= 0 else None
                available = (section.ours + section.size - ours if section is not None else 0)
                if size > available:
                    size = max(0, available)
                    if short is not None:
                        short.append((Placed(kind, orig, size, ours), end))
                    if not size:
                        continue
            out.append(Placed(kind, orig, size, ours))
    out.sort(key=lambda o: o.orig)
    return out


class Where:
    """Адрес оригинала -> адрес того же места в собранном exe: код --
    по зарегистрированной цели, данные -- по объекту, в который он попадает
    (указатель на конец объекта -- тоже его). Ни того ни другого --
    адрес остаётся числом (таблицы EH и SEH подменённых родителей,
    `make codeptrs`)."""

    def __init__(self, objects: list[Placed], names: dict[int, int]):
        self.objects = objects
        self.starts = [o.orig for o in objects]
        self.names = names

    def resolve(self, value: int) -> int | None:
        if value in self.names:
            return self.names[value]
        k = bisect.bisect_right(self.starts, value) - 1
        if k >= 0:
            o = self.objects[k]
            if value <= o.orig + o.size:
                return o.ours + (value - o.orig)
        return None

    def __call__(self, value: int) -> int:
        mapped = self.resolve(value)
        return value if mapped is None else mapped


def _expected(original: Binary, o: Placed, where: Where,
              relocs: list[int], rvas: dict[int, int],
              built_image_base: int) -> bytes:
    """Байты объекта, какими они обязаны лечь у нас: байты оригинала, где
    указатель (релокация оригинала) и RVA (каталоги импорта и отладки)
    переведены на место своей цели в собранном exe."""
    if o.kind == "bss":
        return bytes(o.size)
    out = bytearray(original.read(o.orig, o.size))
    k = bisect.bisect_left(relocs, o.orig)
    while k < len(relocs) and relocs[k] <= o.orig + o.size - 4:
        cell = relocs[k] - o.orig
        value = struct.unpack_from("<I", out, cell)[0]
        struct.pack_into("<I", out, cell, where(value))
        k += 1
    for cell, target in rvas.items():
        if o.orig <= cell <= o.orig + o.size - 4:
            mapped = where.resolve(target)
            if mapped is not None:
                struct.pack_into("<I", out, cell - o.orig,
                                 mapped - built_image_base)
    return bytes(out)


def _ours(built: Binary, va: int, size: int) -> bytes | None:
    """Байты собранного exe; хвост секции без байт в файле -- нули."""
    s = built.section_of(va)
    if s is None or va + size > s.end:
        return None
    head = max(0, min(size, s.raw_size - (va - s.va)))
    raw = built.read(va, head) if head else b""
    return raw + bytes(size - head)


def _runs(ours: bytes, theirs: bytes) -> list[list[int]]:
    runs: list[list[int]] = []
    for i in range(len(theirs)):
        if ours[i] == theirs[i]:
            continue
        if runs and i == runs[-1][1]:
            runs[-1][1] += 1
        else:
            runs.append([i, i + 1])
    return runs


def _compare_objects(built: Binary, original: Binary, objects: list[Placed],
                     where: Where, gone: list[tuple[int, int]],
                     limit: int | None) -> list[str]:
    errors: list[str] = []
    object_limit = 40 if limit is None else limit
    range_limit = 8 if limit is None else limit
    labels = {o.orig for o in objects}
    for a, n in gone:
        if a in labels:
            errors.append(f"0x{a:08X}: снят (removed.txt), а метка в exe "
                          "осталась")
    relocs = sorted(original.relocations())
    rvas = rva_cells(original)
    bad = 0
    for o in objects:
        section = built.section_of(o.ours)
        if section is None:
            errors.append(f"{o.kind}_{o.orig:08X}: 0x{o.ours:08x} вне секций")
            continue
        if section.writable != (o.kind != "rdata"):
            errors.append(f"{o.kind}_{o.orig:08X}: в секции {section.name}, "
                          f"{'доступной' if section.writable else 'закрытой'}"
                          " на запись")
        ours = _ours(built, o.ours, o.size)
        if ours is None:
            errors.append(f"{o.kind}_{o.orig:08X}: 0x{o.ours:08x}+0x{o.size:x}"
                          f" выходит за секцию {section.name}")
            continue
        theirs = _expected(original, o, where, relocs, rvas, built.image_base)
        if ours == theirs:
            continue
        bad += 1
        if object_limit and bad > object_limit:
            continue
        runs = _runs(ours, theirs)
        errors.append(f"{o.kind}_{o.orig:08X} (у нас 0x{o.ours:08x}): "
                      f"расходится в {len(runs)} местах")
        for a, b in runs[:range_limit or None]:
            errors.append(f"  0x{o.orig + a:08x}..0x{o.orig + b:08x}: наше "
                          f"{ours[a:b][:16].hex()} оригинал "
                          f"{theirs[a:b][:16].hex()}")
    if object_limit and bad > object_limit:
        errors.append(f"... и ещё {bad - object_limit} объектов")
    ordered = sorted(objects, key=lambda o: o.ours)
    for a, b in zip(ordered, ordered[1:]):
        if a.ours + a.size > b.ours:
            errors.append(f"{a.kind}_{a.orig:08X} (0x{a.ours:08x}+0x{a.size:x})"
                          f" налезает на {b.kind}_{b.orig:08X} (0x{b.ours:08x})")
    return errors


def _historical_layout(objects: list[Placed],
                       gone: list[tuple[int, int]]) -> list[str]:
    """Справка о старом порядке; прежние интервалы не являются контрактом."""
    observations = []
    shifted = sum(o.ours % 16 != o.orig % 16 for o in objects)
    if shifted:
        observations.append(f"Историческая фаза mod 16 изменилась "
                            f"у {shifted:,} меток.")
    gone_starts = [a for a, _ in gone]
    gone_sum = [0]
    for _a, n in gone:
        gone_sum.append(gone_sum[-1] + n)
    for section, kinds in SECTIONS_OF_ORIGINAL.items():
        row = [o for o in objects if o.kind in kinds]
        broken = []
        for x, y in zip(row, row[1:]):
            lost = (y.orig - x.orig) - (y.ours - x.ours)
            i = bisect.bisect_left(gone_starts, x.orig)
            j = bisect.bisect_left(gone_starts, y.orig)
            between = gone_sum[j] - gone_sum[i]
            if lost % 16 or not 0 <= lost <= between:
                broken.append((x, y, lost, between))
        if broken:
            x, y, lost, between = broken[0]
            how = (f"короче на {lost}" if lost >= 0
                   else f"длиннее на {-lost}")
            observations.append(
                f"Исторические интервалы {section} изменились в {len(broken):,} местах, "
                f"первое -- между {x.kind}_{x.orig:08X} и {y.kind}_{y.orig:08X}: "
                f"расстояние {how} байт, снято между ними {between}.")
    return observations


def _compare_labels(syms: dict[str, int], data: Path) -> list[str]:
    errors = []
    for _, name in datanames.labels(data):
        if name not in syms:
            errors.append(f"{name}: объявленная метка отсутствует в exe")
    for alias in dataruns.aliases(data):
        if alias.owner not in syms:
            errors.append(f"{alias.label}: владелец {alias.owner} отсутствует в exe")
        elif alias.label in syms and syms[alias.label] != syms[alias.owner] + alias.offset:
            errors.append(f"{alias.label}: неверное смещение от {alias.owner}, "
                          f"ожидается {alias.offset:#x}")
    return errors


def _compare_imports(original: Binary, table: Path = IMPORTS, *,
                     limit: int | None) -> list[str]:
    """Проверить идентичность каждого сохранённого исходного слота."""
    want = {}
    for entry in original.pe.DIRECTORY_ENTRY_IMPORT:
        for imp in entry.imports:
            name = (imp.name.decode() if imp.name is not None
                    else f"#{imp.ordinal}")
            want[imp.address] = (entry.dll.decode(), name)
    seen = set()
    errors = []
    for line in table.read_text().splitlines():
        if line.strip() and not line.startswith("#"):
            address, dll, name, _symbol = line.split()
            slot = int(address, 16)
            if slot in seen:
                errors.append(f"{table.name}: слот 0x{slot:08x} указан дважды")
            seen.add(slot)
            expected = want.get(slot)
            if expected is None:
                errors.append(f"{table.name}: у оригинала нет слота "
                              f"0x{slot:08x} ({dll}!{name})")
            elif expected != (dll, name):
                errors.append(f"{table.name}: 0x{slot:08x} {dll}!{name}, "
                              f"у оригинала {expected[0]}!{expected[1]}")
    if not seen:
        errors.append(f"{table.name}: не объявлен ни один слот")
    error_limit = 40 if limit is None else limit
    return errors[:error_limit or None]


def compare(built: Binary, original: Binary, syms: dict[str, int], data: Path,
            *, limit: int | None = None
            ) -> tuple[list[str], int, list[str]]:
    """Расхождения собранного exe с образом: объект за объектом по меткам,
    ресурсы, таблица импорта. Возвращает ошибки, число сверенных объектов
    и отдельные наблюдения об их историческом размещении."""
    names, errors = _code_targets(syms)
    gone = removed_objects()
    short = []
    data_extents = _coff_data_extents(built)
    objects = placed(syms, gone, data_extents=data_extents, short=short)
    if not objects:
        errors.append("в собранном exe нет ни одной метки данных оригинала")
    if not data_extents:
        errors.append("в собранном exe нет COFF-записей размеров подсекций данных")
    for o, end in short:
        first = o.orig + o.size
        # The historic sort retained up to 15 alignment bytes. Larger tails
        # or initialised bytes require their own subsection or a removal record.
        if (not o.size or end - first >= 16
                or (o.kind != "bss" and any(original.read(first, end - first)))):
            errors.append(f"{o.kind}_{o.orig:08X}: нет физического хранилища "
                          f"для 0x{first:08x}..0x{end:08x}")
    errors += _compare_labels(syms, data)
    errors += _compare_objects(built, original, objects, Where(objects, names),
                               gone, limit)
    errors += _compare_imports(original, limit=limit)
    return errors, len(objects), _historical_layout(objects, gone)

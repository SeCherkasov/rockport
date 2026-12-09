"""Отвязка от адресов: ведёт ли что-нибудь в своём exe на место образа оригинала.

Собственный PE находится выше окна оригинального образа (`0x00401000`..
`0x00A78FFF`); это окно больше не занято резервной секцией. Адрес кода в
exe -- имя `nfs_code_<десятичный адрес>`, адрес
данных -- имя `nfs_data_<десятичный адрес>` (src/core/original.h), и
ответ, не осталось ли где голого адреса, даёт собранный exe, а не
исходник. Адрес оригинала здесь -- то, на что у него есть свидетельство:
начало тела по базе, цель релокации оригинала, адрес, у которого в exe
есть имя кода, начало объекта его данных (метка `rdata_0089ABCD`). Число,
похожее на адрес кода (маска `0x800000`), -- не находка: у него нет ни
тела, ни релокации. Внутри данных оригинала (`0x00890000`..`0x00A37FFF`)
находка -- всякое значение, кроме чисел `NUMBERS` с обоснованием: граница
цикла «за концом» не имеет ни релокации, ни объекта, а GCC пишет её ещё и
на единицу меньше.

- **код**: инструкция нашего `.text`, чей операнд -- такой адрес: прямой
  `call`/`jmp`, непосредственное значение, ячейка;
- **данные оригинала**: слово копии (`original_data/`), где оригинал
  держал релокацию, всё ещё указывает в старое окно. Если у адреса есть имя
  кода или это адрес данных -- это находка: исходник данных не перевёл
  ячейку на имя. Адрес кода без имени -- ячейка мертва по построению (таблицы C++ EH и SEH подменённых
  родителей, `make codeptrs`), число печатается. Прочие слова копии
  сверяет `make datasrc`;
- **свои данные**: выровненное слово нашего `.rdata`/`.data` вне копии,
  равное такому адресу, -- находка, кроме двух случаев: объекты системных
  библиотек (по карте компоновщика) и байты строки -- слово внутри
  печатного участка не короче четырёх знаков. Указатель в образ
  оригинала такого участка дать не может: его старший байт ноль, и
  подряд печатных у него не больше трёх.
"""
from __future__ import annotations

import bisect
import collections
import re
import struct
import subprocess
from dataclasses import dataclass, field
from pathlib import Path

from . import datasrc

# Address range of the original image, excluding its headers.
RESERVE_START = 0x00401000
RESERVE_END = 0x00A79000
# Where the original's code ends and its data begins: a pointer of the copy
# still holding an address past it is never dead, it names a place of the
# copy itself.
DATA_START = 0x00890000
DATA_END = 0x00A38000

# Inside the original's data every value of our own is an address until
# shown otherwise: a one-past-the-end bound of a loop has no relocation and
# starts no object, and GCC writes `< END` as `<= END - 1` besides (17 such
# bounds, 30 September 2026). These are numbers, each read off the source.
NUMBERS = {
    0x00989680: "10 000 000: масштаб времени и граница десятичной записи",
    0x0098967F: "9 999 999: то же, `< 10000000` у GCC",
    0x00900000: "маска флагов kFlagIdentifyPending (net/ebaddrecord.cpp)",
    0x0099CB26: "ключ атрибута (attrib/accessors.cpp, Get_0099cb26)",
}


# Our own tables of small fields whose aligned words straddle two of them and
# fall inside the original's data by chance; by the symbol that holds them.
NUMBER_TABLES = {
    "kTimeLocaleFields": "записи по 6 байт: LCTYPE и смещение по 16 бит "
                         "(msvc/converttransitiondate.cpp)",
}


def _owners(exe: Path) -> tuple[list[int], list[str]]:
    """Символы exe по адресу, с деманглингом (`nm -C -n`)."""
    out = subprocess.run([NM, "-C", "-n", str(exe)], capture_output=True,
                         text=True, check=True).stdout
    addrs: list[int] = []
    names: list[str] = []
    for line in out.splitlines():
        # An undefined symbol has no address column: `U name`, and a
        # demangled name may hold spaces.
        if line.startswith(" "):
            continue
        parts = line.split(None, 2)
        if len(parts) == 3:
            addrs.append(int(parts[0], 16))
            names.append(parts[2])
    return addrs, names


def _number_table(owners: tuple[list[int], list[str]], cell: int) -> bool:
    k = bisect.bisect_right(owners[0], cell) - 1
    if k < 0:
        return False
    name = owners[1][k]
    return any(name == t or name.endswith("::" + t) for t in NUMBER_TABLES)


def suspect(value: int, known: set[int]) -> bool:
    """Адрес оригинала по свидетельству или любое значение внутри его
    данных, кроме чисел `NUMBERS`."""
    if value in known:
        return True
    return DATA_START <= value < DATA_END and value not in NUMBERS

OBJDUMP = "i686-w64-mingw32-objdump"
NM = "i686-w64-mingw32-nm"

_FUNC = re.compile(r"^[0-9a-f]+ <(.+)>:$")
_INSN = re.compile(r"^\s*([0-9a-f]+):\s+(.*)$")
_HEX = re.compile(r"0x([0-9a-f]{6,8})\b")
_BRANCH = re.compile(r"^(?:call|jmp|j[a-z]{1,3}|loop\w*)\s+([0-9a-f]+)\s*$")


def in_area(value: int) -> bool:
    return RESERVE_START <= value < RESERVE_END


def code_names(exe: Path) -> dict[int, int]:
    """Адрес оригинала -> адрес тела в exe по символам `nfs_code_N`."""
    return datasrc.code_labels(datasrc.symbols(exe))


def code_refs(exe: Path) -> dict[str, list[tuple[int, str]]]:
    """Функция -> [(адрес инструкции, текст)] для операндов в области."""
    proc = subprocess.Popen([OBJDUMP, "-d", "--no-show-raw-insn", "-C",
                             "-j", ".text", str(exe)],
                            stdout=subprocess.PIPE, text=True)
    refs: dict[str, list[tuple[int, str]]] = collections.defaultdict(list)
    func = "?"
    assert proc.stdout is not None
    for line in proc.stdout:
        m = _FUNC.match(line)
        if m:
            func = m.group(1)
            continue
        m = _INSN.match(line)
        if not m:
            continue
        text = m.group(2).split("#")[0].split("<")[0]
        values = [int(h, 16) for h in _HEX.findall(text)]
        # A direct branch prints its target bare: `call   7cd5e4 <...>`.
        b = _BRANCH.match(text)
        if b:
            values.append(int(b.group(1), 16))
        if any(in_area(v) for v in values):
            refs[func].append((int(m.group(1), 16), text.strip()))
    proc.wait()
    return refs


def own_words(pe, sections: tuple[str, ...]) -> list[tuple[int, int]]:
    """(адрес слова, значение) выровненных слов секций, указывающих в
    резерв."""
    out = []
    for s in pe.sections:
        if s.Name.rstrip(b"\0").decode() not in sections:
            continue
        raw = s.get_data()
        base = pe.OPTIONAL_HEADER.ImageBase + s.VirtualAddress
        for off in range(0, len(raw) - 3, 4):
            value = struct.unpack_from("<I", raw, off)[0]
            if in_area(value):
                out.append((base + off, value))
    return out


# The ASI module's own range tests (`lea -0x401000(%reg)`, `sub
# $0x401000`) name the start of the original's code as a bound, not as a
# function.
_BOUND = re.compile(r"-0x401000\(|\$0x401000,")
# A registration's key: NFS_BIND_CODE hands the original's address to the
# HookRegistration constructor as its first stack argument, from a static
# initialiser. It is the number the ASI module patches, not a pointer.
_KEY = re.compile(r"^movl\s+\$0x([0-9a-f]+),\(%esp\)$")
_STATIC = ("_GLOBAL__sub_I_", "__static_initialization")


_MAP_LINE = re.compile(r"^ \.(?:rdata|data|text)\S*\s+0x([0-9a-f]+)\s+"
                       r"0x([0-9a-f]+)\s+(\S.*)$")


def _foreign(map_path: Path) -> list[tuple[int, int]]:
    """Диапазоны системных библиотек по карте компоновщика: данные и
    `.text` (libdinput8 держит таблицы DIOBJECTDATAFORMAT в `.text`, и
    objdump разбирает их как код)."""
    out = []
    for line in map_path.read_text(errors="replace").splitlines():
        m = _MAP_LINE.match(line)
        if m and m.group(3).startswith("/usr/"):
            lo = int(m.group(1), 16)
            out.append((lo, lo + int(m.group(2), 16)))
    return out


def _in_text(pe, cell: int) -> bool:
    """Слово внутри печатного участка не короче четырёх знаков."""
    base = pe.OPTIONAL_HEADER.ImageBase
    raw = pe.get_data(cell - base - 8, 20)
    run = best = 0
    for b in raw:
        run = run + 1 if 0x20 <= b < 0x7f or b >= 0x80 else 0
        best = max(best, run)
    return best >= 4


@dataclass
class Report:
    code: list[tuple[str, int, str]] = field(default_factory=list)
    named_cells: list[tuple[int, int]] = field(default_factory=list)
    dead_cells: int = 0
    own_words: list[int] = field(default_factory=list)
    names: int = 0


def check(exe: Path, pe, original, starts: set[int],
          registered: set[int], map_path: Path) -> Report:
    """Сверка собранного exe (`pe` -- его pefile) против оригинала
    (`original` -- Binary), начал тел базы и адресов `NFS_BIND_CODE`."""
    rep = Report()
    names = code_names(exe)
    rep.names = len(names)
    objects = datasrc.placed(datasrc.symbols(exe))
    relocs = sorted(original.relocations())
    targets = {original.u32(c) for c in relocs}
    known = {v for v in targets if v is not None and in_area(v)}
    known |= {v for v in starts if in_area(v)}
    known |= {v for v in names if in_area(v)}
    known |= {o.orig for o in objects}
    skip = _foreign(map_path)
    for func, rows in code_refs(exe).items():
        for at, text in rows:
            if _BOUND.search(text) or any(lo <= at < hi for lo, hi in skip):
                continue
            k = _KEY.match(text)
            if (k and func.startswith(_STATIC)
                    and int(k.group(1), 16) in registered):
                continue
            values = [int(h, 16) for h in _HEX.findall(text)]
            b = _BRANCH.match(text)
            if b:
                values.append(int(b.group(1), 16))
            if any(suspect(v, known) for v in values):
                rep.code.append((func, at, text))
    copy = []
    for o in objects:
        if o.kind == "bss":
            continue
        copy.append((o.ours, o.ours + o.size))
        k = bisect.bisect_left(relocs, o.orig)
        while k < len(relocs) and relocs[k] <= o.orig + o.size - 4:
            cell = o.ours + relocs[k] - o.orig
            value = struct.unpack_from(
                "<I", pe.get_data(cell - pe.OPTIONAL_HEADER.ImageBase, 4))[0]
            if in_area(value):
                if value in names or value >= DATA_START:
                    rep.named_cells.append((cell, value))
                else:
                    rep.dead_cells += 1
            k += 1
    copy.sort()
    owners = _owners(exe)
    for cell, value in own_words(pe, (".rdata", ".data")):
        if not suspect(value, known) or any(lo <= cell < hi for lo, hi in skip):
            continue
        j = bisect.bisect_right(copy, (cell, 1 << 32)) - 1
        if j >= 0 and copy[j][0] <= cell < copy[j][1]:
            continue
        if not _in_text(pe, cell) and not _number_table(owners, cell):
            rep.own_words.append(cell)
    return rep

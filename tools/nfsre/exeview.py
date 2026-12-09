"""Свой exe глазами оригинала: копия для механических проверок.

Проверки сверяют наше тело с оригиналом по адресам: `ds:0x0091E00C`,
`mov eax,0x005FA780; call eax`. В модуле ASI адрес игры так и оставался
числом. В своём exe на его месте адрес нашей копии данных или нашего тела:
Прямые метки, `nfs_data_N` и `nfs_code_N` со смещением
разрешает компоновщик. Старый `nfs::original_data<N>` читается для
архивных сборок. Сверять такой листинг с
оригиналом нельзя — ни одно число не совпадёт.

Эта команда пишет копию exe, в которой каждое такое слово кода снова
говорит адресом оригинала. Какое слово адрес и какого адреса, решает не
вид числа и не догадка, а сам объектный файл: у слова стоит релокация
`dir32 nfs_code_N` или `dir32 nfs_data_N`, и N — ответ. Где слово легло в
exe, говорит карта компоновщика (`nfsmw_decomp.map`): входная секция
объекта и её адрес. Смещение сверх имени (`nfs_data_N + 4`, сложенное
компилятором) сохраняется: адрес оригинала -- N плюс разница между словом
и значением имени.

Одноимённые объекты библиотеки (`emptyslots.cpp.obj` бывает не один)
различаются сверкой: у верного кандидата каждое слово с релокацией на имя
отличается от значения имени не больше, чем на смещение внутри объекта.
Кандидата, которого сверка не выделила, копия не пишет.

Слова вне кода не трогаются: копия данных остаётся копией, и
`make datasrc` сверяет её сама. Имена `nfs_code_*`, `nfs_data_*`,
`nfs_pair:*` из копии сняты: objdump печатает голову тела одним из
символов адреса, и голова не должна становиться `nfs_code_N`.
"""

from __future__ import annotations

import re
import subprocess
from collections import defaultdict
from dataclasses import dataclass, field
from pathlib import Path

import pefile

from . import datasrc

ROOT = Path(__file__).resolve().parents[2]
BUILD = ROOT / "build" / "exe"
EXE = BUILD / "rockport.exe"
VIEW = BUILD / "rockport.view.exe"
MAP = BUILD / "nfsmw_decomp.map"
LIBRARY = "libnfsmw_decomp.a"
OBJDUMP = "i686-w64-mingw32-objdump"
OBJCOPY = "i686-w64-mingw32-objcopy"
NM = "i686-w64-mingw32-nm"

# Имена `nfs_code_N`, `nfs_data_N` и `nfs::data_address<N>` содержат
# десятичный адрес. Прямые метки (например, `rdata_0089ABCD`) и метки
# групп содержат шестнадцатеричный адрес. `nfs::original_data<N>`
# распознаётся только при чтении архивной сборки.
_NAME = re.compile(r"^(?:(?:nfs_code_|nfs_data_|__ZN3nfs13original_dataILj|"
                   r"__ZN3nfs12data_addressILj)"
                   r"(\d+)(?:EEE)?|(?:rdata|data|bss|group)_([0-9A-F]{8}))$")


def _original(sym: str) -> int:
    """Адрес оригинала, который называет имя `sym` (оно подходит к _NAME)."""
    m = _NAME.match(sym)
    return int(m.group(1)) if m.group(1) else int(m.group(2), 16)
# Сдвиг сверх значения имени, который ещё считается смещением в объекте.
_SLACK = 0x10000


@dataclass
class Section:
    name: str
    size: int
    relocs: list[tuple[int, str]] = field(default_factory=list)
    # Прямые переходы и вызовы (`DISP32`): цель -- тело по имени. В копию
    # идёт адрес оригинала, если у тела он есть (псевдоним nfs_code_N).
    calls: list[tuple[int, str]] = field(default_factory=list)


@dataclass
class Member:
    name: str
    sections: list[Section] = field(default_factory=list)


def _members(path: Path) -> list[Member]:
    """Объекты архива (или один объект) с секциями и релокациями на имена
    адресов оригинала, в порядке архива."""
    heads = subprocess.run([OBJDUMP, "-h", str(path)], check=True,
                           capture_output=True, text=True).stdout
    relocs = subprocess.run([OBJDUMP, "-r", str(path)], check=True,
                            capture_output=True, text=True).stdout
    out: list[Member] = []
    for line in heads.splitlines():
        if line.endswith("file format pe-i386"):
            out.append(Member(line.split(":")[0]))
            continue
        parts = line.split()
        if out and len(parts) >= 7 and parts[0].isdigit():
            out[-1].sections.append(Section(parts[1], int(parts[2], 16)))
    k = -1
    sec: Section | None = None
    taken: set[int] = set()
    for line in relocs.splitlines():
        if line.endswith("file format pe-i386"):
            k += 1
            sec = None
            taken = set()
            continue
        if line.startswith("RELOCATION RECORDS FOR ["):
            name = line[len("RELOCATION RECORDS FOR ["):-2]
            # Секция с таким именем в объекте бывает не одна (комдаты):
            # записи идут в порядке секций, берётся первая ещё не взятая.
            sec = None
            for i, s in enumerate(out[k].sections):
                if s.name == name and i not in taken:
                    sec = s
                    taken.add(i)
                    break
            continue
        parts = line.split()
        if sec is not None and len(parts) == 3 and parts[1] == "dir32" \
                and _NAME.match(parts[2]):
            sec.relocs.append((int(parts[0], 16), parts[2]))
        elif sec is not None and len(parts) == 3 and parts[1] == "DISP32":
            sec.calls.append((int(parts[0], 16), parts[2]))
    return out


# Строка карты: адрес, размер и файл входной секции -- на строке с её
# именем или на следующей, если имя длинное.
_PLACED = re.compile(r"^\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S.*)$")


def _placements(text: str) -> list[tuple[str, int, int, str]]:
    """(секция, адрес, размер, файл) входных секций кода из карты."""
    body = text[text.index("Linker script and memory map"):]
    out = []
    name = None
    for line in body.splitlines():
        if line.startswith(" .text"):
            parts = line.split()
            name = parts[0]
            if len(parts) >= 4 and parts[1].startswith("0x"):
                out.append((name, int(parts[1], 16), int(parts[2], 16),
                            " ".join(parts[3:])))
                name = None
            continue
        if name is not None:
            m = _PLACED.match(line)
            if m:
                out.append((name, int(m.group(1), 16), int(m.group(2), 16),
                            m.group(3)))
            name = None
    return out


def _values(exe: Path) -> dict[str, int]:
    out = {}
    for line in subprocess.run([NM, str(exe)], check=True, capture_output=True,
                               text=True).stdout.splitlines():
        parts = line.split()
        if len(parts) == 3 and _NAME.match(parts[2]):
            out[parts[2]] = int(parts[0], 16)
    return out


class Image:
    def __init__(self, exe: Path):
        self.pe = pefile.PE(str(exe), fast_load=True)
        self.raw = bytearray(exe.read_bytes())
        self.base = self.pe.OPTIONAL_HEADER.ImageBase

    def offset(self, va: int) -> int:
        return self.pe.get_offset_from_rva(va - self.base)

    def word(self, va: int) -> int:
        o = self.offset(va)
        return int.from_bytes(self.raw[o:o + 4], "little")

    def put(self, va: int, value: int) -> None:
        o = self.offset(va)
        self.raw[o:o + 4] = (value & 0xFFFFFFFF).to_bytes(4, "little")


# Прогон копии данных длиннее допуска: смещение в нём -- до конца
# образа оригинала от начала прогона.
_RUN = "__ZN3nfs13original_data"
_IMAGE_END = 0x00A38000


def _code_names(exe: Path) -> tuple[dict[str, int], dict[str, int]]:
    """Имя кода -> адрес в exe и имя кода -> адрес оригинала N, если у его
    адреса есть псевдоним nfs_code_N (тело по NFS_BIND_CODE, вход NFS_ASM_ENTRY)."""
    where: dict[str, int] = {}
    code_at: dict[int, int] = {}
    for line in subprocess.run([NM, str(exe)], check=True, capture_output=True,
                               text=True).stdout.splitlines():
        parts = line.split()
        if len(parts) != 3 or parts[1] not in "tT":
            continue
        va = int(parts[0], 16)
        where[parts[2]] = va
    for address, va in datasrc.code_labels(where).items():
        code_at.setdefault(va, address)
    original = {n: code_at[va] for n, va in where.items() if va in code_at}
    return where, original


def _fits(img: Image, addr: int, sec: Section, values: dict[str, int],
          slack: int, where: dict[str, int],
          original: dict[str, int]) -> bool:
    for off, sym in sec.relocs:
        if sym not in values:
            return False
        delta = (img.word(addr + off) - values[sym]) & 0xFFFFFFFF
        room = slack
        if slack > 1 and sym.startswith(_RUN):
            room = max(slack, _IMAGE_END - _original(sym))
        if room <= delta <= 0xFFFFFFFF - slack:
            return False
    # Прямой переход на тело по имени обязан вести в это тело: так
    # различаются секции, одинаковые по словам (одноимённые объектники).
    for off, sym in sec.calls:
        if sym in original and \
                (addr + off + 4 + img.word(addr + off)) & 0xFFFFFFFF != where[sym]:
            return False
    return True


def _key(sec: Section, original: dict[str, int]) -> tuple:
    """Чем секция отличается для перевода: слова на имена оригинала и
    прямые переходы на тела с адресом оригинала."""
    return (tuple(sec.relocs),
            tuple((o, s) for o, s in sec.calls if s in original))


@dataclass
class Report:
    words: int = 0
    calls: int = 0
    sections: int = 0
    unresolved: list[str] = field(default_factory=list)


def _source(owner: str, build_dir: Path) -> tuple[Path, str | None] | None:
    m = re.match(rf"^(?:.*/)?{re.escape(LIBRARY)}\((.+)\)$", owner)
    if m:
        return build_dir / LIBRARY, m.group(1)
    path = Path(owner) if Path(owner).is_absolute() else build_dir / owner
    if path.suffix != ".obj" or not path.exists():
        return None             # CRT и библиотеки mingw: имён оригинала нет
    return path, None


def build(exe: Path, out: Path, mapfile: Path) -> Report:
    img = Image(exe)
    values = _values(exe)
    where, original = _code_names(exe)
    rep = Report()
    cache: dict[Path, list[Member]] = {}
    used: dict[Path, set[tuple[int, int]]] = defaultdict(set)
    pending = []
    for secname, addr, size, owner in _placements(mapfile.read_text()):
        src = _source(owner, exe.parent) if size else None
        if src is None:
            continue
        path, member = src
        if path not in cache:
            cache[path] = _members(path)
        pending.append((secname, addr, size, owner, path, member))
    # Спорное место откладывается: кандидата, которого займёт другое место,
    # следующий проход уже не видит. Проходы -- пока выделяется хоть одно.
    while pending:
        left = []
        for secname, addr, size, owner, path, member in pending:
            cands = [(i, j, sec)
                     for i, mem in enumerate(cache[path])
                     if member is None or mem.name == member
                     for j, sec in enumerate(mem.sections)
                     if sec.name == secname and sec.size == size
                     and (i, j) not in used[path]]
            if not cands:
                continue
            # Сперва слово в слово (у `movl $nfs_data_N` сложения нет), и
            # только если так не выделился никто -- со смещением в объекте.
            fit = [c for c in cands
                   if _fits(img, addr, c[2], values, 1, where, original)]
            if len({_key(c[2], original) for c in fit}) != 1:
                fit = [c for c in cands
                       if _fits(img, addr, c[2], values, _SLACK, where,
                                original)]
            # Кандидаты, одинаковые по релокациям на имена, переводятся
            # одинаково: какой из них лёг сюда, неважно.
            if len({_key(c[2], original) for c in fit}) != 1:
                if any(_key(c[2], original) != ((), ()) for c in cands):
                    left.append((secname, addr, size, owner, path, member))
                continue
            i, j, sec = fit[0]
            used[path].add((i, j))
            if not sec.relocs and not sec.calls:
                continue
            rep.sections += 1
            for off, sym in sec.relocs:
                n = _original(sym)
                img.put(addr + off, n + img.word(addr + off) - values[sym])
                rep.words += 1
            for off, sym in sec.calls:
                n = original.get(sym)
                if n is None:
                    continue
                at = addr + off
                target = (at + 4 + img.word(at)) & 0xFFFFFFFF
                if target != where[sym]:
                    continue        # со сложением: не вызов тела
                img.put(at, n - (at + 4))
                rep.calls += 1
        if len(left) == len(pending):
            rep.unresolved = [f"{o} {s} 0x{a:08x}"
                              for s, a, _, o, _, _ in left]
            break
        pending = left
    if rep.unresolved:
        return rep
    tmp = out.with_suffix(".tmp")
    tmp.write_bytes(img.raw)
    strip = out.with_suffix(".strip")
    # Точный список, без --wildcard: с ним objcopy сверяет каждое имя
    # файла как шаблон с каждым символом, и на 40 тысячах имён не
    # кончается и за десять минут.
    strip.write_text("".join(f"{n}\n" for n in _heads(exe) + _named(exe)))
    subprocess.run([OBJCOPY, f"--strip-symbols={strip}",
                    str(tmp), str(out)], check=True)
    tmp.unlink()
    strip.unlink()
    return rep


_STRIPPED = ("nfs_data_", "nfs_pair:", "__ZN3nfs13original_data",
             "__ZN3nfs12data_address")


def _named(exe: Path) -> list[str]:
    """Имена адресов данных оригинала, пары `nfs_pair:` и прогоны."""
    out = set()
    for line in subprocess.run([NM, str(exe)], check=True, capture_output=True,
                               text=True).stdout.splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[2].startswith(_STRIPPED):
            out.add(parts[2])
    return sorted(out)


def _heads(exe: Path) -> list[str]:
    """Имена `nfs_code_N`, стоящие на адресе, у которого есть и своё имя
    тела. Вход посреди голого тела (`NFS_ASM_ENTRY`: фильтр и обработчик
    SEH, вход таблицы x87) другого имени не имеет и остаётся: иначе objdump
    склеил бы его с телом-хозяином, и проверки прочли бы `ret` фильтра как
    `ret` тела."""
    by_value: dict[int, list[str]] = defaultdict(list)
    for line in subprocess.run([NM, str(exe)], check=True, capture_output=True,
                               text=True).stdout.splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[1] in "tT":
            by_value[int(parts[0], 16)].append(parts[2])
    out = []
    for names in by_value.values():
        codes = [n for n in names if n.startswith("nfs_code_")]
        others = [n for n in names if not n.startswith(("nfs_code_",
                                                        "nfs_pair:"))]
        if others:
            out.extend(codes)
    return sorted(out)


def main(exe: Path = EXE, out: Path = VIEW, mapfile: Path = MAP) -> int:
    rep = build(exe, out, mapfile)
    print(f"секций кода с именами оригинала: {rep.sections}, "
          f"слов переведено в адреса оригинала: {rep.words}, "
          f"прямых переходов на тела оригинала: {rep.calls}")
    if rep.unresolved:
        print(f"ОШИБКА: объект не выделен сверкой ({len(rep.unresolved)}), "
              f"копия не записана:")
        for line in rep.unresolved:
            print(f"  {line}")
        return 1
    print(f"копия: {out}")
    return 0

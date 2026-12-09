"""Имена по хешам, найденным где угодно в образе, а не только у Attrib.

`names` спрашивает узко: какие ключи лежат на стеке перед четырьмя точками
входа Attrib. Таких ключей 390, и это лишь часть хешей игры. Хеш имени
события лежит в таблице `.rdata` и в код не попадает вовсе; хеш имени класса
атрибутов приходит и как `push`, и как `mov`, и как слово в `.data`.

Здесь спрашивается шире: всякое место, где может стоять хеш, — `push imm32`,
`mov r32, imm32`, `cmp r32, imm32` в `.text` и выровненное слово в `.rdata` и
`.data`, — против словаря из тех же файлов, что и у `names`. Значения внутри
образа отбрасываются: это адреса, а не хеши.

Цена ответа считается, а не предполагается. Мест-кандидатов около 3.8*10^4,
различных хешей словаря около 1.8*10^5, пространство 2^32; ожидаемое число
случайных совпадений — полторы штуки на весь прогон, и они видны глазом
(`l~to`, `P4H4P4`). Поэтому имя, вышедшее отсюда, — свидетельство, а не
догадка; но свидетельство одиночное, и каждое несущее утверждение всё равно
проверяется по дизассемблеру.

Самая крупная находка так и получена: 161 слово подряд по 0x008A5418 — это
таблица идентификаторов событий, и словарь раскрыл её целиком, без единого
пропуска.
"""

from __future__ import annotations

import re
import struct
from pathlib import Path

from .hash import hash_string
from .names import candidates, clone_pool, reference_pool, sources

DEFAULT_PATH = Path(__file__).resolve().parents[2] / "data" / "hash_names.txt"

# Имя, вышедшее из словаря, обязано быть похожим на имя. Случайное совпадение
# ловится именно здесь: у него в тексте кавычки, тильды и знаки препинания.
_NAMELIKE = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*(?:::[A-Za-z_][A-Za-z0-9_]*)*$")


def sites(exe: Path) -> dict[int, list[tuple[str, int]]]:
    """Места, где может стоять хеш: значение -> [(вид, адрес)]."""
    import pefile

    data = Path(exe).read_bytes()
    pe = pefile.PE(str(exe), fast_load=True)
    base = pe.OPTIONAL_HEADER.ImageBase
    limit = base + pe.OPTIONAL_HEADER.SizeOfImage

    found: dict[int, list[tuple[str, int]]] = {}

    def note(value: int, kind: str, va: int) -> None:
        # Слово внутри образа — это адрес, а не хеш.
        if value <= 0xFFFF or base <= value < limit:
            return
        found.setdefault(value, []).append((kind, va))

    for section in pe.sections:
        name = section.Name.rstrip(b"\0").decode("latin-1")
        raw = data[section.PointerToRawData:
                   section.PointerToRawData + section.SizeOfRawData]
        va = section.VirtualAddress + base
        if name == ".text":
            for pattern, kind in ((rb"\x68(....)", "push"),
                                  (rb"[\xb8-\xbf](....)", "mov"),
                                  (rb"\x81[\xf8-\xff](....)", "cmp")):
                for match in re.finditer(pattern, raw, re.S):
                    note(struct.unpack("<I", match.group(1))[0],
                         kind, va + match.start())
        elif name in (".rdata", ".data"):
            for off in range(0, len(raw) - 3, 4):
                note(struct.unpack_from("<I", raw, off)[0], name, va + off)
    return found


def dictionary(exe: Path) -> dict[int, str]:
    """Хеш -> имя по словарю игровых файлов и чужого дерева."""
    pool: set[str] = set()
    for path in sources(exe):
        pool |= candidates(path.read_bytes())
    pool |= reference_pool()
    # Словари самого клона референса: 13 216 ключей Attrib, чьи хеши сходятся
    # с нашим lookup2 один в один, и 37 591 написание из его дампа строк.
    pool |= clone_pool()

    out: dict[int, str] = {}
    for text in pool:
        if not text:
            continue
        for form in (text, text.lower(), text.upper()):
            if not _NAMELIKE.match(form):
                continue
            out.setdefault(hash_string(form), form)
    return out


def resolve(exe: Path) -> tuple[dict[int, tuple[str, dict[str, int]]], int, int]:
    """Раскрытые хеши, число мест-кандидатов и размер словаря."""
    where = sites(exe)
    book = dictionary(exe)
    named: dict[int, tuple[str, dict[str, int]]] = {}
    for value, places in where.items():
        name = book.get(value)
        if name is None:
            continue
        kinds: dict[str, int] = {}
        for kind, _va in places:
            kinds[kind] = kinds.get(kind, 0) + 1
        named[value] = (name, kinds)
    return named, len(where), len(book)


def save(named, total_sites: int, book_size: int,
         path: str | Path = DEFAULT_PATH) -> None:
    path = Path(path)
    expected = total_sites * book_size / 2 ** 32
    head = [
        "# Имена, восстановленные по хешам, найденным в образе.",
        "# Формат: ХЕШ  имя        (Jenkins lookup2, затравка 0xABCDEF00)",
        "#",
        f"# Мест-кандидатов {total_sites}, различных хешей в словаре {book_size}.",
        f"# Ожидаемое число случайных совпадений: {expected:.1f}.",
        f"# Раскрыто {len(named)}.",
        "#",
        "# Пересобрать: python3 -m nfsre hashes",
        "",
    ]
    body = []
    for value, (name, kinds) in sorted(named.items(), key=lambda kv: kv[1][0].lower()):
        where = " ".join(f"{k}:{n}" for k, n in sorted(kinds.items()))
        body.append(f"{value:08X}  {name:<40} # {where}")
    path.write_text("\n".join(head + body) + "\n")

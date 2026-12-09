"""PE loading and address translation.

speed.exe carries no relocation directory (the table itself is still in the
file, see `Binary.relocations`), so the loader never moves it, VA == ImageBase
+ RVA always holds, and addresses from the disassembler are stable names.
"""

from __future__ import annotations

import hashlib
import struct
from dataclasses import dataclass
from pathlib import Path

import pefile

# IMAGE_REL_BASED_HIGHLOW; type 0 only pads a block to four bytes.
_HIGHLOW = 3

# The only supported build: the retail PC release 1.3 from 2005-12-01.
# Any other file shifts every address and silently corrupts the whole database.
KNOWN_BUILDS = {
    "80774c2e5d619b4f120b48d4462896fd504c263399d203a238769cffde1d253c": "speed.exe v1.3 (retail PC, 2005-12-01)",
}


@dataclass(frozen=True)
class Section:
    name: str
    va: int          # start virtual address (ImageBase already applied)
    vsize: int       # size in memory
    raw_off: int     # offset in the file
    raw_size: int
    executable: bool
    writable: bool

    @property
    def end(self) -> int:
        return self.va + self.vsize

    def contains(self, va: int) -> bool:
        return self.va <= va < self.end


class Binary:
    """The original speed.exe, addressable by virtual address."""

    def __init__(self, path: str | Path, *, require_known_build: bool = True):
        self.path = Path(path)
        self.data = self.path.read_bytes()
        self.sha256 = hashlib.sha256(self.data).hexdigest()
        self.build = KNOWN_BUILDS.get(self.sha256)
        if require_known_build and self.build is None:
            raise ValueError(
                f"Неизвестная сборка {self.path.name} (sha256={self.sha256}).\n"
                "Все адреса в data/symbols.txt привязаны к розничной версии 1.3.\n"
                "Другой билд использовать нельзя — карта символов к нему не подходит."
            )

        pe = pefile.PE(data=self.data, fast_load=True)
        pe.parse_data_directories(
            directories=[
                pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_IMPORT"],
                pefile.DIRECTORY_ENTRY["IMAGE_DIRECTORY_ENTRY_DEBUG"],
            ]
        )
        self.pe = pe
        self._relocations: list[int] | None = None
        self.image_base = pe.OPTIONAL_HEADER.ImageBase
        self.entry_point = self.image_base + pe.OPTIONAL_HEADER.AddressOfEntryPoint

        self.sections: list[Section] = []
        for s in pe.sections:
            name = s.Name.decode("ascii", "replace").rstrip("\0").strip() or "<unnamed>"
            ch = s.Characteristics
            self.sections.append(
                Section(
                    name=name,
                    va=self.image_base + s.VirtualAddress,
                    vsize=s.Misc_VirtualSize,
                    raw_off=s.PointerToRawData,
                    raw_size=s.SizeOfRawData,
                    executable=bool(ch & 0x20000000),
                    writable=bool(ch & 0x80000000),
                )
            )

    # --- addressing ------------------------------------------------------

    def section_of(self, va: int) -> Section | None:
        for s in self.sections:
            if s.contains(va):
                return s
        return None

    def is_code(self, va: int) -> bool:
        s = self.section_of(va)
        return s is not None and s.executable

    def is_valid(self, va: int) -> bool:
        return self.section_of(va) is not None

    def offset_of(self, va: int) -> int | None:
        """VA -> file offset, or None if the address is in the uninitialized tail."""
        s = self.section_of(va)
        if s is None:
            return None
        delta = va - s.va
        if delta >= s.raw_size:
            return None
        return s.raw_off + delta

    def read(self, va: int, size: int) -> bytes | None:
        off = self.offset_of(va)
        if off is None or off + size > len(self.data):
            return None
        return self.data[off:off + size]

    def u32(self, va: int) -> int | None:
        b = self.read(va, 4)
        return None if b is None else int.from_bytes(b, "little")

    # --- relocations -----------------------------------------------------

    def relocations(self) -> list[int]:
        """Места абсолютных адресов образа по безымянной `.reloc`.

        Каталог релокаций в заголовке снят, и загрузчик таблицы не видит,
        но безымянная секция по `0x00A38000` -- полная `.reloc`. Слово
        без релокации -- не указатель, какое бы число в нём ни лежало.

        Секция узнаётся устройством, а не именем: блок начинается
        страницей внутри образа, размер чётный и не меньше восьми, записи
        только типов 0 и 3, за последним блоком -- нули. Иначе -- отказ:
        пустой ответ значил бы «указателей в данных нет».
        """
        if self._relocations is not None:
            return self._relocations
        lo = min(s.va for s in self.sections)
        hi = max(s.end for s in self.sections)
        for s in self.sections:
            if s.name != "<unnamed>":
                continue
            raw = self.data[s.raw_off:s.raw_off + s.raw_size]
            sites: list[int] = []
            pos = 0
            good = True
            while good and pos + 8 <= len(raw):
                page, size = struct.unpack_from("<II", raw, pos)
                if size == 0:
                    good = not any(raw[pos:])
                    break
                if (size < 8 or size % 2 or pos + size > len(raw)
                        or not lo <= self.image_base + page < hi):
                    good = False
                    break
                for k in range((size - 8) // 2):
                    entry = struct.unpack_from("<H", raw, pos + 8 + 2 * k)[0]
                    if entry >> 12 == _HIGHLOW:
                        sites.append(self.image_base + page + (entry & 0xFFF))
                    elif entry >> 12:
                        good = False
                pos += size
            if good and sites:
                self._relocations = sorted(sites)
                return self._relocations
        raise SystemExit("таблица релокаций не найдена: безымянной секции "
                         "нет либо она устроена не как .reloc")

    # --- imports ---------------------------------------------------------

    def imports(self) -> list[tuple[int, str, str]]:
        """[(IAT slot address, DLL name, function name)]"""
        out = []
        for entry in getattr(self.pe, "DIRECTORY_ENTRY_IMPORT", []):
            dll = entry.dll.decode("ascii", "replace")
            for imp in entry.imports:
                name = imp.name.decode("ascii", "replace") if imp.name else f"#{imp.ordinal}"
                out.append((imp.address, dll, name))
        return out

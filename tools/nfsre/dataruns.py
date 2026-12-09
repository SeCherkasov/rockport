"""Локальные связи меток копии и чтение ссылок из архива COFF."""
from __future__ import annotations

import re
import struct
from dataclasses import dataclass
from pathlib import Path

from . import datanames


@dataclass(frozen=True)
class DataAlias:
    label: str
    owner: str
    offset: int


_COPY = re.compile(r"^\s*NFS_COPY_(?:RDATA|DATA|BSS)\((0x[0-9A-Fa-f]+)\)", re.M)
_NAME = re.compile(r"\bNFS_COPY_NAME\((\w+)\)")
_ALIAS = re.compile(r"^\s*NFS_COPY_ALIAS\(\s*((?:rdata|data|bss)_([0-9A-F]{8}))"
                    r"\s*,\s*(\w+)\s*,\s*([^;]+?)\s*\)\s*;", re.M)


def aliases(data: Path) -> list[DataAlias]:
    """Метки внутри явно объявленного C++ объекта, а не соседние секции."""
    out = []
    gone = datanames.removed(data)
    paths = data.glob("**/original_data/**/*.cpp")
    for path in sorted(paths):
        source = path.read_text()
        owners = {}
        declarations = list(_COPY.finditer(source))
        for i, copy in enumerate(declarations):
            end = declarations[i + 1].start() if i + 1 < len(declarations) else len(source)
            name = _NAME.search(source, copy.end(), end)
            if name is not None:
                owners[name.group(1)] = int(copy.group(1), 16)
        local_aliases = []
        for match in _ALIAS.finditer(source):
            label, address, owner, raw_offset = match.groups()
            try:
                offset = int(raw_offset, 0)
            except ValueError:
                raise ValueError(f"{path}: для {label} требуется числовое "
                                 f"смещение, получено {raw_offset!r}") from None
            local_aliases.append((label, int(address, 16), owner, offset))
        for label, address, owner, offset in local_aliases:
            owners.setdefault(label, address)
            # Some C++ owners inherit their assembler spelling from a header.
            if offset == 0:
                owners.setdefault(owner, address)
        for label, address, owner, offset in local_aliases:
            if owner not in owners:
                raise ValueError(f"{path}: не найден объект {owner} для {label}")
            start = owners[owner]
            removed = address - start - offset
            available = sum(n for a, n in gone if start <= a and a + n <= address)
            if offset < 0 or not 0 <= removed <= available:
                raise ValueError(f"{path}: {label} имеет смещение {offset:#x}, "
                                 f"у оригинала {address - start:#x} от {owner}, "
                                 f"снято между ними {available} байт")
            out.append(DataAlias(label, owner, offset))
    return out


def layout_assertions(data: Path) -> list[str]:
    """Проверить смещение alias внутри его владельца на PE и ELF."""
    rows = aliases(data)
    anchors = {alias.owner: alias.label for alias in rows if alias.offset == 0}
    checks = []
    for alias in rows:
        base = alias.owner
        if anchor := anchors.get(base):
            # GNU ld cannot address local COFF/ELF symbols in a script.
            # The zero-offset public alias is also the beginning of that
            # object. datasrc checks it against the local symbol itself.
            base = f"(DEFINED({base}) ? {base} : {anchor})"
        checks.append(
            f'ASSERT({alias.label} == {base} + 0x{alias.offset:x}, '
            f'"dataruns: {alias.label} has the wrong offset in {alias.owner}");')
    return checks


_RUN_SYMBOL = re.compile(r"^__ZN3nfs13original_dataILj(\d+)EEE$")
_LABEL_SYMBOL = re.compile(r"^(?:rdata|data|bss)_([0-9A-F]{8})$")
_DIR32 = 6          # IMAGE_REL_I386_DIR32


def _members(blob: bytes):
    """Объектные файлы архива `ar` (GNU): байты каждого члена."""
    assert blob[:8] == b"!<arch>\n", "не архив ar"
    pos = 8
    while pos + 60 <= len(blob):
        head = blob[pos:pos + 60]
        size = int(head[48:58].decode().strip())
        name = head[:16].decode().strip()
        body = blob[pos + 60:pos + 60 + size]
        if name not in ("/", "//", "/SYM64/"):
            yield body
        pos += 60 + size + (size & 1)


def _object_refs(obj: bytes) -> set[int]:
    machine, nsec, _t, symptr, nsym, opt, _f = struct.unpack_from(
        "<HHIIIHH", obj, 0)
    if machine != 0x14C:
        return set()
    strings = symptr + nsym * 18
    names: dict[int, str] = {}
    k = 0
    while k < nsym:
        raw = obj[symptr + k * 18:symptr + k * 18 + 18]
        if raw[:4] == b"\0\0\0\0":
            off = struct.unpack_from("<I", raw, 4)[0]
            end = obj.index(b"\0", strings + off)
            name = obj[strings + off:end].decode()
        else:
            name = raw[:8].rstrip(b"\0").decode()
        names[k] = name
        k += 1 + raw[17]
    out: set[int] = set()
    for i in range(nsec):
        sec = 20 + opt + i * 40
        (sname, _vs, _va, _rawsize, rawptr, relptr, _l, nrel, _nl,
         _ch) = struct.unpack_from("<8sIIIIIIHHI", obj, sec)
        if sname.startswith(b"/"):
            off = int(sname[1:].rstrip(b"\0"))
            sname = obj[strings + off:obj.index(b"\0", strings + off)]
        # The copy's own pointers to its objects are not uses by the code.
        in_copy = sname.startswith((b".ordata$", b".odata$", b".obss$"))
        for j in range(nrel):
            va, symidx, kind = struct.unpack_from("<IIH", obj,
                                                  relptr + j * 10)
            name = names.get(symidx, "")
            m = _RUN_SYMBOL.match(name)
            base = int(m.group(1)) if m else None
            # Direct labels encode the address in hexadecimal.
            lm = _LABEL_SYMBOL.match(name)
            if lm and not in_copy:
                base = int(lm.group(1), 16)
            if base is not None and kind == _DIR32:
                addend = struct.unpack_from("<I", obj, rawptr + va)[0]
                out.add((base + addend) & 0xFFFFFFFF)
    return out


def referenced(archive: Path) -> set[int]:
    """Адреса прямых меток и архивных прогонов во всех секциях COFF."""
    out: set[int] = set()
    for obj in _members(archive.read_bytes()):
        out |= _object_refs(obj)
    return out

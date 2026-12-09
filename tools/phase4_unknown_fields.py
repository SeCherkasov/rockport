"""Export every undetermined field declaration in the copied data layout.

An address in this ledger names the first instance described by a struct.
Record-array element types can be instantiated more than once, so these
addresses are witnesses for a declaration, not an enumeration of all bytes.
"""

from __future__ import annotations

import argparse
from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[1]
STRUCT = re.compile(
    r"^(?:struct|union) __attribute__\(\(packed\)\) "
    r"((?:Bss|Data|Rdata|Group)_([0-9A-F]{8})(?:_([A-Za-z0-9_]+))?) \{$"
)
FIELD = re.compile(
    r"^\s*(uint(?:8|16|32|64)_t) (unk_([0-9A-F]+))(?:\[(0x[0-9A-Fa-f]+|\d+)\])?;$"
)
WIDTH = {"uint8_t": 1, "uint16_t": 2, "uint32_t": 4, "uint64_t": 8}
# Проверка смещения неизвестного поля не является новой декларацией.
UNKNOWN_OFFSET_ASSERT = re.compile(
    r"^static_assert\(offsetof\([A-Za-z_][A-Za-z0-9_]*, unk_[0-9A-F]+\)"
    r" == (?:0x[0-9A-Fa-f]+|[0-9]+)\);$"
)
PACKED_RECORD = re.compile(
    r"^(?:struct|union) __attribute__\(\(packed\)\) (\w+) \{$"
)


def generic_placements(text: str):
    """Bind generic record declarations to their first verified placement.

    Reuse the copy reader's packed/anonymous-union layout. Every actual path
    must have asserted sizes and member offsets, and terminate at a physical
    extern/address binding. Multiple verified instances remain one declaration.
    """
    from nfsre import srcview

    records = list(srcview._STRUCT.finditer(text))
    generic = [m[2] for m in records
               if not STRUCT.fullmatch(m[0].splitlines()[0])
               and any(FIELD.fullmatch(line) for line in m[3].splitlines())]
    if not generic:
        return {}
    names = [m[2] for m in records]
    if len(names) != len(set(names)):
        raise ValueError("Ambiguous nested placement: duplicate packed type")
    layout = srcview._Copy.__new__(srcview._Copy)
    layout.fields, layout.unions, layout.arrays = {}, set(), {}
    layout.objects, layout.address = {}, {}
    parents = {}
    for m in records:
        layout._fields(m[2], m[3], m[1] == "union")
        for line in m[3].splitlines():
            field = srcview._FIELD.fullmatch(line.split("//", 1)[0].rstrip())
            if field:
                if (m[2], field[2]) in parents.get(field[1], []):
                    raise ValueError(f"Ambiguous nested placement: {m[2]}.{field[2]}")
                parents.setdefault(field[1], []).append((m[2], field[2]))
    for m in srcview._USING.finditer(text):
        count = srcview._extent(m[3])
        if m[1] in layout.arrays or count <= 0:
            raise ValueError(f"Ambiguous nested placement: array alias {m[1]}")
        layout.arrays[m[1]] = (m[2], count)
        parents.setdefault(m[2], []).append((m[1], None))
    for m in srcview._ADDRESS.finditer(text):
        if m[1] in layout.address and layout.address[m[1]] != int(m[2], 16):
            raise ValueError(f"Ambiguous nested placement: address {m[1]}")
        layout.address[m[1]] = int(m[2], 16)
    for m in srcview._EXTERN.finditer(text):
        binding = (m[1], srcview._extent(m[3]))
        if m[2] in layout.objects and layout.objects[m[2]] != binding:
            raise ValueError(f"Ambiguous nested placement: extern {m[2]}")
        layout.objects[m[2]] = binding

    def asserted(pattern, expected, description):
        values = re.findall(pattern, text, re.MULTILINE)
        if len(values) > 1:
            raise ValueError(f"Ambiguous nested placement: {description}")
        if len(values) != 1 or int(values[0], 0) != expected:
            raise ValueError(f"Unverified nested placement: {description}")

    number = r"(0x[0-9A-Fa-f]+|[0-9]+)"

    def size(t):
        try:
            value = layout.size(t)
        except (KeyError, RecursionError) as e:
            raise ValueError(f"Unverified nested placement: size {t}") from e
        asserted(rf"^static_assert\(sizeof\({re.escape(t)}\) == {number}\);$",
                 value, f"sizeof({t})")
        return value

    def witnesses(t, trail=()):
        if t in trail:
            raise ValueError(f"Ambiguous nested placement: recursive {t}")
        size(t)
        found = []
        for label, (obj_type, count) in layout.objects.items():
            if obj_type != t:
                continue
            address_type = re.fullmatch(
                r"(?:Bss|Data|Rdata|Group)_([0-9A-F]{8})", t)
            if (count is not None or address_type is None or
                    layout.address.get(label) != int(address_type[1], 16)):
                raise ValueError(f"Unverified nested placement: extern {label}")
            found.append((layout.address[label], 0))
        for parent, field in parents.get(t, []):
            if field is None:
                offset = 0  # First instance of an asserted array alias.
            else:
                offset, child, count = layout._member(parent, field)
                assert child == t
                asserted(rf"^static_assert\(offsetof\({re.escape(parent)}, "
                         rf"{re.escape(field)}\) == {number}\);$", offset,
                         f"offsetof({parent}, {field})")
                if offset + layout.size(child, count) > size(parent):
                    raise ValueError(f"Unverified nested placement: extent {parent}.{field}")
            found.extend((base, parent_offset + offset)
                         for base, parent_offset in witnesses(parent, (*trail, t)))
        if not found:
            raise ValueError(f"Unverified nested placement: no physical owner for {t}")
        return found

    result = {}
    for t in generic:
        for name, elem, count in layout.fields[t]:
            if name.startswith("unk_"):
                offset, _, _ = layout._member(t, name)
                if offset != int(name[4:], 16):
                    raise ValueError(f"Unverified nested placement: field offset {t}.{name}")
        result[t] = min(witnesses(t), key=lambda p: (sum(p), p))
    return result


def rows(root: Path):
    from nfsre import srcview

    for path in sorted((root / "src").glob("**/original_data/**/objects.h")):
        text = path.read_text()
        generic = generic_placements(text)
        current = None
        for lineno, line in enumerate(text.splitlines(), 1):
            if match := STRUCT.fullmatch(line):
                name, base, suffix = match.groups()
                if suffix and not re.fullmatch(r"[0-9A-F]+", suffix):
                    body = text.split(line, 1)[1].split("\n};", 1)[0]
                    if "unk_" not in body:
                        current = None
                        continue
                    # A named prefix needs an actual, offset-asserted placement.
                    # Its spelling alone does not establish an address.
                    placements = re.findall(
                        rf"^    {re.escape(name)} (field_([0-9A-F]+));$",
                        text, re.MULTILINE)
                    if len(placements) != 1:
                        raise ValueError(f"Ambiguous nested placement: {name}")
                    field, suffix = placements[0]
                    parent = name.split("_", 2)[0] + "_" + base
                    assertion = (f"static_assert(offsetof({parent}, {field})"
                                 f" == 0x{suffix});")
                    parent_body = re.search(
                        rf"^struct __attribute__\(\(packed\)\) {parent} \{{$"
                        rf"([\s\S]*?)^\}};$", text, re.MULTILINE)
                    if (assertion not in text or parent_body is None or
                            f"    {name} {field};" not in parent_body[1]):
                        raise ValueError(f"Unverified nested placement: {name}")
                current = (name, int(base, 16), int(suffix or "0", 16))
                continue
            if match := PACKED_RECORD.fullmatch(line):
                name = match[1]
                current = (name, *generic[name]) if name in generic else None
                continue
            if line == "};":
                current = None
                continue
            if "unk_" not in line or UNKNOWN_OFFSET_ASSERT.fullmatch(line):
                continue
            match = FIELD.fullmatch(line)
            if current is None or match is None:
                raise ValueError(f"Unparsed unknown field: {path}:{lineno}: {line}")
            struct, base, struct_offset = current
            elem, field, off, count = match.groups()
            width = WIDTH[elem]
            count = srcview._extent(count) if count else 1
            address = base + struct_offset + int(off, 16)
            size = width * count
            yield (str(path.relative_to(root)), str(lineno), struct,
                   f"0x{base:08X}", f"0x{struct_offset:X}", field,
                   f"0x{int(off, 16):X}", elem, str(count), str(size),
                   f"0x{address:08X}", f"0x{address + size:08X}",
                   "no_proven_field_type")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path,
                        default=ROOT / "build/unknown-data-fields.tsv")
    args = parser.parse_args()
    header = ("source", "line", "struct", "root_address", "struct_offset",
              "field", "field_offset", "element_type", "count", "bytes",
              "first_address", "first_end", "reason")
    entries = list(rows(ROOT))
    args.out.write_text("\t".join(header) + "\n" +
                        "".join("\t".join(row) + "\n" for row in entries))
    print(f"Undetermined field declarations: {len(entries)}; {args.out}")


if __name__ == "__main__":
    main()

"""Исходники дерева так, как их читают проверки: без обёрток имён данных.

С 30 сентября 2026 адрес данных оригинала пишется в нашем коде обёрткой
(src/core/original.h): `NFS_DATA(0x009c21f4u)` в выражении (`NFS_DATA_IF` у параметра
шаблона, несущего то адрес, то число) и
`" NFS_ASM_DATA(10232308) "` в строке `asm`. В модуле ASI обёртка -- тот
же литерал, и модуль собирается байт в байт как до неё; в своём exe это
имя `nfs_data_N`.

Проверки же разбирают исходник регулярками, написанными под литерал:
`Global<int>(0x009c21f4u)`, `"movl 0x009c21f4,%eax"`. Чтобы ни одна не
ослепла молча, дерево читается через `unwrap`: обёртка снимается, и текст
становится ровно прежним, строка в строку. Ставится один раз на
`Path.read_text` для `.cpp` и `.h` под `src/` (`install`, из `cli.main`),
а не в каждом из двух десятков мест чтения: место, забытое в таком
списке, и есть дыра, которой не видно. Одноразовые переписчики дерева
импортируют пакет без `cli.main` и читают его как есть.

Точность обратной замены держится на записи: внутри `NFS_DATA(...)`
нет скобок (литерал или имя константы), а в строке `asm` адрес до
обёртки записан `0x%08x` -- переписчик сперва привёл запись к этому виду
и сверил модуль байт в байт.

С 1 октября 2026 (пилот, src/game/ai) данные называются и по имени
объекта копии (src/**/original_data/**/objects.h), и имя переводится
обратно в адрес по той же карте -- метка и есть адрес:

- `NFS_AT(rdata_0089096C)` -> `0x0089096cu`; `NFS_AT(bss_0092CD18, 0xc)` ->
  `0x0092cd24u` (смещение-литерал складывается, иное -- `(0x...u + (x))`);
- `NFS_AT_INT(bss_009196C0, 0x64)` -> `0x00919724` (адрес, записанный без `u`:
  выражение остаётся int);
- `NFS_OBJ(rdata_00890968)` or `NFS_OBJ_DIRECT(rdata_00890968)` ->
  `Global<float>(0x00890968u)`, путь поля
  `NFS_OBJ(bss_0092CD18, .field_04[1].field_08)` -> адрес поля и его тип из
  объявления (objects.h), в написании, которым код читал слово: `float`,
  `unsigned`, `int`, `void*`...;
- `::nfs::copy::at::bss_00925B30` (константа файла, привязанная к метке) ->
  `0x00925b30u`, `::nfs::copy::at::bss_0092D870 + 0xc` -> `0x0092d87cu`.

Только стандартная библиотека.
"""
from __future__ import annotations

import pathlib
import re

_SRC = pathlib.Path(__file__).resolve().parents[2] / "src"

_EXPR = re.compile(r"(?<!\w)NFS_DATA(?:_IF)?\(([^()]*)\)")
_ASM = re.compile(r'" NFS_ASM_(DATA|DIMM)\(([0-9]+)\) "')
_ASM_AT = re.compile(r'"\s*NFS_ASM_AT\(\s*\w+\s*,\s*(?:\+0x[0-9a-fA-F]+)?'
                     r'\s*,\s*(0x[0-9a-fA-F]+)\s*\)\s*"')
_LOCATION = re.compile(r"\b(?:NFS_DATA_LOCATION(_INT)?|NFS_COPY_LOCATION)\(")
_LOCATION_ADDR = re.compile(r"\bNFS_LOCATION_ADDRESS\((\w+)\)")
_IMPORT_AT = re.compile(r"\bNFS_IMPORT_AT\((\w+)\)")
_IMPORT_ASM = re.compile(r'"\s*NFS_ASM_IMPORT\((\w+)\)\s*"')
_IMPORT_ENTRY = re.compile(r"^#define NFS_IMPORT_SPEC_(\w+) (0x[0-9a-f]+),", re.M)
_import_address: dict[str, str] | None = None


def _source_import_address(name: str) -> str | None:
    global _import_address
    if _import_address is None:
        _import_address = dict(_IMPORT_ENTRY.findall(
            (_SRC / "platform/import_slots.inc").read_text()))
    return _import_address.get(name)


def _unwrap_import(match: re.Match, suffix: str = "") -> str:
    address = _source_import_address(match.group(1))
    return address + suffix if address else match.group(0)


def _asm(m: re.Match) -> str:
    if m.group(1) == "DIMM":
        return "%" + m.group(2)
    return f"0x{int(m.group(2)):08x}"


# An object of the copy by name; its address is the one the owner's header
# gives it (`namespace at` of objects.h), not read off the name, so that a
# label renamed from `bss_0092CD18` to a word keeps its address.
_AT = re.compile(r"(?<!\w)NFS_AT(?:(_INT)|)\(\s*(\w+)\s*(?:,\s*([^()]*?)\s*)?\)")
# Only the packed copy's named-member offsetof grammar is evaluated here.
# Resolve the complete addition before the ordinary NFS_AT substitution.
_COPY_INDEX = r"(?:0[xX][0-9a-fA-F]+|0[0-7]*|[1-9][0-9]*)"
_COPY_OFFSET = (r"__builtin_offsetof\(\s*(?:(?:::)?nfs::copy::(?P<type>\w+)"
                r"|(?:::)?nfs::CopyBox<\s*(?:::)?nfs::copy::(?P<box_type>\w+)\s*>)\s*,"
                r"\s*(?P<path>\w+(?:\.\w+|\[" + _COPY_INDEX + r"\])*)\s*\)")
_COPY_AT_START = r"(?<!\w)NFS_AT(?P<int>_INT)?\(\s*(?P<label>\w+)\s*"
_COPY_AT_OFFSET = re.compile(_COPY_AT_START + r",\s*" + _COPY_OFFSET + r"\s*\)")
_COPY_AT_PLUS_OFFSET = re.compile(_COPY_AT_START + r"\)\s*\+\s*" + _COPY_OFFSET)
_OBJ = re.compile(r"(?<!\w)NFS_OBJ(?:_DIRECT)?\(\s*(\w+)"
                  r"\s*(?:,\s*((?:\.\w+|\[\d+\])+)\s*)?\)")
_BOUND = re.compile(r"::nfs::copy::at::(\w+)(?!\w)(?:\s*\+\s*(0x[0-9a-fA-F]+)(?![\w.]))?")
_ADDRESS = re.compile(r"^inline constexpr unsigned (\w+) = 0x([0-9A-Fa-f]+)u;", re.M)
_NUMBER = re.compile(r"(0[xX][0-9a-fA-F]+|\d+)[uU]?")

# The spelling of a type of the copy in a read of our code.
_SPELLING = {
    "float": "float", "uint32_t": "unsigned", "int32_t": "int",
    "NfsPtr": "void*", "uint8_t": "unsigned char", "char": "char",
    "int8_t": "signed char", "uint16_t": "unsigned short",
    "int16_t": "short", "double": "double", "NfsDouble": "double",
    "uint64_t": "unsigned long long", "NfsU64": "unsigned long long",
    "int64_t": "long long", "NfsI64": "long long", "NfsCodePtr": "void*",
}
_SIZE = {"float": 4, "uint32_t": 4, "int32_t": 4, "NfsPtr": 4,
         "NfsCodePtr": 4, "uint8_t": 1, "char": 1, "int8_t": 1,
         "uint16_t": 2, "int16_t": 2, "double": 8, "NfsDouble": 8,
         "uint64_t": 8, "NfsU64": 8, "int64_t": 8, "NfsI64": 8}

_STRUCT = re.compile(r"^(struct|union) __attribute__\(\(packed\)\) (\w+) \{\n(.*?)^\};",
                     re.S | re.M)
_FIELD = re.compile(r"^\s+(\w+) (\w+)(?:\[(0[xX][0-9a-fA-F]+|\d+)\])?;")
_OFFSET_FIELD = _FIELD
_USING = re.compile(r"^using (\w+) = (\w+)\[(0[xX][0-9a-fA-F]+|\d+)\];", re.M)
_EXTERN = re.compile(r"^extern (?:NFS_COPY_READONLY )?(\w+) (\w+)(?:\[(0[xX][0-9a-fA-F]+|\d+)\])? "
                     r"__asm__", re.M)


def _extent(literal: str | None) -> int | None:
    if literal is None:
        return None
    # C++ integer literals: 0x is hexadecimal, a leading zero is octal.
    base = 16 if literal.lower().startswith("0x") else 8 if literal.startswith("0") else 10
    return int(literal, base)


class _Copy:
    """Типы объектов копии по заголовкам владельцев (objects.h)."""

    def __init__(self) -> None:
        self.fields: dict[str, list[tuple[str, str, int | None]]] = {}
        self.unions: set[str] = set()
        self.arrays: dict[str, tuple[str, int]] = {}
        self.objects: dict[str, tuple[str, int | None]] = {}
        self.address: dict[str, int] = {}
        for path in sorted(_SRC.glob("**/original_data/**/objects.h")):
            text = _original_read_text(path)
            for m in _STRUCT.finditer(text):
                self._fields(m.group(2), m.group(3), m.group(1) == "union")
            for m in _USING.finditer(text):
                self.arrays[m.group(1)] = (m.group(2), _extent(m.group(3)))
            for m in _ADDRESS.finditer(text):
                self.address[m.group(1)] = int(m.group(2), 16)
            for m in _EXTERN.finditer(text):
                if m.group(2) not in self.objects:
                    self.objects[m.group(2)] = (
                        m.group(1), _extent(m.group(3)))

    def _fields(self, t: str, body: str, union: bool) -> None:
        """Packed scalar/array fields and anonymous overlapping views.

        Anonymous unions get internal types so their extent advances a parent
        struct once, while their names remain visible in the parent's scope.
        Scalar declarations accept literal decimal or hexadecimal extents.
        """
        self.fields[t] = []
        # offsetof requires verified complete declarations; both views use
        # literal hexadecimal/decimal array extents for their byte geometry.
        if not hasattr(self, "_offset_fields"):
            self._offset_fields = {}
            self._offset_unknown = set()
        self._offset_fields[t] = []
        if union:
            self.unions.add(t)
        stack = [t]
        packed_views = []
        for raw in body.splitlines():
            line = raw.split("//", 1)[0].rstrip()
            if not line.strip():
                continue
            current = stack[-1]
            if (current in self.unions and
                    re.fullmatch(r"\s+struct __attribute__\(\(packed\)\) \{", line)):
                nested = f"{current}#struct{len(self.fields[current])}"
                self.fields[current].append(("", nested, None))
                self._offset_fields[current].append(("", nested, None))
                self.fields[nested] = []
                self._offset_fields[nested] = []
                packed_views.append(nested)
                stack.append(nested)
            elif re.fullmatch(r"\s+union \{", line):
                nested = f"{current}#union{len(self.fields[current])}"
                self.fields[current].append(("", nested, None))
                self._offset_fields[current].append(("", nested, None))
                self.fields[nested] = []
                self._offset_fields[nested] = []
                self.unions.add(nested)
                stack.append(nested)
            elif re.fullmatch(r"\s+\};", line) and len(stack) > 1:
                stack.pop()
            else:
                complete = _OFFSET_FIELD.fullmatch(line)
                if complete:
                    count = _extent(complete.group(3))
                    self._offset_fields[current].append((complete.group(2), complete.group(1), count))
                else:
                    self._offset_unknown.add(current)
                strict = current in self.unions or current in packed_views
                f = _FIELD.fullmatch(line)
                if f:
                    self.fields[current].append((
                        f.group(2), f.group(1), count))
                elif strict or re.search(r"\bunion\b", line):
                    raise ValueError(f"Unsupported copy union declaration in {t}: {line.strip()}")
        if len(stack) != 1:
            raise ValueError(f"Unclosed anonymous copy union in {t}")
        for name in packed_views:
            if not self.fields[name]:
                raise ValueError(f"Empty anonymous packed view in {t}: {name}")
        for name in self.unions:
            if not self.fields[name]:
                raise ValueError(f"Empty copy union in {t}: {name}")

    def size(self, t: str, count: int | None = None) -> int:
        if count is not None:
            return self.size(t) * count
        if t in _SIZE:
            return _SIZE[t]
        if t in self.arrays:
            return self.size(*self.arrays[t])
        sizes = (self.size(e, n) for _, e, n in self.fields[t])
        return max(sizes, default=0) if t in self.unions else sum(sizes)

    def _member(self, t: str, member: str) -> tuple[int, str, int | None]:
        off = 0
        for name, elem, n in self.fields[t]:
            if name == member:
                return off, elem, n
            if not name:
                try:
                    nested, elem_type, count = self._member(elem, member)
                except KeyError:
                    pass
                else:
                    return off + nested, elem_type, count
            if t not in self.unions:
                off += self.size(elem, n)
        raise KeyError(member)

    def member(self, label: str, path: str) -> tuple[int, str]:
        """Смещение и тип члена `path` объекта `label`."""
        t, count = self.objects[label]
        off = 0
        for step in re.findall(r"\.\w+|\[\d+\]", path):
            if step.startswith("["):
                if count is None:
                    t, count = self.arrays[t]
                off += _extent(step[1:-1]) * self.size(t)
                count = None
                continue
            assert count is None, (label, path)
            try:
                member_off, t, count = self._member(t, step[1:])
            except KeyError:
                raise KeyError(f"{label}{path}") from None
            off += member_off
        assert count is None, (label, path)
        return off, t

    def offset(self, t: str, path: str, *, array_type: bool = False) -> int:
        """offsetof for a named packed-copy member, including whole arrays.

        Unlike a scalar NFS_OBJ read, an array member needs no element index
        to name its address. Literal indices and nested members are checked
        against the same packed/union layout as ordinary copy reads.
        """
        if t not in self.fields and not (array_type and t in self.arrays):
            raise ValueError(f"Unknown packed copy type: {t}")
        origin = t
        layout = _Copy.__new__(_Copy)
        layout.fields = dict(self.fields)
        layout.fields.update(getattr(self, "_offset_fields", {}))
        layout.unions, layout.arrays = self.unions, self.arrays

        def verify(elem: str, seen: frozenset[str] = frozenset()) -> None:
            if elem in _SIZE:
                return
            if elem in seen or elem in getattr(self, "_offset_unknown", set()):
                raise ValueError(f"Unverified packed copy layout: {origin}.{path}")
            seen = seen | {elem}
            if elem in layout.arrays:
                verify(layout.arrays[elem][0], seen)
            else:
                for _, child, _ in layout.fields[elem]:
                    verify(child, seen)

        off, count = 0, None
        try:
            verify(t)
            for step in re.findall(r"\.\w+|\[" + _COPY_INDEX + r"\]", "." + path):
                if step.startswith("["):
                    if count is None:
                        t, count = self.arrays[t]
                    index = _extent(step[1:-1])
                    if index >= count:
                        raise ValueError(f"Copy offsetof index outside {origin}.{path}")
                    off += index * layout.size(t)
                    count = None
                else:
                    if count is not None:
                        raise ValueError(f"Missing copy offsetof index: {origin}.{path}")
                    member_off, t, count = layout._member(t, step[1:])
                    off += member_off
            layout.size(t, count)  # Reject a member whose layout is unknown.
        except (KeyError, RecursionError) as e:
            raise ValueError(f"Unknown copy offsetof member/layout: {origin}.{path}") from e
        return off


_copy: _Copy | None = None


def _map() -> _Copy:
    global _copy
    if _copy is None:
        _copy = _Copy()
    return _copy


def _number(text: str) -> int | None:
    m = _NUMBER.fullmatch(text.strip())
    return int(m.group(1), 0) if m else None


def _at(m: re.Match) -> str:
    # A name the map does not know (the macro's own parameter in
    # core/original.h) is left as written. NFS_AT_INT is the address the
    # site spelled without `u`.
    u = "" if m.group(1) else "u"
    if m.group(2) not in _map().address:
        return m.group(0)
    base = _map().address[m.group(2)]
    if m.group(3) is None:
        return f"0x{base:08x}{u}"
    off = _number(m.group(3))
    if off is None:
        return f"(0x{base:08x}{u} + ({m.group(3)}))"
    return f"0x{base + off:08x}{u}"


def _obj(m: re.Match) -> str:
    if m.group(1) not in _map().address:
        return m.group(0)
    off, t = _map().member(m.group(1), m.group(2) or "")
    return f"Global<{_SPELLING[t]}>(0x{_map().address[m.group(1)] + off:08x}u)"


def _copy_at_offset(m: re.Match) -> str:
    copy = _map()
    if m["label"] not in copy.address:
        raise ValueError(f"Unknown copy offsetof label: {m['label']}")
    typ, path = m["type"], m["path"]
    if m["box_type"] is not None:
        typ = m["box_type"]
        boxed = re.fullmatch(r"v\[(" + _COPY_INDEX + r")\](\.\w+(?:\.\w+|\[[^]]+\])*)", path)
        if boxed is None:
            raise ValueError(f"Unsupported CopyBox offsetof path: {path}")
        path = "[" + boxed.group(1) + "]" + boxed.group(2)
    off = copy.offset(typ, path, array_type=m["box_type"] is not None)
    address = (copy.address[m["label"]] + off) & 0xffffffff
    suffix = "" if m["int"] else "u"
    return f"0x{address:08x}{suffix}"


def unwrap(text: str) -> str:
    """Текст без обёрток имён данных."""
    if "NFS_DATA" not in text and "NFS_ASM_" not in text and "NFS_COPY_LOCATION" not in text \
            and "NFS_IMPORT_AT" not in text and "NFS_LOCATION_ADDRESS" not in text \
            and "NFS_AT" not in text and "NFS_OBJ" not in text \
            and "::nfs::copy::at::" not in text:
        return text
    text = _LOCATION.sub(lambda m: "NFS_AT" + (m.group(1) or "") + "(", text)
    text = _LOCATION_ADDR.sub(r"\1", text)
    text = _IMPORT_AT.sub(lambda m: _unwrap_import(m, "u"), text)
    text = _IMPORT_ASM.sub(_unwrap_import, text)
    text = _OBJ.sub(_obj, text)
    text = _COPY_AT_PLUS_OFFSET.sub(_copy_at_offset, text)
    text = _COPY_AT_OFFSET.sub(_copy_at_offset, text)
    text = _AT.sub(_at, text)
    text = _BOUND.sub(lambda m: f"0x{_map().address[m.group(1)] + int(m.group(2) or '0', 16):08x}u"
                      if m.group(1) in _map().address else m.group(0), text)
    text = _ASM_AT.sub(lambda m: m.group(1), text)
    return _ASM.sub(_asm, _EXPR.sub(r"\1", text))


_original_read_text = pathlib.Path.read_text


def _read_text(self: pathlib.Path, *args, **kwargs) -> str:
    text = _original_read_text(self, *args, **kwargs)
    if self.suffix not in (".cpp", ".h"):
        return text
    try:
        self.resolve().relative_to(_SRC)
    except ValueError:
        return text
    return unwrap(text)


def install() -> None:
    pathlib.Path.read_text = _read_text

"""Раскладка структур дерева и обращения к их полям — для `make types`.

1 октября 2026 пункт 4 (волны 1–4) перевёл обращения `At<T>(self, 0xNN)` в
поля структур классов: `auto* const obj = static_cast<Class*>(self);
obj->field_d0 = 0;`. Проверка `types` собирала пары только по `At<T>` и
`Global<T>` и поля не видела вовсе: после волны 4 формальных стало 820 вместо
828, грубых 95 вместо 114 — у пропавших пар одна или обе стороны стали полем.
Хуже того, в откаченных наполовину телах поле и `At<>` на одном смещении стоят
рядом, и это ровно та пара, ради которой проверка заведена.

Здесь поле сводится к тому же, чем проверка мерит `At<>`: к тройке «база,
смещение, вид». База — исходное имя, от которого приведена структура
(`self`), смещение — место поля в раскладке плюс сдвиг подобъекта
(`static_cast<unsigned char*>(self) - 0x48`), вид — из объявления поля.

**Смещение берётся из заголовка, а не из имени.** Имя `field_d0` — подсказка
переписчика; место поля даёт `static_assert(offsetof(C, field_d0) == 0xd0)`, а
где его нет (подобъект `base`, поле без утверждения) — раскладка, посчитанная
по размерам и выравниваниям полей выше. Там, где посчитанное и утверждённое
расходятся, прав `static_assert` (его проверил компилятор), а расхождение
считается: не ноль значит, что раскладку здесь считают неверно, и ответ о
смещениях без утверждения ненадёжен. Имя, разошедшееся с местом, считается
отдельно — это уже вопрос к заголовку.

Только стандартная библиотека.
"""

from __future__ import annotations

import re
from pathlib import Path

from .cppsrc import namespace_at, namespace_spans

# Голова структуры: `struct alignas(4) Cell : Base {`. Шаблонные
# специализации (`struct Words<0> {`) сюда не попадают намеренно.
_STRUCT = re.compile(
    r"(?<![\w:])(struct|class|union)\s+"
    r"(?:alignas\s*\(\s*(0[xX][0-9a-fA-F]+|\d+)\s*\)\s+)?"
    r"([A-Za-z_]\w*)(?:\s+final)?\s*(?::\s*([^{};()]+?))?\s*\{")
_ENUM = re.compile(r"\benum\s+(?:class\s+|struct\s+)?([A-Za-z_]\w*)\s*"
                   r"(?::\s*([\w\s:]+?))?\s*\{")
_USING = re.compile(r"\busing\s+([A-Za-z_]\w*)\s*=\s*([^;]+);")
_TYPEDEF = re.compile(r"\btypedef\s+([^;()]+?)\s+([A-Za-z_]\w*)\s*;")
_OFFSETOF = re.compile(
    r"static_assert\s*\(\s*offsetof\s*\(\s*([\w:]+)\s*,\s*([A-Za-z_]\w*)\s*\)"
    r"\s*==\s*(0[xX][0-9a-fA-F]+|\d+)[uUlL]*\s*[,)]")
_SIZEOF = re.compile(
    r"static_assert\s*\(\s*sizeof\s*\(\s*([\w:]+)\s*\)"
    r"\s*==\s*(0[xX][0-9a-fA-F]+|\d+)[uUlL]*\s*[,)]")
_INCLUDE = re.compile(r'^\s*#\s*include\s*"([^"]+)"', re.M)
# Комментарии гасятся пробелами, строки и символы -- тоже (кроме кавычек):
# и то и другое ради счёта скобок. Длина и переводы строк сохраняются.
_NOISE = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"'
                    r"|'(?:\\.|[^'\\\n])+'", re.S)


def _quiet(text: str) -> str:
    def blank(m):
        body = m.group(0)
        if body[0] in "\"'":
            return body[0] + " " * (len(body) - 2) + body[-1]
        return "".join(c if c == "\n" else " " for c in body)
    return _NOISE.sub(blank, text)

# Размер и выравнивание встроенных типов на i686 (раскладка MS: `double` и
# 64-битные целые выравниваются на 8).
_PRIMITIVE = {
    "char": 1, "signed char": 1, "unsigned char": 1, "bool": 1,
    "uint8_t": 1, "int8_t": 1,
    "short": 2, "unsigned short": 2, "short int": 2, "unsigned short int": 2,
    "signed short": 2, "uint16_t": 2, "int16_t": 2, "wchar_t": 2,
    "char16_t": 2,
    "int": 4, "unsigned": 4, "unsigned int": 4, "signed": 4, "signed int": 4,
    "long": 4, "unsigned long": 4, "long int": 4, "float": 4,
    "uint32_t": 4, "int32_t": 4, "size_t": 4, "uintptr_t": 4,
    "intptr_t": 4, "ptrdiff_t": 4, "char32_t": 4,
    "long long": 8, "unsigned long long": 8, "double": 8, "uint64_t": 8,
    "int64_t": 8, "__int64": 8, "unsigned __int64": 8,
}

# Написание, которым вид считает `_kind` у `At<T>`: `std::uint8_t` для неё
# слово без `char`, то есть `int`, хотя это байт.
_SPELL = {
    "uint8_t": "unsigned char", "int8_t": "signed char",
    "uint16_t": "unsigned short", "int16_t": "short",
    "uint32_t": "unsigned", "int32_t": "int", "size_t": "unsigned",
    "uintptr_t": "unsigned", "intptr_t": "int", "ptrdiff_t": "int",
    "uint64_t": "unsigned long long", "int64_t": "long long",
    "wchar_t": "unsigned short", "char16_t": "unsigned short",
    "char32_t": "unsigned",
}


def normalize(text: str) -> str:
    """Тип без `const`, `volatile`, `struct`, `std::` и лишних пробелов."""
    text = re.sub(r"\b(?:const|volatile|struct|class|typename|enum)\b", " ",
                  text)
    text = re.sub(r"(?<![\w:])::", "", text)
    text = re.sub(r"\bstd::", "", text)
    text = re.sub(r"\s*\*\s*", "*", text)
    text = re.sub(r"\s*&\s*", "&", text)
    return " ".join(text.split()).replace(" *", "*")


def spelling(text: str) -> str:
    """Тип в написании, понятном `types._kind`."""
    text = normalize(text)
    stars = len(text) - len(text.rstrip("*&"))
    core = text[:len(text) - stars] if stars else text
    return _SPELL.get(core, core) + "*" * stars


def _align_up(value: int, align: int) -> int:
    return (value + align - 1) // align * align


def _number(text: str):
    text = "".join(text.split())
    text = re.sub(r"\b(0[xX][0-9a-fA-F]+|\d+)[uUlL]+\b", r"\1", text)
    if not re.fullmatch(r"[0-9a-fA-FxX+*()\-]+", text):
        return None
    try:
        value = eval(text, {"__builtins__": {}}, {})  # noqa: S307 -- числа
    except Exception:
        return None
    return value if isinstance(value, int) and value >= 0 else None


class Member:
    __slots__ = ("name", "type", "dims", "offset", "asserted", "broken",
                 "layout", "inline")

    def __init__(self, name, type_text, dims, broken=False, layout=None,
                 inline=False):
        self.name, self.type, self.dims = name, type_text, dims
        self.offset, self.asserted, self.broken = None, False, broken
        # Тип, описанный на месте: `struct { float a, b; } field_28[4];`.
        # `inline` -- безымянный: его поля -- поля объемлющей структуры.
        self.layout, self.inline = layout, inline


class Layout:
    def __init__(self, name, full, path, bases, align):
        self.name, self.full, self.path = name, full, path
        self.bases, self.members = bases, []
        self.asserts: dict[str, int] = {}
        self.sizeof = None
        self.alignas = align
        self.size = self.align = None
        self.done = False
        self.by_name: dict[str, Member] = {}
        self.union = False


class Registry:
    """Все структуры, перечисления и псевдонимы типов дерева."""

    def __init__(self, root: Path):
        self.root = root
        self.structs: dict[str, list[Layout]] = {}
        self.enums: dict[str, int] = {}
        self.aliases: dict[str, str] = {}
        self.includes: dict[str, list[str]] = {}
        self._closure: dict[str, frozenset] = {}
        # Сверка раскладки с утверждениями: (структура, поле, посчитано,
        # утверждено). Не пусто — считать смещение без утверждения нельзя.
        self.assert_mismatch: list[tuple] = []
        # Поле `field_XX`, чьё место расходится с именем.
        self.name_mismatch: list[tuple] = []
        for path in sorted(root.rglob("*.h")) + sorted(root.rglob("*.cpp")):
            self._read(path)
        for layouts in self.structs.values():
            for layout in layouts:
                self.compute(layout, ())
                for member in layout.members:
                    hint = re.fullmatch(r"field_([0-9a-fA-F]+)", member.name)
                    if hint and member.offset is not None \
                            and int(hint.group(1), 16) != member.offset:
                        self.name_mismatch.append(
                            (layout.full, member.name, member.offset))

    # -- чтение ------------------------------------------------------------

    def _read(self, path: Path):
        rel = path.relative_to(self.root).as_posix()
        raw = path.read_text(encoding="utf-8")
        self.includes[rel] = _INCLUDE.findall(raw)
        if not re.search(r"\b(?:struct|class|using|typedef|enum)\b", raw):
            return
        text = _quiet(raw)
        spans = namespace_spans(text) if _STRUCT.search(text) else []
        local: dict[str, Layout] = {}
        for m in _STRUCT.finditer(text):
            name = m.group(3)
            if name in ("alignas",):
                continue
            opening = m.end() - 1
            close = _close(text, opening)
            if close < 0:
                continue
            space = namespace_at(spans, m.start())
            full = f"{space}::{name}" if space else name
            bases = []
            if m.group(4):
                for part in m.group(4).split(","):
                    part = re.sub(r"\b(?:public|private|protected|virtual)\b",
                                  " ", part).strip()
                    if part:
                        bases.append(part)
            layout = Layout(name, full, rel, bases,
                            int(m.group(2), 0) if m.group(2) else None)
            layout.union = m.group(1) == "union"
            self._members(layout, text[opening + 1:close])
            self.structs.setdefault(name, []).append(layout)
            local.setdefault(name, layout)
        for m in _ENUM.finditer(text):
            under = normalize(m.group(2) or "int")
            self.enums.setdefault(m.group(1), _PRIMITIVE.get(under, 4))
        for m in _USING.finditer(text):
            self.aliases.setdefault(m.group(1), m.group(2).strip())
        for m in _TYPEDEF.finditer(text):
            self.aliases.setdefault(m.group(2), m.group(1).strip())
        for m in _OFFSETOF.finditer(text):
            target = self._assert_target(m.group(1), local)
            if target is not None:
                target.asserts[m.group(2)] = int(m.group(3), 0)
        for m in _SIZEOF.finditer(text):
            target = self._assert_target(m.group(1), local)
            if target is not None:
                target.sizeof = int(m.group(2), 0)

    def _assert_target(self, qualified: str, local: dict[str, Layout]):
        bare = qualified.split("::")[-1]
        if bare in local:
            return local[bare]
        found = self.lookup(qualified, None)
        return found

    def _members(self, layout: Layout, body: str):
        """Поля тела структуры по порядку: имя, тип, размерности."""
        depth, start, block, index = 0, 0, False, 0
        statements = []
        while index < len(body):
            char = body[index]
            if char == "{":
                if depth == 0:
                    block = True
                depth += 1
            elif char == "}":
                depth -= 1
                if depth == 0:
                    head = body[start:index]
                    # Тело метода кончается скобкой: `void f() { ... }`.
                    if "(" in head.split("{", 1)[0]:
                        start, block = index + 1, False
            elif char == ";" and depth == 0:
                statements.append((body[start:index], block))
                start, block = index + 1, False
            index += 1
        for text, block in statements:
            text = " ".join(text.split())
            text = re.sub(r"^(?:(?:public|private|protected)\s*:\s*)+", "",
                          text)
            if not text:
                continue
            if block:
                self._nested(layout, text)
                continue
            if re.match(r"^(?:static|using|typedef|friend|template|enum|"
                        r"constexpr|static_assert|operator|explicit|virtual|"
                        r"inline)\b", text):
                continue
            pointer = re.search(r"\(\s*(?:\w+\s*)?\*\s*([A-Za-z_]\w*)\s*\)\s*\(",
                                text)
            if pointer:
                layout.members.append(Member(pointer.group(1), "void*", []))
                continue
            if "(" in text:
                continue
            if re.search(r":\s*\d+\s*$", text) and "::" not in text[-6:]:
                layout.members.append(Member("", "", [], broken=True))
                continue
            text = re.sub(r"\s*(?:=.*|\{.*\})$", "", text)
            first = True
            base_type = None
            for part in _split_commas(text):
                part = part.strip()
                if first:
                    m = re.fullmatch(r"(.*?[\w*&>\s])\s*([A-Za-z_]\w*)\s*"
                                     r"((?:\[[^\]]*\])*)", part)
                    if not m or not m.group(1).strip():
                        break
                    type_text = m.group(1).strip()
                    base_type = type_text.rstrip("*& ")
                else:
                    m = re.fullmatch(r"([*&\s]*)([A-Za-z_]\w*)\s*"
                                     r"((?:\[[^\]]*\])*)", part)
                    if not m or base_type is None:
                        break
                    type_text = base_type + m.group(1).replace(" ", "")
                first = False
                dims = [_number(d) for d in re.findall(r"\[([^\]]*)\]",
                                                        m.group(3))]
                member = Member(m.group(2), type_text, dims)
                layout.members.append(member)

    def _nested(self, layout: Layout, text: str):
        """Тип, описанный внутри структуры: с полем за скобкой, без него.

        `struct { float field_0; float field_4; } field_28[4];` -- поле типа,
        описанного на месте; `union { ... };` -- поля объединения лежат в
        объемлющей структуре на одном месте. Определение вложенного типа без
        поля (`struct Node { ... };`) места не занимает.
        """
        m = re.match(r"^(struct|class|union|enum)\b\s*"
                     r"(?:alignas\s*\(\s*\w+\s*\)\s*)?(\w+)?\s*"
                     r"(?::[^{]*)?\{(.*)\}\s*([^{}]*)$", text)
        if not m:
            layout.members.append(Member("", "", [], broken=True))
            return
        keyword, name, inner, tail = m.groups()
        if keyword == "enum":
            return
        if name and not tail.strip():
            return                      # определение типа, а не поле
        anon = Layout(name or "<anon>", f"{layout.full}::{name or '<anon>'}",
                      layout.path, [], None)
        anon.union = keyword == "union"
        self._members(anon, inner)
        if not tail.strip():
            layout.members.append(Member("", "", [], layout=anon,
                                         inline=True))
            return
        for part in _split_commas(tail):
            d = re.fullmatch(r"\s*([A-Za-z_]\w*)\s*((?:\[[^\]]*\])*)\s*",
                             part)
            if not d:
                layout.members.append(Member("", "", [], broken=True))
                return
            dims = [_number(x) for x in re.findall(r"\[([^\]]*)\]",
                                                    d.group(2))]
            layout.members.append(Member(d.group(1), "", dims, layout=anon))

    # -- поиск -------------------------------------------------------------

    def closure(self, rel: str) -> frozenset:
        """Файлы, которые `rel` видит: сам и всё, что включает, насквозь."""
        if rel in self._closure:
            return self._closure[rel]
        seen, stack = set(), [rel]
        while stack:
            item = stack.pop()
            if item in seen:
                continue
            seen.add(item)
            for inc in self.includes.get(item, []):
                if inc not in seen:
                    stack.append(inc)
        self._closure[rel] = frozenset(seen)
        return self._closure[rel]

    def lookup(self, qualified: str, context):
        """Структура по имени из данного файла; `None`, если нет или спорно."""
        text = normalize(qualified)
        bare = text.split("::")[-1]
        candidates = self.structs.get(bare, [])
        if not candidates:
            return None
        if "::" in text:
            suffix = "::" + text
            named = [c for c in candidates
                     if c.full == text or ("::" + c.full).endswith(suffix)]
            if named:
                candidates = named
        if context is not None:
            same = [c for c in candidates if c.path == context]
            if same:
                candidates = same
            else:
                seen = self.closure(context)
                visible = [c for c in candidates if c.path in seen]
                if visible:
                    candidates = visible
                else:
                    return None
        if len(candidates) == 1:
            return candidates[0]
        shapes = {tuple((m.name, normalize(m.type), tuple(m.dims))
                        for m in c.members) for c in candidates}
        return candidates[0] if len(shapes) == 1 else None

    def type_info(self, type_text: str, context, stack=()):
        """(размер, выравнивание, раскладка или None) типа; None, если неизвестен."""
        text = normalize(type_text)
        if not text:
            return None
        if text.endswith("*") or text.endswith("&"):
            return 4, 4, None
        if text in _PRIMITIVE:
            size = _PRIMITIVE[text]
            return size, size, None
        seen = set()
        while text in self.aliases and text not in seen:
            seen.add(text)
            text = normalize(self.aliases[text])
            if text.endswith("*") or text.endswith("&"):
                return 4, 4, None
            if text in _PRIMITIVE:
                size = _PRIMITIVE[text]
                return size, size, None
        bare = text.split("::")[-1]
        if re.search(r"[<>]", text):
            return None
        layout = self.lookup(text, context)
        if layout is not None:
            self.compute(layout, stack)
            if layout.size is None or layout.align is None:
                return None
            return layout.size, layout.align, layout
        if bare in self.enums:
            size = self.enums[bare]
            return size, size, None
        return None

    def member_info(self, member: Member, context, stack=()):
        """(размер, выравнивание, раскладка) типа поля; None, если неизвестен."""
        if member.layout is not None:
            self.compute(member.layout, stack)
            sub = member.layout
            if sub.size is None or not sub.align:
                return None
            return sub.size, sub.align, sub
        return self.type_info(member.type, context, stack)

    def compute(self, layout: Layout, stack):
        """Места полей: утверждённые — как есть, прочие — по раскладке."""
        if layout.done or layout in stack:
            return
        stack = stack + (layout,)
        cursor, align = 0, 1
        # У объединения всякое поле с нуля, размер -- наибольший конец.
        top = 0
        empty = not layout.members
        for base in layout.bases:
            info = self.type_info(base, layout.path, stack)
            if info is None:
                cursor = None
                continue
            size, base_align, sub = info
            if sub is not None and not sub.members and not sub.bases:
                continue          # пустая база места не занимает
            empty = False
            at = None if cursor is None else _align_up(cursor, base_align)
            # Поля базы -- поля наследника, со сдвигом базы.
            if sub is not None:
                for inner in sub.by_name.values():
                    proxy = Member(inner.name, inner.type, inner.dims,
                                   layout=inner.layout)
                    proxy.offset = None if at is None or inner.offset is None \
                        else at + inner.offset
                    layout.by_name.setdefault(inner.name, proxy)
            cursor = None if at is None else at + size
            align = max(align, base_align)
        for member in layout.members:
            if member.broken:
                cursor = top = None
                continue
            if layout.union:
                cursor = 0
            info = self.member_info(member, layout.path, stack)
            size, member_align = (info[0], info[1]) if info else (None, None)
            count = 1
            for dim in member.dims:
                count = None if dim is None or count is None else count * dim
            computed = None
            if cursor is not None and member_align:
                computed = _align_up(cursor, member_align)
            if member.name in layout.asserts:
                member.offset = layout.asserts[member.name]
                member.asserted = True
                if computed is not None and computed != member.offset:
                    self.assert_mismatch.append(
                        (layout.full, member.name, computed, member.offset))
            else:
                member.offset = computed
            if member.inline:
                # Поля безымянного типа -- поля этой структуры, со сдвигом.
                for inner in member.layout.by_name.values():
                    proxy = Member(inner.name, inner.type, inner.dims,
                                   layout=inner.layout)
                    proxy.offset = None if member.offset is None \
                        or inner.offset is None \
                        else member.offset + inner.offset
                    layout.by_name.setdefault(inner.name, proxy)
            else:
                layout.by_name[member.name] = member
            if member.offset is not None and size is not None \
                    and count is not None:
                cursor = member.offset + size * count
            else:
                cursor = None
            if layout.union:
                top = None if top is None or cursor is None \
                    else max(top, cursor)
            if member_align:
                align = max(align, member_align)
        if layout.union:
            cursor = top
        if layout.alignas:
            align = max(align, layout.alignas)
        layout.align = align
        if layout.sizeof is not None:
            layout.size = layout.sizeof
        elif empty:
            layout.size = 1
        elif cursor is not None:
            layout.size = _align_up(cursor, align)
        layout.done = True


def _close(text: str, opening: int) -> int:
    depth = 0
    for index in range(opening, len(text)):
        if text[index] == "{":
            depth += 1
        elif text[index] == "}":
            depth -= 1
            if depth == 0:
                return index
    return -1


def _split_commas(text: str) -> list[str]:
    depth, parts, start = 0, [], 0
    for index, char in enumerate(text):
        if char in "([<":
            depth += 1
        elif char in ")]>":
            depth -= 1
        elif char == "," and depth == 0:
            parts.append(text[start:index])
            start = index + 1
    parts.append(text[start:])
    return parts

"""Объявление по имени разошлось с определением по соглашению.

Тринадцатая проверка, заведённая 30 августа 2026. Все двенадцать предыдущих
смотрят на границу «наш код / оригинал»: сходится ли операнд `ret`, те ли
адреса, те ли регистры. Эта смотрит внутрь — на границу между двумя НАШИМИ
единицами трансляции, и потому ни одна из тех её не видит.

Восстановленное зовётся по имени, а имя объявляется руко́й в шапке того файла,
который зовёт. Соглашение при этом можно не дописать: `nfs::msvc::Construct_589300`
определён в `msvc/tiny8.cpp` как `NFS_THISCALL`, а тогдашний
`unknown/shapes17.cpp` (его `ConstructThenTag` теперь в
`frontend/constructthentag.cpp`) объявил его без макроса. Мангля GCC
соглашение не несёт, поэтому компоновка
проходит, а вызов получается cdecl: `this` уходит на стек, вызванный снимает
свои четыре байта сам, и кадр вызывающего уезжает на четыре байта. Дальше
`pop ebx` берёт адрес возврата, а `ret` уходит по аргументу.

`abi` этого не видит: операнд `ret` нашей подмены и операнд оригинала сходятся,
расходятся середины. Проверка сравнивает набор макросов соглашения в объявлении
и в определении одного и того же полного имени.
"""

from __future__ import annotations

import re
from pathlib import Path

from .livein import _blank, _covering, _scopes

_CONVENTION = re.compile(r"\b(NFS_THISCALL|NFS_STDCALL|NFS_FASTCALL"
                         r"|NFS_REGPARM3)\b")

# Заявление на уровне пространства имён: с колонки 0 и до `);` (объявление)
# или `) {` (определение). Всё, что с отступом, — тело, а не голова.
_HEAD = re.compile(r"^((?:[A-Za-z_][\w:*& \t]*\n[ \t]*)?"
                   r"[A-Za-z_][^\n]*?\([^;{]*?\))\s*(;|\{)", re.M | re.S)

# Тот же атрибут, где бы он в голове ни стоял.
_ATTRIBUTE = re.compile(
    r"__attribute__\s*\(\((?:[^()]|\([^()]*(?:\([^()]*\))?[^()]*\))*\)\)")

_LEADING_ATTRIBUTE = re.compile(
    r"^(?:__attribute__\s*\(\((?:[^()]|\([^()]*(?:\([^()]*\))?[^()]*\))*\)\)\s*)+")

# Голова, открывающая namespace на своей же строке:
# `namespace nfs::math {void X(..)`.
_HEAD_NAMESPACE = re.compile(r"^namespace\s+[\w:]+\s*\{\s*")

# Объявления без определения намеренно: заглушка ошибки компоновки в
# core/original.h -- её вызов значит, что NFS_DATA взят с адресом вне
# прогонов данных оригинала, и имя ошибки говорит об этом само.
_UNDEFINED_ON_PURPOSE = {
    "nfs::NFS_DATA_address_is_in_no_run_of_the_original_data",
}

# Переходники из core/preserve.h: имя задаёт макрос, головы определения у них
# нет вовсе. Семейств три (`KEEP`, `PASS`, `TAKE`), и разбирать надо все три:
# гасил-то `_THUNK_HEAD` их с самого начала все, а имя отсюда доставалось
# только у `KEEP`, и тело за `NFS_PASS_…` числилось объявленным и не
# восстановленным. Так числились `MakeRequest_840050`, `RedirectStep_841580`
# и `NextByte_614240`.
# Счётчик стековых аргументов у двух семейств отсутствует по построению:
# `NFS_PASS_EAX_ESI_CDECL_R` и `NFS_PASS_EAX_EBX_CDECL_R` несут оба своих
# аргумента в регистрах и на стек не кладут ничего, поэтому первым у них идёт
# тип ответа, а не число. Образец, требовавший цифру, их определения не видел:
# `PostRecord_84fd30` числился объявленным и не восстановленным, и счётчик
# «определения не нашлось» стоял на единице.
_PRESERVE = re.compile(r"NFS_(?:KEEP|PASS|TAKE)_\w+?_(CDECL|STDCALL|THISCALL"
                       r"|FASTCALL|REGPARM3)(_R)?\s*\("
                       r"\s*(?:\d+\s*,\s*)?(?:[^,()]+?\s*,\s*)?(\w+)\s*,")

# Файловые переходники той же формы (`LOCAL_PASS_EAX_ESI_EDI_CDECL(…)` в
# `net/relayturn.cpp` и ещё четырёх файлах) глотали голову так же: пять тел
# (`Turn_85c260`, `Answer_835e00`, `Collect_8397a0`, `ReadPresence_846640`,
# `LuaBindery_BindToGameCode`) не числились определёнными. Пока их никто не
# объявлял, дыру не было видно; пункт 2 объявил `Turn_85c260` в
# `net/relayturn.h`, и тело ушло в «определения не нашлось».
_THUNK_HEAD = re.compile(r"\b(?:NFS|LOCAL)_(?:KEEP|PASS|TAKE)_\w+\s*\(")


def _blank_thunks(code: str) -> str:
    """Погасить вызовы переходников из core/preserve.h.

    Вызов макроса точкой с запятой не кончается, а `_HEAD` ищет голову до
    ближайших `;` или `{`. Поэтому вызов проглатывает голову функции,
    определённой сразу за ним: сама голова начинается на `NFS_` и в разбор не
    идёт, а вместе с ней молча пропадает и определение. Так пропадали семь
    тел — по одному за каждым переходником в дереве.

    Гасится пробелами, а не выбрасывается: смещения в файле обязаны остаться
    прежними, по ним `_covering` считает пространство имён. Сам переходник от
    этого не теряется — его разбирает `_PRESERVE` по исходному тексту.
    """
    out = list(code)
    for match in _THUNK_HEAD.finditer(code):
        depth = 0
        index = match.end() - 1
        while index < len(code):
            if code[index] == "(":
                depth += 1
            elif code[index] == ")":
                depth -= 1
                if depth == 0:
                    break
            index += 1
        else:
            continue
        for position in range(match.start(), index + 1):
            if out[position] != "\n":
                out[position] = " "
    return "".join(out)


_NAME = re.compile(r"([A-Za-z_]\w*)\s*$")

# Функцией не является и в разбор не идёт: проверка типа, псевдоним типа,
# директива препроцессора.
_NOT_A_FUNCTION = re.compile(r"^(?:static_assert\b|using\s|typedef\s|#)")

# Переменная, а не функция: `constexpr unsigned kZoneCount = sizeof(kNames)`.
# Признак — знак присваивания до открывающей скобки.
_INITIALISER = re.compile(r"^[^(]*=")

# Атрибут разрывает голову: тип стои́т ПЕРЕД ним и потому уцелел. Та же форма,
# что разбирает retval: `unsigned long long __attribute__((regparm(1))) Имя(`.
_REGPARM = re.compile(r"^[A-Za-z_][\w:*&<>,\s]{0,120}?"
                      r"__attribute__\s*\(\(\s*regparm\s*\(\s*\d\s*\)\s*\)\)"
                      r"\s*(\w+)\s*\(")

# Пустой маркер соглашения (`NFS_TAKES_ESI_EDI_CDECL` и его родня из
# core/preserve.h): он не макрос-переходник, а пустышка, которой тело
# объявляет, что регистровые аргументы принимает само. Стои́т он ПЕРЕД типом, и
# без отсечки вся голова начинается на `NFS_` -- то есть уходит в `continue`
# вместе с определением, молча. Так пропадал `RedirectStep_841580`.
_LEADING_MARKER = re.compile(r"^(?:NFS_TAKES_\w+\s+)+")

# Тело за макросом журнала: имя задаёт NFS_DEFINE_LOG, головы у него нет.
_DEFINE_LOG = re.compile(r"NFS_DEFINE_LOG\s*\(\s*(\w+)\s*,")

# Имена, которые разбор выдаёт вместо настоящего: ключевое слово, макрос
# соглашения или `__attribute__`. Каждое такое — голова, которую не разобрали,
# и потому она идёт в счётчик, а не в тишину.
_NOT_A_NAME = frozenset({
    "void", "int", "unsigned", "signed", "char", "short", "long", "float",
    "double", "bool", "auto", "const", "static", "inline", "extern",
    "constexpr", "struct", "class", "union", "enum", "namespace", "return",
    "sizeof", "static_assert", "decltype", "using", "typedef", "template",
    "NFS_THISCALL", "NFS_STDCALL", "NFS_FASTCALL", "NFS_REGPARM3",
    "__attribute__",
})


def _split_name(head: str) -> str | None:
    """Имя функции из головы объявления или определения."""
    depth = 0
    cut = None
    for i, ch in enumerate(head):
        if ch == "(" and depth == 0 and cut is None:
            cut = i
        if ch in "(<":
            depth += 1
        elif ch in ")>":
            depth -= 1
    if cut is None:
        return None
    prefix = head[:cut].rstrip()
    suffix = ""
    if prefix.endswith(">"):
        depth = 0
        start = None
        for index in range(len(prefix) - 1, -1, -1):
            if prefix[index] == ">":
                depth += 1
            elif prefix[index] == "<":
                depth -= 1
                if depth == 0:
                    start = index
                    break
        if start is None:
            return None
        suffix = re.sub(r"\s+", "", prefix[start:])
        prefix = prefix[:start].rstrip()
    found = _NAME.search(prefix)
    return None if found is None else found.group(1) + suffix


# Метка ассемблера за объявителем: `extern Rdata_X rdata_X __asm__("rdata_X");`
# в `selfboot/data/*/objects.h` (пункт 3, 1 октября 2026). Скобки метки
# `_HEAD` принимал за список параметров, и объект числился объявлением
# функции `__asm__` без определения -- две ложные сироты.
_ASM_LABEL = re.compile(r"\b(?:__asm__|asm)\s*\([^()]*\)")


def _blank_asm_labels(code: str) -> str:
    """Погасить метки `__asm__(...)` пробелами, не сдвигая смещений."""
    return _ASM_LABEL.sub(lambda m: " " * len(m.group(0)), code)




def _non_namespace_blocks(code: str, text: str, spaces: list, classes: list) -> list:
    """A callable head must be outside function/control/initializer bodies.

    Namespace and extern-C declaration blocks permit heads. Class members
    and friends need their own qualified-name/implicit-convention model and
    remain explicitly classified, rather than ordinary namespace functions.
    """
    allowed = {code.find("{", start, end) for start, end, _ in spaces}
    allowed.update(start for start, _, name in classes if name == "(анонимный)")
    allowed.update(m.end()-1 for m in re.finditer(r'extern\s*"C"\s*\{', text))
    class_starts = {start for start, _, name in classes if name != "(анонимный)"}
    stack = []
    forbidden = []
    for index, ch in enumerate(code):
        if ch == "{":
            stack.append(index)
        elif ch == "}" and stack:
            start = stack.pop()
            if start not in allowed:
                forbidden.append((start, index, "class" if start in class_starts else "body"))
    for start in stack:
        if start not in allowed:
            forbidden.append((start, len(code), "class" if start in class_starts else "body"))
    return forbidden

def _blank_preprocessor(code: str, evidence: dict, path: Path) -> str:
    """Blank the complete logical directive, including continued macro lines."""
    lines = code.splitlines(keepends=True)
    continued = False
    for index, line in enumerate(lines):
        directive = continued or line.lstrip().startswith("#")
        continued = directive and line.rstrip("\r\n").endswith("\\")
        if directive:
            evidence["preprocessor"].append(f"{path}:{index + 1}")
            lines[index] = re.sub(r"[^\n]", " ", line)
    return "".join(lines)


def _data_name_macros(paths: list[Path]) -> set[str]:
    """Recognize a proved name-preserving asm-labelled data declarator macro."""
    expansions: dict[str, set[bool]] = {}
    pattern = re.compile(r"^\s*#define\s+(\w+)\s*\(\s*(\w+)\s*\)\s+([^\n]*)", re.M)
    for path in paths:
        for match in pattern.finditer(path.read_text(errors="replace")):
            name, argument, replacement = match.groups()
            identity = re.fullmatch(re.escape(argument) +
                r"\s+(?:__asm__|asm)\s*\(\s*#\s*" + re.escape(argument) + r"\s*\)",
                replacement.strip()) is not None
            expansions.setdefault(name, set()).add(identity)
    return {name for name, shapes in expansions.items() if shapes == {True}}


def _data_head(head: str, name_macros: set[str]) -> str | None:
    # A pointer declarator's identifier is inside (*name), rather than being
    # the function's identifier followed by its parameter list. Maker() is
    # intentionally not matched by this data grammar.
    if re.fullmatch(r'.+?\(\s*(?:\w+\s*)?\*\s*\w+\s*\)\s*\([^()]*\)', head):
        return "FUNCTION_POINTER_OBJECT"
    for name in name_macros:
        if re.fullmatch(r"extern\s+[^()]+\b" + re.escape(name) + r"\(\s*\w+\s*\)", head):
            return "NAME_PRESERVING_DATA_MACRO"
    return None


def _template_before(code: str, position: int) -> str | None:
    match = re.search(r"\btemplate\s*<([^;{}]*)>\s*$", code[max(0, position-500):position])
    return None if match is None else " ".join(match.group(1).split())


def _parameter_shape(head: str, name: str) -> str:
    plain = _ATTRIBUTE.sub(" ", head)
    plain = re.sub(r"\[\[[^\]]*\]\]", " ", plain)
    # Only equality of unchanged parameter spelling is currently supported;
    # typename substitution and overload inference deliberately stay OPEN.
    base = name.split("<", 1)[0]
    suffix = plain[plain.index(base)+len(base):].strip()
    if suffix.startswith("<"):
        depth = 0
        for index, ch in enumerate(suffix):
            if ch == "<":
                depth += 1
            elif ch == ">":
                depth -= 1
                if depth == 0:
                    suffix = suffix[index+1:].strip()
                    break
    return re.sub(r"\s+", "", suffix)


def _function_asm_label(head: str, name: str) -> str | None:
    # Function heads may have nested NFS_ASM_CODE(...) in their label. The
    # pointer-data grammar is checked separately before reaching this helper.
    suffix = head[head.index(name.split("<", 1)[0])+len(name):]
    match = re.search(r"\b(?:__asm__|asm)\s*\((.*)\)\s*$", suffix, re.S)
    return None if match is None else match.group(1).strip()

def sources(root: Path) -> list[Path]:
    return sorted(root.rglob("*.cpp")) + sorted(root.rglob("*.h"))


def collect_details(paths: list[Path]) -> tuple[dict, dict, list[str], dict]:
    """Объявления, определения и головы, которые не разобрались."""
    decls: dict[str, dict[str, list[str]]] = {}
    defs: dict[str, dict[str, list[str]]] = {}
    unparsed: list[str] = []
    evidence = {"head_candidates": 0, "data": [], "asm_aliases": [],
                "preprocessor": [], "template_primaries": [],
                "specializations": [], "template_matches": [],
                "template_unresolved": [], "specialization_missing": [], "explicit_instantiations": [], "nonfunction_heads": [], "unsupported_class_heads": []}
    macro_names = _data_name_macros(paths)
    primary_records = []
    special_records = []

    for path in paths:
        text = path.read_text(encoding="utf-8", errors="replace")
        lexical = _blank_preprocessor(_blank(text), evidence, path)
        code = _blank_asm_labels(_blank_thunks(lexical))
        spaces, classes = _scopes(text)
        forbidden_blocks = _non_namespace_blocks(code, text, spaces, classes)

        for match in _HEAD.finditer(code):
            evidence["head_candidates"] += 1
            position = match.start()
            enclosing = [kind for start, end, kind in forbidden_blocks
                         if start < position < end]
            if enclosing:
                key = "unsupported_class_heads" if "class" in enclosing else "nonfunction_heads"
                evidence[key].append({"where": f"{path}:{code[:position].count(chr(10)) + 1}",
                    "kind": "CLASS_MEMBER_OR_FRIEND_OPEN" if key == "unsupported_class_heads"
                            else "FUNCTION_OR_CONTROL_BLOCK_STATEMENT"})
                continue
            head = " ".join(match.group(1).split())
            head = _LEADING_ATTRIBUTE.sub("", head)
            head = _LEADING_MARKER.sub("", head)
            head = _LEADING_ATTRIBUTE.sub("", head)
            # Голова, положенная генератором на ту же строку, что и
            # открывший её namespace (`namespace nfs::math {void X(..)`),
            # берёт его в себя: имя выходило коротким, покрытие
            # пространства -- пустым, и объявление считалось сиротой.
            # Префикс снимается, а позиция головы сдвигается за скобку.
            at = match.start()
            m = _HEAD_NAMESPACE.match(head)
            if m is not None:
                head = head[m.end():].lstrip()
                at += m.end()
            where = f"{path}:{code[:match.start()].count(chr(10)) + 1}"
            data_kind = _data_head(head, macro_names)
            if data_kind:
                evidence["data"].append({"where": where, "head": head,
                                         "kind": data_kind})
                continue
            if re.match(r"^template\s+(?!<)", head):
                evidence["explicit_instantiations"].append({"where": where,
                    "head": head, "convention": "|".join(sorted(set(
                        _CONVENTION.findall(head)))) or "cdecl",
                    "status": "EXPLICIT_INSTANTIATION; generic body/argument substitution not inferred"})
                continue
            if re.match(r"^(?:return|throw|break|continue|goto|case|else|do)\b", head) or \
                    re.search(r"\b(?:if|while|for|switch|catch)\s*\(", head):
                evidence["nonfunction_heads"].append({"where": where,
                    "kind": "CONTROL_FLOW_NOT_A_FUNCTION", "head": head})
                continue
            if not head or head.startswith("NFS_") or "template" in head \
                    or "operator" in head or _NOT_A_FUNCTION.match(head) \
                    or _INITIALISER.match(head):
                continue
            regparm = _REGPARM.match(head)
            # Атрибут разрывает голову не только спереди. `inline
            # __attribute__((always_inline)) void Register(` и `bool
            # __attribute__((naked)) CallCrossOriginal(` кладут его ПОСРЕДИ
            # головы, и первая скобка на нулевой глубине оказывается его
            # собственной: именем выходило `__attribute__`, то есть голова шла
            # в счётчик неразобранных. Пятнадцать таких было в `frontend/` и
            # две на стенде. `regparm` спрошен выше, пока атрибут ещё на месте.
            name = regparm.group(1) if regparm else _split_name(
                _ATTRIBUTE.sub(" ", head))
            if name is None:
                unparsed.append(where)
                continue
            where = f"{path}:{code[:match.start()].count(chr(10)) + 1}"
            if name in _NOT_A_NAME:
                unparsed.append(where)
                continue
            spelled = "::".join(_covering(at, spaces) + [name])
            convention = "NFS_REGPARM" if regparm else ("|".join(sorted(set(
                _CONVENTION.findall(head[:head.index(name.split("<", 1)[0])])))) or "cdecl")
            raw_head = text[match.start(1):match.end(1)]
            label = _function_asm_label(raw_head, name)
            if match.group(2) == ";" and label is not None:
                evidence["asm_aliases"].append({"name": spelled,
                    "convention": convention, "where": where,
                    "label_expression": label,
                    "status": "NECESSARY_LABEL_BOUNDARY_OPEN",
                    "ordinary_definition_inferred": False})
                continue
            template = _template_before(lexical, match.start())
            record = {"name": spelled, "convention": convention,
                      "where": where, "parameters": _parameter_shape(head, name),
                      "template": template}
            if template is not None and match.group(2) == ";" and "<" not in name:
                primary_records.append(record)
                evidence["template_primaries"].append(record)
            if "<" in name:
                special_records.append(record)
                evidence["specializations"].append(record)
            side = decls if match.group(2) == ";" else defs
            side.setdefault(spelled, {}).setdefault(convention, []).append(where)

        # Тело за переходником: соглашение стои́т в имени макроса.
        for match in _PRESERVE.finditer(text):
            convention = ("cdecl" if match.group(1) == "CDECL"
                          else "NFS_" + match.group(1))
            spelled = "::".join(
                _covering(match.start(), spaces) + [match.group(3)])
            defs.setdefault(spelled, {}).setdefault(convention, []).append(
                f"{path}:{text[:match.start()].count(chr(10)) + 1}")

        for match in _DEFINE_LOG.finditer(text):
            spelled = "::".join(
                _covering(match.start(), spaces) + [match.group(1)])
            defs.setdefault(spelled, {}).setdefault("cdecl", []).append(
                f"{path}:{text[:match.start()].count(chr(10)) + 1}")

    # Primary declaration constrains each proven concrete specialization;
    # it does not establish a definition for arbitrary template arguments.
    for primary in primary_records:
        concrete = [r for r in special_records
                    if r["name"].split("<", 1)[0] == primary["name"]
                    and r["name"] in defs]
        if not concrete:
            continue
        supported = [r for r in concrete
                     if r["parameters"] == primary["parameters"]]
        if len(supported) != len(concrete):
            evidence["template_unresolved"].append({"primary": primary,
                "reason": "PARAMETER_SUBSTITUTION_OR_OVERLOAD_UNPROVED",
                "specializations": concrete})
            continue
        places = decls[primary["name"]][primary["convention"]]
        places.remove(primary["where"])
        if not places:
            del decls[primary["name"]][primary["convention"]]
        if not decls[primary["name"]]:
            del decls[primary["name"]]
        for record in supported:
            decls.setdefault(record["name"], {}).setdefault(
                primary["convention"], []).append(primary["where"])
            evidence["template_matches"].append({"primary": primary,
                "specialization": record,
                "scope": "Exact known specialization convention only; arbitrary instantiations OPEN"})

    for record in special_records:
        if record["name"] in decls and record["name"] not in defs:
            evidence["specialization_missing"].append({"specialization": record,
                "reason": "NO_EXACT_DEFINITION; generic primary body is not silently substituted",
                "status": "OPEN"})

    for name in _UNDEFINED_ON_PURPOSE:
        decls.pop(name, None)
    return decls, defs, unparsed, evidence


def collect(paths: list[Path]) -> tuple[dict, dict, list[str]]:
    """Compatible ordinary-function result; classifications are in details."""
    declared, defined, unparsed, _ = collect_details(paths)
    return declared, defined, unparsed

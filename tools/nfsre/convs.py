"""Соглашение вызова по адресу против операнда `ret` цели.

Двадцать вторая проверка, заведённая после краха 5 сентября 2026. Граница
«наш код / чужой» проходит по вызовам, и каждый такой вызов мы объявляем
рукой. Число аргументов у него сверяет `make arity`, регистры — `make regs`,
ответ — `make retval`, живость входа — `make livein`. **Кто снимает стек, не
сверял никто.**

`0x004AEFE0` кончается на `ret 0x4` — снимает свой единственный аргумент сам.
`frontend/screenback.cpp` объявил его cdecl, потому что оригинал приходит туда
хвостовым переходом и рассуждение было «стек тот же». При обычном `call` это
уже не так: цель снимает слово, а следом его снимает и место вызова. `esp`
возвращается на четыре байта выше, и наш собственный `ret 0x4` уходит по
слову, которое вызывающий положил аргументом, — на 0x005632BD это `push 0xff`.
Игра падала исполнением по 0x000000FF через восемь секунд после запуска.

Молчат все проверки разом: `abi` сверяет операнд `ret` нашей подмены с
оригиналом — он верен с обеих сторон; `arity` сверяет число аргументов — один
и один; `livein` читает соглашение только чтобы ответить про регистры.

Правило простое и двустороннее. Оригинал с `ret N` при N > 0 снимает сам, и
объявление обязано нести `NFS_STDCALL`, `NFS_THISCALL`, `NFS_FASTCALL` или
`NFS_REGPARM3`. Оригинал с голым `ret` не снимает ничего, и `NFS_STDCALL` с
непустым списком аргументов на нём — та же ошибка с обратным знаком: место
вызова не уберёт за собой.

Имя типа разрешается ближайшим ПРЕДШЕСТВУЮЩИМ определением в том же файле, а
не последним в нём: `using Fn = ...` стои́т в каждой второй функции
`memory/heap.cpp` со своим телом, и последнее определение читало три верных
`NFS_THISCALL` как cdecl. Имя, объявленное в другом файле, берётся из общего
словаря — и только когда оно там одно на всё дерево.
"""

from __future__ import annotations

import re
from pathlib import Path

from . import abi as abimod
from . import cppsrc
from .cppsrc import strip_comments

CONVENTIONS = ("NFS_STDCALL", "NFS_THISCALL", "NFS_FASTCALL", "NFS_REGPARM3")

_CALL = re.compile(r"\b(?:OriginalAt|CodeAt|(Named))\s*<")

# Вызов по имени: `Named<Fn>(&::nfs::ns::Тело)` -- адрес тела в
# `NFS_BIND_CODE` (см. `cppsrc.NAMED_CALL`). Пока `_CALL` его не знал, пункт 2
# снял с проверки 18 847 вызовов из 47 039, и ответ остался «расхождений нет».
_NAMED_ADDRESS = re.compile(
    r"\A\s*\(\s*&\s*((?:::)?[A-Za-z_][\w:]*"
    r"(?:\s*<(?:[^<>]|<[^<>]*>)*>)?)\s*\)")

# Суффикс литерала — та же дыра, что однажды скрыла от `make livein` 3 200
# вызовов из 7 107. Здесь она скрывала 4 386 из 8 483, и в скрытой половине
# сидел разобранный выше крах.
_ADDRESS = re.compile(
    r"\A\s*\(\s*(0[xX][0-9a-fA-F]+[uUlL]*|[A-Za-z_]\w*)\s*\)")

_CONST = re.compile(
    r"\bconst(?:expr)?\s+"
    r"(?:unsigned(?:\s+int)?|::nfs::Address|nfs::Address|Address)\s+"
    r"([A-Za-z_]\w*)\s*=\s*(0[xX][0-9a-fA-F]+)[uUlL]*\s*;")

_USING = re.compile(r"\busing\s+([A-Za-z_]\w*)\s*=\s*([^;]+);")
_TYPEDEF = re.compile(
    r"\btypedef\s+([^;]+?)\s*\(\s*\*?\s*([A-Za-z_]\w*)\s*\)\s*\(([^;]*)\)\s*;")
# `typedef int NFS_REGPARM3 CompareFn(const char*, const char*);` -- тип
# ФУНКЦИИ, а не указателя на неё, и предыдущий образец его не ловит: там имя
# стои́т в скобках. Обе формы у нас пишутся, и одиннадцать вызовов
# `band83123c.cpp` стояли в счётчике «подпись не разобрана» только из-за
# второй. Пересечься образцы не могут: у указателя сразу за типом идёт `(`,
# а здесь скобок в типе нет по построению.
_TYPEDEF_FN = re.compile(
    r"\btypedef\s+([^;()]+?)\s+([A-Za-z_]\w*)\s*\(([^;]*)\)\s*;")

_PLAIN_NAME = re.compile(r"(?:[A-Za-z_]\w*::)*[A-Za-z_]\w*\Z")


def sources(root: Path) -> list[Path]:
    src = root / "src"
    if not src.is_dir():
        return []
    return sorted(list(src.rglob("*.cpp")) + list(src.rglob("*.h")))


def _balanced(text: str, start: int) -> tuple[str | None, int]:
    """Содержимое `<...>`, где `start` — индекс открывающей скобки."""
    depth = 0
    for index in range(start, len(text)):
        if text[index] == "<":
            depth += 1
        elif text[index] == ">":
            depth -= 1
            if depth == 0:
                return text[start + 1:index], index
    return None, start


# Голова объявления функции: всё до закрывающей скобки списка аргументов, с
# именем отдельной группой. Нужна ради `decltype(Имя)` — формы, которой
# подпись не пишется заново, а берётся у уже написанного объявления цели.
# Соглашение у GCC/i386 часть типа функции, поэтому `decltype` несёт и его, а
# разбор, читающий только текст скобок `CodeAt<...>`, видел там cdecl и
# объявлял расхождением каждое такое место (87 штук 19 сентября 2026).
# Якоря на начало строки тут быть не может: тип возврата у нас переносится
# на свою строку (`unsigned long long NFS_FASTCALL` / `Hash64Buffer(...)`), и
# с якорем головой становилось одно имя без типа -- то есть объявление
# пропадало, а вместе с ним соглашение.
_FUNC_HEAD = re.compile(
    r"(?:[;{}\n]|\A)\s*((?:[A-Za-z_~][\w:<>,\*&\s]{0,120}?)\b([A-Za-z_]\w*)"
    r"\s*\([^;{}]*\))\s*(?:;|\{)")

# Атрибут в голове, написанный голым `__attribute__((...))`, обрывал совпадение
# на своих скобках, и голова выпадала из словаря целиком -- сто девятнадцать
# голов на 20 сентября 2026. Тринадцать из них несут НАСТОЯЩЕЕ соглашение:
# `regparm(1)` и `regparm(2)` у GCC/i386 кладут первый (и второй) аргумент в
# регистр, то есть ровно то, о чём спрашивает `make livein`. Видно это было
# счётчиком «псевдоним не разрешён»: четыре `decltype(::nfs::hash::Hash64Buffer)`
# не раскрывались ни во что, и проверка про эти цели вопроса не задавала.
#
# Атрибут заменяется на токен ТОЙ ЖЕ ДЛИНЫ, а не выбрасывается: смещения в
# файле считают `_scopes`, и сдвиг переселил бы голову в чужой namespace.
# Соглашение при этом остаётся в тексте головы -- `livein` читает его оттуда.
_ATTRIBUTE = re.compile(r"__attribute__\s*\(\((?:[^()]|\([^()]*\))*\)\)")
_REGPARM_ATTR = re.compile(r"\Aregparm\s*\(\s*([123])\s*\)\Z")


def _normalize_attributes(text: str) -> str:
    """`__attribute__((...))` -> токен той же длины, соглашение сохраняя."""
    def replace(match: re.Match[str]) -> str:
        inside = match.group(0)
        inside = inside[inside.index("((") + 2:inside.rindex("))")].strip()
        token = ""
        regparm = _REGPARM_ATTR.match(inside)
        if regparm:
            token = "NFS_REGPARM" + regparm.group(1)
        elif inside in ("thiscall", "stdcall", "fastcall"):
            token = "NFS_" + inside.upper()
        return token.ljust(len(match.group(0)))
    return _ATTRIBUTE.sub(replace, text)

_DECLTYPE = re.compile(r"\Adecltype\s*\(\s*([:\w]+)\s*\)\Z")


_NAMESPACE = re.compile(r"\bnamespace\s+([\w:]+)\s*\{")


def _scopes(text: str) -> list[tuple[int, int, str]]:
    """(начало, конец, namespace-путь) для каждого блока namespace."""
    out: list[tuple[int, int, str]] = []
    for match in _NAMESPACE.finditer(text):
        depth = 0
        for index in range(match.end() - 1, len(text)):
            if text[index] == "{":
                depth += 1
            elif text[index] == "}":
                depth -= 1
                if depth == 0:
                    out.append((match.end(), index, match.group(1)))
                    break
    return out


def _scope_path(scopes: list[tuple[int, int, str]], at: int) -> str:
    """Полный namespace-путь позиции: тёзка в чужом namespace -- чужая функция."""
    names = [name for start, end, name in scopes if start <= at <= end]
    return "::".join(names)


def declared_functions(paths: list[Path]) -> dict[str, str]:
    """Полное имя функции -> её объявление, когда соглашение у голов одно.

    Ключ полный намеренно: `inline void EraseRange(...)` в
    `array/releasecollectionkey.cpp` -- своя функция своего файла, и по
    короткому имени она сливалась с `nfs::stl::EraseRange`, чьи девять голов
    все до одной `NFS_THISCALL`. Набор соглашений становился двухэлементным,
    и имя выпадало из словаря целиком.
    """
    seen: dict[str, set[str]] = {}
    heads: dict[str, str] = {}
    for path in paths:
        text = _normalize_attributes(strip_comments(path.read_text()))
        scopes = _scopes(text)
        for match in _FUNC_HEAD.finditer(text):
            head, short = match.group(1), match.group(2)
            scope = _scope_path(scopes, match.start())
            name = (scope + "::" + short) if scope else short
            # Вызов, а не объявление: `return ::nfs::unknown::Foo(a, b);`
            # кончается точно так же, а соглашения не несёт -- и одна такая
            # строка обнуляла имя для всего дерева, потому что набор
            # соглашений становился двухэлементным.
            prefix = head[:head.index(short)].strip()
            if not prefix or prefix.endswith("::"):
                continue
            if any(token in prefix for token in ("return", "=", ",", "(")):
                continue
            seen.setdefault(name, set()).add(convention(head) or "")
            if convention(head) is not None or name not in heads:
                heads[name] = head
    out = {name: heads[name]
           for name, conventions in seen.items() if len(conventions) == 1}
    # Короткое имя ключом -- запасной путь: `decltype(HashString)` рядом с
    # телом namespace не называет. Кладётся только когда короткое имя во всём
    # дереве не спорит само с собой; спорящее тёзками разрешать нечем, и
    # честнее отдать его в счётчик «псевдоним не разрешён».
    short_conventions: dict[str, set[str]] = {}
    for name, conventions in seen.items():
        short = name.split("::")[-1]
        short_conventions.setdefault(short, set()).update(conventions)
    for name, head in list(out.items()):
        short = name.split("::")[-1]
        if short not in out and len(short_conventions[short]) == 1:
            out[short] = head
    return out


def foreign_types(paths: list[Path]) -> dict[str, str]:
    """Имена типов, у которых на всё дерево ровно одно тело."""
    seen: dict[str, set[str]] = {}
    for path in paths:
        text = strip_comments(path.read_text())
        for match in _USING.finditer(text):
            seen.setdefault(match.group(1), set()).add(match.group(2).strip())
    return {name: next(iter(bodies))
            for name, bodies in seen.items() if len(bodies) == 1}


def sites(path: Path, foreign: dict[str, str],
          instantiations: dict | None = None,
          functions: dict[str, str] | None = None,
          bodies: dict[str, list[int]] | None = None) -> tuple[list, int]:
    """(строка, адрес, тело сигнатуры) для каждого вызова по адресу.

    Имя вместо литерала раскрывается двумя способами: константой того же
    файла и нетиповым параметром шаблона, чьи значения даёт `NFS_BIND_CODE`.
    Второго не было до 7 сентября 2026, и вместе с ним из проверки выпадали
    все шаблоны-переходники: у `Target` адрес есть, просто он не написан
    цифрами.
    """
    text = strip_comments(path.read_text())
    resolve = cppsrc.name_resolver(text, instantiations or {})
    named = cppsrc.named_resolver(text, bodies or {})

    declared: list[tuple[int, str, str]] = []
    for match in _USING.finditer(text):
        declared.append((match.start(), match.group(1), match.group(2)))
    for match in _TYPEDEF.finditer(text):
        declared.append((match.start(), match.group(2),
                         match.group(1) + " (" + match.group(3) + ")"))
    for match in _TYPEDEF_FN.finditer(text):
        declared.append((match.start(), match.group(2),
                         match.group(1) + " (" + match.group(3) + ")"))
    declared.sort()

    out: list[tuple[int, int, str]] = []
    unresolved = 0
    for match in _CALL.finditer(text):
        signature, close = _balanced(text, match.end() - 1)
        if signature is None:
            continue
        if match.group(1):
            address = _NAMED_ADDRESS.match(text[close + 1:])
            if address is None:
                continue
            values = named(address.group(1), match.start())
        else:
            address = _ADDRESS.match(text[close + 1:])
            if address is None:
                continue
            token = address.group(1)
            values = ([int(token.rstrip("uUlL"), 16)]
                      if token.lower().startswith("0x")
                      else resolve(token, match.start()))
        if not values:  # переменная времени выполнения, а не адрес
            continue

        body = signature.strip()
        expanded = _expand_decltype(body, match.start(), declared,
                                    foreign, functions or {})
        if expanded is not None:
            body = expanded
        elif _PLAIN_NAME.fullmatch(body):
            name = body.split("::")[-1]
            found = ""
            for position, key, value_text in declared:
                if key == name and position < match.start():
                    found = value_text
            body = found or foreign.get(name, "")
            if not body:
                unresolved += 1
                continue

        line = text.count("\n", 0, match.start()) + 1
        for value in values:
            out.append((line, value, body))
    return out, unresolved


def _expand_decltype(body: str, at: int,
                     declared: list[tuple[int, str, str]],
                     foreign: dict[str, str],
                     functions: dict[str, str]) -> str | None:
    """Подпись, записанную через `decltype`, взять у объявления цели.

    Само `decltype(::nfs::Foo)` соглашения в тексте не несёт -- его несёт
    объявление `Foo`, и там оно написано макросом. Раскрывается и псевдоним
    поверх `decltype`: `using FooFn = decltype(::nfs::Foo);`, форма, которой
    правится `make byname`.
    """
    target = body.strip()
    if _PLAIN_NAME.fullmatch(target):
        name = target.split("::")[-1]
        found = ""
        for position, key, value_text in declared:
            if key == name and position < at:
                found = value_text
        target = (found or foreign.get(name, "")).strip()
        if not target:
            return None
    match = _DECLTYPE.match(target)
    if match is None:
        return None
    # Полное имя сперва, короткое -- запасным: `decltype(::nfs::stl::Foo)`
    # называет namespace сам, а `decltype(Foo)` рядом с телом -- нет.
    full = match.group(1).lstrip(":")
    return functions.get(full) or functions.get(full.split("::")[-1])


def convention(body: str) -> str | None:
    return next((name for name in CONVENTIONS if name in body), None)


def has_arguments(body: str) -> bool:
    open_at = body.find("(")
    close_at = body.rfind(")")
    if open_at < 0 or close_at <= open_at:
        return False
    inside = body[open_at + 1:close_at].strip()
    return bool(inside) and inside != "void"


def load_baseline(path: Path) -> set[tuple[int, str]]:
    out: set[tuple[int, str]] = set()
    if not path.exists():
        return out
    for line in path.read_text().splitlines():
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        parts = line.split()
        if len(parts) >= 2:
            out.add((int(parts[0], 16), parts[1]))
    return out


def mismatch(binary, address: int, end: int, body: str, bounds) -> str | None:
    """Расхождение соглашения, если оно есть."""
    rets = abimod.original_ret(binary, address, end, bounds)
    if not rets:
        return None
    taken = max(rets)
    name = convention(body)
    if taken > 0 and name is None:
        return f"оригинал `ret 0x{taken:x}`, объявлен cdecl"
    if taken == 0 and name == "NFS_STDCALL" and has_arguments(body):
        return "оригинал `ret` голый, объявлен NFS_STDCALL с аргументами"
    return None

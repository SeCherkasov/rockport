"""Чтение наших исходников: то, что должно видеть только код.

Проверки ищут в `src/` то, что мы написали: `NFS_BIND_CODE`, `OriginalAt<…>`,
подписи, соглашения. Ищут они регулярками по тексту файла, а текст файла — это
не только код: в этом проекте комментарий длиннее кода и полон тех же
конструкций, потому что в нём и разбирается, почему подмена стоит здесь и
зовётся так.

`make livein` на этом и попался: счётчик «псевдоним не разрешён» держался на
четырёх, и все четыре оказались фразами из комментариев — «reaches the address
with OriginalAt<DtorFn>(0x00790750)». Пятое такое упоминание раскрылось в
настоящий тип и ушло в проверяемые как живой вызов, которого в коде нет.

Комментарии гасятся пробелами, а не выбрасываются: смещения внутри файла
должны остаться прежними. От них зависит и выбор ближайшего предшествующего
`using`, и номер строки в сообщении.
"""

from __future__ import annotations


def strip_comments(text: str) -> str:
    """Заменить комментарии пробелами, сохранив длину и переводы строк."""
    out, i, n = [], 0, len(text)
    while i < n:
        if text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            out.append(" " * (j - i))
            i = j
        elif text.startswith("/*", i):
            j = text.find("*/", i)
            j = n if j < 0 else j + 2
            out.append("".join(c if c == "\n" else " " for c in text[i:j]))
            i = j
        else:
            out.append(text[i])
            i += 1
    return "".join(out)


# --------------------------------------------------------------------------
# Адрес, названный именем.
#
# Вызов оригинала по адресу пишется у нас двумя записями — `OriginalAt` и
# `CodeAt`, — и все четыре проверки границы (`abi`, `arity`, `convs`,
# `livein`) ищут его регулярной, требующей шестнадцатеричного литерала.
# Литералом он написан не всегда: 443 места на 7 сентября 2026 называют
# адрес именем, и это ровно та же дыра, что однажды скрыла от `livein`
# 3 200 вызовов из 7 107 суффиксом литерала — ответ выглядит как
# «расхождений нет», а не как «часть я не смотрел».
#
# Имя бывает двух родов, и раскрываются они по-разному.
#
# **Константа файла** — `constexpr unsigned kMeasure = 0x005e5330u;` рядом с
# местом вызова. Её раскрывает `abi` с 6 сентября 2026; здесь тот же разбор,
# вынесенный в общее место, чтобы следующая проверка не наследовала дыру
# заново.
#
# **Нетиповой параметр шаблона** — `template <unsigned Target> … OriginalAt<
# Fn>(Target)`. Значение у него не одно: их столько, сколько инстанцирований,
# и берутся они из `NFS_BIND_CODE(0x…, Tpl<0x…, 0x…>)`. Это и есть тот набор,
# который в игре исполняется, — шаблон, ни разу не подменённый, в код модуля
# не попадает вовсе. Так написано 135 мест одного лишь имени `Target`, и
# 122 из них звали `OriginalAt` по адресу, который мы сами подменили.
#
# Тело шаблона берётся счётом скобок от его головы, а не «до следующего
# шаблона»: иначе имя параметра, случайно совпавшее с именем переменной в
# функции ниже, раскрылось бы в адрес, которого у неё нет.

import re

_ADDRESS_CONST = re.compile(
    r"\bconst(?:expr)?\s+"
    r"(?:unsigned(?:\s+int)?|::nfs::Address|nfs::Address|Address)\s+"
    r"([A-Za-z_]\w*)\s*=\s*(0[xX][0-9a-fA-F]+)[uUlL]*\s*;")

# Шапка шаблона и голова определения сразу за ней. Тип возврата бывает с
# пространством имён, ссылкой и вложенным шаблоном, поэтому он берётся
# набором знаков, а не именем.
_TEMPLATE_HEAD = re.compile(
    r"\btemplate\s*<([^<>]*)>\s*"
    r"((?:[\w:*&\s]|<[^<>]*>)*?)\b([A-Za-z_]\w*)\s*\(", re.S)

# Нетиповой параметр: тип и имя. Типовой (`class T`, `typename T`) адресом не
# бывает и в разбор не идёт.
_NON_TYPE_PARAM = re.compile(
    r"^\s*(?:unsigned(?:\s+int)?|int|long|::nfs::Address|nfs::Address|Address)"
    r"\s+([A-Za-z_]\w*)\s*$")

_REPLACE_TEMPLATE = re.compile(
    r"NFS_BIND_CODE\s*\(\s*(0[xX][0-9a-fA-F]+)\s*,\s*"
    r"\(?\s*([\w:]+)\s*<(.*?)>\s*\)?\s*\)\s*;", re.S)


# Инстанцирование в теле функции: имя, за ним список аргументов, первым из
# которых стои́т шестнадцатеричный литерал. Требование к первому аргументу и
# отделяет адресный шаблон от обычного (`At<unsigned>`, `std::pair<a, b>`):
# без него в набор попали бы типы, а `split_template_args` вернул бы их же.
_BODY_TEMPLATE = re.compile(
    r"\b([A-Za-z_][\w:]*)\s*<\s*"
    r"(0[xX][0-9a-fA-F]+[uUlL]*(?:\s*,[^<>;{}]*?)?)\s*>")


def split_template_args(text: str) -> list[str]:
    """Разрезать список аргументов по запятым верхнего уровня."""
    out, depth, start = [], 0, 0
    for i, ch in enumerate(text):
        if ch in "<([":
            depth += 1
        elif ch in ">)]":
            depth -= 1
        elif ch == "," and depth == 0:
            out.append(text[start:i].strip())
            start = i + 1
    tail = text[start:].strip()
    if tail:
        out.append(tail)
    return out


def template_instantiations(texts) -> dict[str, list[list[str]]]:
    """Полное имя шаблона -> список списков аргументов, по `NFS_BIND_CODE`.

    Ключ полный, а не короткий, и это не педантизм. `DestroyThenFree` есть и
    в `nfs::shape4` (`dead/callglobalvirtual.cpp`), и в `nfs::msvc`
    (`msvc/tiny9.cpp`), и второй параметр значит у них разное: у первого это
    адрес освободителя, у второго -- размер блока. Сложенные по короткому
    имени, они давали `Free -> 0xc, 0x1c, 0x44` -- смещения вместо адресов,
    уходившие в счётчик «нет тела в базе», -- и `Destroy -> десять адресов`,
    из которых шесть чужие: такое место проверялось подписью соседа, а не
    своей. Все инстанцирования в дереве записаны полным именем, так что
    ключ ничего не теряет.
    """
    out: dict[str, list[list[str]]] = {}
    for text in texts:
        spans = namespace_spans(text)
        covered = []
        for m in _REPLACE_TEMPLATE.finditer(text):
            out.setdefault(m.group(2), []).append(split_template_args(m.group(3)))
            covered.append(m.span())
        # Инстанцирование, написанное не в `NFS_BIND_CODE`, а в теле обычной
        # функции. Без него `DestroyMember<0x893574, 0x44df50, 0x8934e4>`
        # из `msvc/dtorbase.cpp` не давал ни одного значения параметру
        # `Member`, и `OriginalAt<MemberDtorFn>(Member)` -- вызов четырёх
        # разных адресов -- не видели ни `abi`, ни `arity`, ни `convs`, ни
        # `livein`. Тот же класс слепоты, что и у самого параметра шаблона,
        # закрытого 7 сентября 2026, только на шаг дальше: подмену несёт
        # именованная обёртка, а шаблон стои́т внутри неё.
        #
        # Ограничение «только из `NFS_BIND_CODE`» стояло здесь ради того, чтобы
        # не считать набор, которого в модуле нет. Обёртка в модуль попадает
        # ровно так же, как и прямая подмена, поэтому её инстанцирование в
        # набор входит по тому же праву.
        for m in _BODY_TEMPLATE.finditer(text):
            if any(a <= m.start() < b for a, b in covered):
                continue
            name = m.group(1)
            if "::" not in name:
                space = namespace_at(spans, m.start())
                if space:
                    name = f"{space}::{name}"
            out.setdefault(name, []).append(split_template_args(m.group(2)))
    return out


_NAMESPACE = re.compile(r"\bnamespace\s+([A-Za-z_][\w:]*)\s*\{")


def namespace_spans(text: str) -> list[tuple[int, int, str]]:
    """(начало тела, конец тела, имя) для каждого `namespace X {` файла.

    Нужны, чтобы связать шаблон с его собственными инстанцированиями: имя
    шаблона в теле короткое, а ключ инстанцирования полный. Спрашивать надо
    то пространство, внутри которого шаблон СТОИ́Т, а не любое объявленное в
    файле: `msvc/tiny9.cpp` открывает и `nfs::stl`, и `nfs::msvc`, и выбор
    «первое подошедшее» был бы выбором наугад.
    """
    out = []
    for m in _NAMESPACE.finditer(text):
        out.append((m.end() - 1, _body_end(text, m.end() - 1), m.group(1)))
    return out


def namespace_at(spans, offset: int) -> str:
    """Полное имя пространства, в котором лежит `offset`.

    Вложенные складываются через `::` снаружи внутрь, ровно как их пишет
    компилятор: `namespace nfs::msvc { namespace tiny9detail {` даёт
    `nfs::msvc::tiny9detail`.
    """
    chain = [name for start, end, name in sorted(spans)
             if start <= offset < end]
    return "::".join(chain)


def _body_end(text: str, head_end: int) -> int:
    """Конец тела, считая скобки от первой `{` за головой шаблона."""
    i = text.find("{", head_end)
    if i < 0:
        return head_end
    depth = 0
    while i < len(text):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return i + 1
        i += 1
    return len(text)


def template_regions(text: str) -> list[tuple[int, int, str, list[str]]]:
    """(начало тела, конец тела, имя шаблона, нетиповые параметры по порядку).

    Параметры возвращаются полным списком, с `None` на месте типовых: индекс
    в нём и есть позиция аргумента в инстанцировании.
    """
    out = []
    for m in _TEMPLATE_HEAD.finditer(text):
        params: list[str | None] = []
        for part in split_template_args(m.group(1)):
            got = _NON_TYPE_PARAM.match(part)
            params.append(got.group(1) if got else None)
        out.append((m.start(), _body_end(text, m.end()), m.group(3), params))
    return out


def name_resolver(text: str, instantiations: dict[str, list[list[str]]]):
    """Вернуть `resolve(имя, смещение) -> [адрес, …]` для одного файла.

    Пустой список значит «имя адресом не является»: `self`, `record`, `node`
    — переменные времени выполнения, и адреса у них нет ни статически, ни по
    существу. Такое место пропускается молча, а не считается долгом.
    """
    known = {name: int(value, 16)
             for name, value in _ADDRESS_CONST.findall(text)}
    regions = template_regions(text)
    spaces = namespace_spans(text)

    def _args_of(template: str, at: int):
        """Инстанцирования ИМЕННО этого шаблона, а не тёзки из чужого файла.

        Ключ у инстанцирований полный, имя в теле -- короткое; связывает их
        пространство, внутри которого шаблон объявлен. Тёзка без совпадения
        по нему берётся только когда он один на всё дерево: два тёзки, ни
        один из которых не лежит здесь, -- повод промолчать, а не выбрать
        наугад.
        """
        space = namespace_at(spaces, at)
        while space:
            key = f"{space}::{template}"
            if key in instantiations:
                return instantiations[key]
            space = space.rsplit("::", 1)[0] if "::" in space else ""
        same = [k for k in instantiations
                if k.rsplit("::", 1)[-1] == template]
        if len(same) == 1:
            return instantiations[same[0]]
        return ()

    def resolve(name: str, offset: int) -> list[int]:
        if name in known:
            return [known[name]]
        out: set[int] = set()
        for start, end, template, params in regions:
            if not (start <= offset < end) or name not in params:
                continue
            index = params.index(name)
            for args in _args_of(template, start):
                if index >= len(args):
                    continue
                arg = args[index].strip().rstrip("uUlL")
                if re.fullmatch(r"0[xX][0-9a-fA-F]+", arg):
                    out.add(int(arg, 16))
        return sorted(out)

    return resolve


_INSTANTIATIONS: dict[str, dict[str, list[list[str]]]] = {}


def instantiations(src) -> dict[str, list[list[str]]]:
    """Инстанцирования шаблонов всего дерева, посчитанные один раз.

    Спрашивают их четыре проверки границы порознь, а обход `src/` стоит
    секунды; ключ — путь к дереву.
    """
    from pathlib import Path
    src = Path(src)
    key = str(src)
    if key not in _INSTANTIATIONS:
        texts = []
        for path in sorted(list(src.rglob("*.cpp")) + list(src.rglob("*.h"))):
            texts.append(strip_comments(
                path.read_text(encoding="utf-8", errors="replace")))
        _INSTANTIATIONS[key] = template_instantiations(texts)
    return _INSTANTIATIONS[key]


# --------------------------------------------------------------------------
# Вызов по имени.
#
# Там, где у адреса есть наше тело, вызов пишется не `CodeAt<Fn>(0x…)(…)`, а
# `::nfs::Named<Fn>(&::nfs::ns::Тело)(…)` (`src/core/original.h`): в exe это
# прямой `call` на тело, а подпись `Fn` компилятор сверяет с типом тела.
# Сверяет он её с НАШИМ телом, а не с оригиналом, так что вопросы проверок
# границы -- сколько слов снимает оригинал, какие регистры он читает, чьё
# соглашение -- к такому месту те же, что к `CodeAt`. Адрес у него --
# адрес, под которым тело стоит в `NFS_BIND_CODE`.
#
# Пока разбор знал только `CodeAt`/`OriginalAt`, пункт 2 (переписавший
# 19 195 мест) молча снял с `arity`, `convs` и `livein` около 40 % их
# знаменателя: ответ оставался «расхождений нет», а смотрели они меньше.

# Подпись -- как у `_ORIGINAL_AT` в livein: имя псевдонима или подпись без
# вложенных угловых скобок. Имя тела -- с `::` в начале или без, со списком
# шаблонных аргументов (один уровень вложенности).
NAMED_CALL = re.compile(
    r"\bNamed\s*<([^<>]*?)>"
    r"\s*\(\s*&\s*((?:::)?[A-Za-z_][\w:]*"
    r"(?:\s*<(?:[^<>]|<[^<>]*>)*>)?)\s*\)",
    re.S)

_REPLACE_ANY = re.compile(
    r"NFS_BIND_CODE\s*\(\s*(0[xX][0-9a-fA-F]+)[uUlL]*\s*,\s*"
    r"(\(\s*)?((?:::)?[A-Za-z_][\w:]*(?:\s*<(?:[^<>]|<[^<>]*>)*>)?)\s*\)?\s*\)",
    re.S)

_LITERAL = re.compile(r"\b0[xX]([0-9a-fA-F]+)[uUlL]*\b|\b([0-9]+)[uUlL]+\b")


def normalize_body_name(name: str) -> str:
    """Имя тела без `::` в начале, пробелов и суффиксов литералов.

    `NFS_BIND_CODE(0x…, (nfs::x::T<0x10u, 2>))` и `&::nfs::x::T<0x10, 2>` --
    одно тело; сравнивается приведённое написание.
    """
    name = name.strip()
    if name.startswith("::"):
        name = name[2:]

    def literal(m: re.Match) -> str:
        if m.group(1) is not None:
            return hex(int(m.group(1), 16))
        return m.group(2)
    name = _LITERAL.sub(literal, name)
    return re.sub(r"\s+", "", name)


_BODIES: dict[str, dict[str, list[int]]] = {}


def replaced_bodies(src) -> dict[str, list[int]]:
    """Полное имя тела -> адреса, под которыми оно стоит в `NFS_BIND_CODE`.

    Имя, записанное в `NFS_BIND_CODE` без `nfs::`, достраивается пространством,
    внутри которого стоит сама запись. Тело, поставленное на несколько
    адресов, даёт их все; какой из них спрашивать у места вызова, решает
    `named_resolver`.
    """
    from pathlib import Path
    src = Path(src)
    key = str(src)
    if key not in _BODIES:
        out: dict[str, set[int]] = {}
        for path in sorted(list(src.rglob("*.cpp")) + list(src.rglob("*.h"))):
            text = strip_comments(
                path.read_text(encoding="utf-8", errors="replace"))
            if "NFS_BIND_CODE" not in text:
                continue
            spans = None
            for m in _REPLACE_ANY.finditer(text):
                name = normalize_body_name(m.group(3))
                if not name.startswith("nfs::") and not m.group(3).strip().startswith("::"):
                    if spans is None:
                        spans = namespace_spans(text)
                    space = namespace_at(spans, m.start())
                    if space:
                        name = f"{space}::{name}"
                out.setdefault(name, set()).add(int(m.group(1), 16))
        _BODIES[key] = {name: sorted(v) for name, v in out.items()}
    return _BODIES[key]


def named_resolver(text: str, bodies: dict[str, list[int]]):
    """Вернуть `resolve(имя, смещение) -> [адрес]` для вызовов по имени.

    Имя с `::` в начале ищется как есть. Без него -- от пространства, в
    котором стоит вызов, наружу, как ищет компилятор. Пустой список -- имя
    не подменённого тела: у него нет адреса оригинала, и вопроса к границе
    нет.

    Тело на нескольких адресах (1 179 тел на пункт 2: копии MSVC, которые
    `twins` сверил разбором, -- `PointBothAtSelf` стоит на двадцати четырёх)
    отвечает ОДНИМ адресом, наименьшим. Какой из копий место вызова звало до
    пункта 2, в тексте больше не записано; спрашивать все значило бы
    умножить место вызова на число копий -- и знаменатель, и долг «подпись
    не разобрана» (у `arity` 1 229 -> 8 390), не прибавив ни одного вопроса:
    копии одинаковы по построению, а против каждого своего адреса тело
    сверяет сторона подмен (`abi` -- операнд `ret`, `livein` -- регистры,
    по каждому `NFS_BIND_CODE`).
    """
    spans = None

    def first(got) -> list[int]:
        return [min(got)] if got else []

    def resolve(name: str, offset: int) -> list[int]:
        nonlocal spans
        written = name.strip()
        norm = normalize_body_name(written)
        if written.startswith("::"):
            return first(bodies.get(norm))
        if spans is None:
            spans = namespace_spans(text)
        space = namespace_at(spans, offset)
        while space:
            got = bodies.get(f"{space}::{norm}")
            if got:
                return first(got)
            space = space.rsplit("::", 1)[0] if "::" in space else ""
        return first(bodies.get(norm))

    return resolve

"""Одно поле, прочитанное и записанное разными типами.

Девятнадцатая проверка, заведённая 2 сентября 2026, и третья после `decls` и
`polarity`, которая смотрит не на границу с игрой, а внутрь нашего кода.
Смотрит она на то, чего нет ни в оригинале, ни в наших рассуждениях о нём:
на правило языка, которым мы пользуемся для записи прочитанного.

Оригинал типов не знает: `mov DWORD PTR [ecx+0xd0],edx` кладёт четыре байта, и
следующая инструкция читает их же как вещественное. Мы пишем то же самое двумя
разными шаблонами — `At<unsigned>(self, 0xd0) = 0;` и `At<float>(self, 0xd0)`,
— и это уже не одна и та же переменная, а два доступа разных типов по одному
адресу. Строгий алиасинг разрешает компилятору считать, что они не пересекаются,
и при -O3 GCC этим пользуется: чтение оставляет значение, прочитанное ДО записи.

Молчат все восемнадцать предыдущих проверок и сам компилятор. Операнд `ret`
сходится, адреса сходятся, набор регистров сходится, границы записи сходятся —
расходится только ответ, и то не всегда. Нашлось это стендом: `SettleSmallValue`
(`0x0068e2e0`) отвечала 2 там, где оригинал отвечает 1, потому что зануление
поля `+0xd0` было написано словом, а сравнение ниже читало то же поле числом.

Лечится `::nfs::StoreWord` из `src/core/field.h`: он кладёт те же четыре байта
через `memcpy`, то есть копированием байтов объекта, а не доступом через тип, —
и всякое чтение ниже обязано его увидеть. Биты при этом ложатся ровно те же;
меняется только право компилятора их не заметить.

Ищется по тексту: тело режется по колонке 0, внутри собираются обращения вида
`At<T>(база, смещение)` и `Global<T>(адрес)`. Пара берётся, когда по одному
месту стои́т запись одним видом, а ниже по тексту — чтение другим, и виды
различаются целым и вещественным. Между ними не должно быть `return` на уровне
записи или выше: до такого чтения по этому пути не дойти.

Смещение бывает не числом, а выражением, и 6 сентября 2026 это перестало быть
слепым пятном. Прежде `At<float>(lowest, part * 4)` в разбор не шёл вовсе:
регулярка требовала литерала, и заодно спотыкалась о суффикс — `0xb4u` не
совпадал ни разу, ровно как суффикс прятал вызовы по адресу от `make livein`.
За этим сидели пятнадцать настоящих пар, все закрытые `StoreWord`, и среди них
`ConstructDefaults_476870`, которая зануляет `+0xb4` словом и девятью строками
ниже читает его вещественным.

Ответ разложен теперь на два счёта, и смешивать их нельзя.

**Точные пары** — те, где место у обоих обращений одно и то же: два литеральных
смещения либо два одинаковых выражения. Параметр шаблона тоже точен: тело
разбирается столько раз, сколько у него инстанцирований, и каждый раз со своими
числами. Привязка берётся целиком, а не по параметру порознь, — иначе `Previous`
одного инстанцирования сходится на одном месте с `Low` другого, чего в одном
теле не бывает никогда.

**Грубые пары** — те, где смещение у одной стороны посчитано. Индекс разбору
неизвестен, поэтому такое обращение задевает любое поле своей базы, и пара
собирается по одной лишь базе. Гасится это тем, что о посчитанном смещении
всё-таки известно, и известно немало:

- **параметры шаблона** подставляются числами до всякого разбора границ, и
  выражение из одних чисел сворачивается в место (`List + 0x8` при `List` в
  0x200c — это 0x2014, а не джокер);
- **локальные неизменяемые величины** разворачиваются в свои выражения, и
  целиком (`slot`), и внутри выражения (`band + 0x04`);
- **постоянное слагаемое** — нижняя граница: `0x48u + count * 4u` ниже `0x48`
  не достаёт никогда, потому что индекс неотрицателен;
- **шаг** — числовой сомножитель любого слагаемого, не только `имя*K`:
  `(record[0] + 1u) * 0x54u` кратно 0x54 при любом байте;
- **заголовок счётного цикла** даёт и верхнюю границу. Считается она
  подстановкой счётчика в само выражение на трёх значениях, а не образцом:
  выражение из счётчика, сложений и умножений растёт вместе с ним, и никакая
  его форма разбор не роняет;
- **выбор из чисел**: `onFirst ? 0x4cu : 0x4eu` достаёт ровно до двух полей.

Остаток разбирается руками и печатается числом; `--coarse` печатает его
списком.

Ради чего это заведено, видно на контрасте: `BoundPointArray` (`0x00767180`)
кладёт шесть часовых `At<unsigned>` по литеральным смещениям и сужает их ниже
циклом как `At<float>(lowest, part * 4)`. GCC при -O3 счёл, что вещественное
чтение записи слова не видит, выбросил все шесть, и границы собрались из заливки
блока. Нашёл это стенд; проверка молчала. Верни ту запись обратно — и она
печатает обе пары, и обе **грубые**: точных у неё нет ни одной. Отсюда правило
чтения ответа: настоящая находка этого вида приходит именно сюда, и грубый
список надо разбирать, а не пересчитывать.

Чего проверка не видит:

- **порядок по потоку управления**. Считается порядок в тексте, а не на пути
  исполнения. Оттого возможны и мнимые пары (запись и чтение в разных ветвях
  одного `if`), и пропуски (чтение в цикле ВЫШЕ записи, которая случится на
  следующем витке);
- **разные имена одной базы**. `At<unsigned>(self, 8)` и `At<float>(other, 8)`
  при `other == self` — одно поле, и здесь их два;
- **доступ мимо шаблонов**. Прямой `*reinterpret_cast<float*>(p + 8)` в разбор
  не идёт вовсе;
- **границы индекса, заданные не счётным `for`**. `while`, шаг по значению,
  предел из поля объекта — всё это оставляет пару грубой.

Число тел, которые разобрать не удалось, печатается рядом с ответом: пока оно
не ноль, зелёный ответ говорит не обо всём дереве.
"""

from __future__ import annotations

import re
from pathlib import Path

from . import fieldmap
from .cppsrc import strip_comments

# `At<T>(база, смещение)` и всё его семейство: AtConst, AtSigned, AtIndex,
# AtGlobal. Именем различать их незачем — ключ строится по паре «база,
# смещение», а вид берётся из T.
_FIELD = re.compile(
    r"\b(At|AtConst|AtSigned|AtIndex|AtGlobal|Field)\s*<\s*"
    r"([A-Za-z_][A-Za-z0-9_ :*]*?)\s*>\s*\(")

# Смещение-литерал: `0x1c`, `28`, с суффиксом целого и без него.
_LITERAL = re.compile(r"^(0[xX][0-9a-fA-F]+|\d+)[uUlL]*$")

# Место, у которого смещение посчитано, а не написано числом. Такое обращение
# задевает **любое** поле своей базы: чему равен индекс, разбор не знает, и
# считать его отдельным местом значит объявить непересекающимися ровно те два
# доступа, которые пересекаются чаще всего.
#
# Заведено 6 сентября 2026 -- это четвёртое слепое пятно проверки, и нашла его
# не она, а стенд. `BoundPointArray` (`0x00767180`) кладёт шесть часовых
# записями `At<unsigned>` по литеральным смещениям, а сужает их ниже циклом
# как `At<float>(lowest, part * 4)`. Пара не собиралась: одна её половина
# видна проверке, вторая нет. GCC при -O3 счёл, что вещественное чтение записи
# слова не видит, выбросил все шесть записей, и границы собрались из заливки
# блока.
_WILD = "≈"

# База-поле: обращение того же семейства к имени по литеральному смещению,
# записанное без пробелов (разбор их вынимает). Её значение внутри тела
# считается одним и тем же, как у базы-имени.
_NESTED_BASE = re.compile(
    r"(?:At|AtConst|AtSigned|Field)<[A-Za-z_][A-Za-z0-9_:*]*>"
    r"\([A-Za-z_][A-Za-z0-9_]*,(?:0[xX][0-9a-fA-F]+|\d+)[uUlL]*\)")

# Шире: база без вызовов -- из имён, литералов, чтений памяти (`At`,
# `Global`, приведения, `*`, `&`, индекс) и арифметики. Одинаковый текст в
# одном теле называет один адрес, пока имена в нём не переписаны; вызов
# функции этого не обещает, и такая база остаётся долгом.
_PURE_CALLEES = {"At", "AtConst", "AtSigned", "Field", "Global", "GlobalRef",
                 "OpaqueGlobal", "static_cast", "reinterpret_cast",
                 "const_cast", "Opaque"}


def _pure_base(base: str) -> bool:
    for m in re.finditer(r"([A-Za-z_][A-Za-z0-9_:]*)\s*(?:<[^()]*>)?\(", base):
        if m.group(1).split("::")[-1] not in _PURE_CALLEES:
            return False
    return bool(re.fullmatch(r"[A-Za-z0-9_:<>*&()+\-,\[\]]+", base))


# Базы, которых разбор не понял: каждое такое обращение мимо проверки.
SKIPPED_BASES: list[str] = []

# `Global<T>(адрес)` и `GlobalRef<T>(адрес)`: адрес и есть место. Так же
# `OpaqueGlobal` -- тот же `Global` за барьером оптимизатора; имя заведено
# 29 сентября, когда снятие `nfs::unknown` свело два помощника в одно
# анонимное пространство, и без него четыре обращения ушли в долг молча.
_GLOBAL = re.compile(
    r"\b(Global|GlobalRef|OpaqueGlobal)\s*"
    r"<\s*([A-Za-z_][A-Za-z0-9_ :*]*?)\s*>\s*"
    r"\(\s*(0x[0-9a-fA-F]+)[uU]?\s*\)")

# Составное присваивание: `+=`, `-=`, `|=`, `&=`, `^=`, `<<=`, `>>=`, `*=`,
# `/=`, `%=`. Сравнения `==`, `!=`, `<=`, `>=` под него не попадают.
_COMPOUND = re.compile(r"(\+=|-=|\*=|/=|%=|\|=|&=|\^=|<<=|>>=)")

# Определение на своём месте — с первой колонки, и открывающая скобка в конце
# строки. Подпись в две строки берётся тоже: голова накапливается до `{`.
# Определение начинается с первой колонки — с имени типа либо с атрибута
# перед ним. Без разбора `[[noreturn]]` из проверки выпадала `ThrowLengthError`
# в `stl/xlen.h`: четыре обращения к полю числились «вне разобранных тел».
_START = re.compile(r"^(?:\[\[[A-Za-z_:,\s]+\]\]\s*)?[A-Za-z_~]")
_NAME = re.compile(r"\b([A-Za-z_][A-Za-z0-9_]*)\s*\(")
_TYPE_HEAD = re.compile(r"^(?:struct|class|union|enum)\b")


def _kind(spelling: str) -> str:
    """Вид доступа: `byte`, `int`, `float` или указатель на один из них.

    Байт стои́т отдельно и в пары не идёт вовсе: доступ через `char` любой
    вид разрешён самим языком — это и есть та лазейка, ради которой написан
    `::nfs::StoreWord`, — и запретить его значило бы объявить дефектом
    единственный законный способ читать чужие байты. Без этого `&At<char>`
    под буфер, который тут же уходит наружу, читался как второй вид доступа
    к полю: так `FillRecordAndAddChild_4862b0` числилась расхождением при
    записи `At<float>(self, 0x28)` и передаче `&At<char>(self, 0x28)` в
    вызов девятью строками ниже.

    **Указатель этой поблажки не наследует**, и это стоило пятнадцати шагов
    бисекта 3 сентября 2026. Лазейка языка — про чтение байтов объекта через
    `char`, а не про поле, в котором лежит указатель: `unsigned char*` и
    `float*` — два неродственных типа, и GCC при -O3 различает их так же, как
    различает `unsigned` и `float`. `ReadCurveRecord_828c6b` читала выходной
    указатель как `At<float*>`, а двигала как `At<unsigned char*>`, и чтение
    ушло из цикла. Поэтому вид указателя строится из вида того, на что он
    указывает, и `char*` от `float*` отличается.

    Знаковость видом не различается намеренно: язык разрешает доступ к
    объекту через знаковый и беззнаковый вариант одного целого, и `int`
    против `unsigned` дефектом не является. **Ширина различается**: `short`,
    `long`, `long long` и `bool` — самостоятельные типы, а не варианты `int`,
    и сводить их к нему значит прятать находки. Так и было до 3 сентября
    2026: слово, записанное как `unsigned` и прочитанное ниже как `short`,
    видом не отличалось, и семь таких пар в пяти телах — из них четыре в
    одной `SetBits_56f410` — лежали вне проверки.
    """
    text = spelling.strip()
    depth = text.count("*")
    if depth:
        pointee = text.replace("*", " ").strip()
        return "ptr" * depth + "(" + _kind(pointee or "void") + ")"
    if re.search(r"\bvoid\b", text):
        return "void"
    if re.search(r"\bchar\b", text):
        return "byte"
    if "float" in text or "double" in text:
        return "float"
    if re.search(r"\bbool\b", text):
        return "bool"
    if re.search(r"\bshort\b", text):
        return "short"
    if re.search(r"\blong\s+long\b", text) or re.search(r"\b__int64\b", text):
        return "wide"
    if re.search(r"\blong\b", text):
        return "long"
    return "int"


def _bodies(lines: list[str]) -> tuple[list[tuple[int, str, list[str]]], int]:
    """Тела функций: номер первой строки, имя, строки тела.

    Второе значение — сколько строк с доступом осталось вне тел; это долг
    разбора, а не отсутствие находок.
    """
    bodies, covered = [], set()
    i, count = 0, len(lines)
    while i < count:
        line = lines[i]
        # `struct alignas(4) Cell {` -- голова типа, а не функции: скобка в
        # ней есть, кончается она `{`, но тело закрывает `};`, и разбор шёл
        # до первой строки `}` -- конца СЛЕДУЮЩЕЙ функции. Та проверялась
        # под именем `alignas` и в одном ключе со структурой.
        if (not _START.match(line) or "(" not in line
                or _TYPE_HEAD.match(line)):
            i += 1
            continue

        # Тело в одну строку: `void Foo() { ...; }`. Так написана вся полоса
        # msvc/, и без этого случая она выпадала целиком — там `;` стои́т
        # внутри тела, а не кончает объявление.
        if line.rstrip().endswith("}") and "{" in line:
            name = _NAME.search(line)
            bodies.append((i, name.group(1) if name else "?", [line]))
            covered.add(i)
            i += 1
            continue

        # Подпись в одну или несколько строк, тело со следующей. Точка с
        # запятой в накопленной голове значит объявление, а не определение.
        head, j = line, i
        while j + 1 < count and not head.rstrip().endswith("{") and j - i < 6:
            j += 1
            head += " " + lines[j].strip()
        if not head.rstrip().endswith("{") or ";" in head or ")" not in head:
            i += 1
            continue

        end = j + 1
        while end < count and lines[end] != "}":
            end += 1
        name = _NAME.search(head)
        bodies.append((j + 1, name.group(1) if name else "?", lines[j + 1:end]))
        covered.update(range(j + 1, end))
        i = end + 1

    loose = sum(1 for n, line in enumerate(lines)
                if n not in covered and next(_places(line), None) is not None)
    return bodies, loose


def _places(code: str):
    """Все обращения строки: место, вид, конец совпадения, косвенность.

    Последнее значение — стои́т ли перед обращением `*` или `&`. С ними
    равенство ниже говорит не о поле: `*At<unsigned*>(self, 0xa4) = *source`
    поле **читает** и пишет по прочитанному адресу, а `&At<char>(self, 8)`
    берёт адрес и значения не трогает вовсе. Без этого разбора такое равенство
    считалось записью поля, и переписчик выносил разыменование наружу вызова.
    """
    for match in _FIELD.finditer(code):
        args, after = _arguments(code, match.end() - 1)
        if args is None or len(args) != 2:
            continue
        base, offset = "".join(args[0].split()), "".join(args[1].split())
        # База -- имя либо поле по имени и литералу: `At<void*>(self, 0x2c)`.
        # Вторую форму разбор выбрасывал молча, и мимо проверки прошли
        # распаковщики ключей анимации EAGL4 (`0x00495980`, `0x004968E0`):
        # поле записи клалось `At<int>` и тут же читалось `At<float>` у базы
        # `At<void*>(self, 0x2c)`, GCC выбросил запись -- и сломалась
        # заставка ареста (26 сентября 2026). Прочие базы считаются в долг.
        if not (re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", base)
                or _pure_base(base)):
            SKIPPED_BASES.append(base)
            continue
        # Литерал даёт своё место; посчитанное смещение -- место-джокер,
        # задевающее любое поле той же базы (см. `_WILD`).
        literal = _LITERAL.match(offset)
        place = (base,
                 int(literal.group(1), 0) if literal else _WILD + offset)
        yield place, _kind(match.group(2)), after, _indirect(code, match)
    for match in _GLOBAL.finditer(code):
        place = ("<global>", int(match.group(3), 0))
        yield place, _kind(match.group(2)), match.end(), _indirect(code, match)


def _arguments(code: str, opening: int):
    """Аргументы вызова по позиции открывающей скобки: список и конец.

    Регуляркой это не берётся: смещение бывает выражением со своими скобками
    и вложенными обращениями — `At<float>(At<void*>(self, 8), part * 4)`.
    Угловые скобки в глубину не считаются вовсе: шаблонный аргумент стои́т до
    открывающей круглой, а сравнение внутри смещения не встречается.
    """
    depth, start, index = 0, opening + 1, opening
    parts: list[str] = []
    while index < len(code):
        char = code[index]
        if char in "([":
            depth += 1
        elif char in ")]":
            depth -= 1
            if depth == 0:
                parts.append(code[start:index])
                return parts, index + 1
        elif char == "," and depth == 1:
            parts.append(code[start:index])
            start = index + 1
        index += 1
    return None, None


def _indirect(code: str, match) -> bool:
    """Перед обращением стои́т `*` или `&`."""
    head = code[:match.start()].rstrip()
    return head.endswith("*") or head.endswith("&")


def scan(root: Path):
    """Пары «запись одним видом, чтение другим» и число неразобранных строк."""
    pairs, loose = [], 0
    STATS.clear()
    FIELD_DEBT.clear()
    FIELD_DEBT_SAMPLES.clear()
    # Раскладка структур всего дерева: обращение полем сводится к месту
    # по ней (см. раздел «Поля структур» ниже).
    registry = fieldmap.Registry(root)
    STATS["layout_mismatch"] = len(registry.assert_mismatch)
    STATS["name_mismatch"] = len(registry.name_mismatch)
    for path in sorted(root.rglob("*.cpp")) + sorted(root.rglob("*.h")):
        text = path.read_text(encoding="utf-8")
        if "At<" not in text and "Global<" not in text and "->" not in text:
            continue
        rel = path.relative_to(root).as_posix()
        lines = strip_comments(text).split("\n")
        STATS["field_tokens_file"] = STATS.get("field_tokens_file", 0) + sum(
            len(_FIELD_TOKEN.findall(line)) for line in lines
            if "offsetof" not in line)
        bodies, missed = _bodies(lines)
        loose += missed
        # Смещение, написанное именем файловой константы, разбору не говорило
        # ничего, и обращение задевало любое поле базы. `constexpr unsigned
        # kSource = 0x80;` в безымянном пространстве -- обычное место, а не
        # индекс: десять грубых пар одной `RebuildRecords_731b80` были им.
        shared = _file_constants(lines, bodies)
        # Сдвиг подобъекта бывает отрицательной константой файла
        # (`constexpr int kNear = -0x73c;`), а `_file_constants` берёт
        # только неотрицательные смещения.
        signed = {m.group(1): int(m.group(2) + m.group(3), 0)
                  for m in map(_SIGNED.match, lines) if m}
        for start, name, body in bodies:
            # Параметр шаблона в смещении — это не выражение, а литерал: по
            # одному на инстанцирование. Тело поэтому разбирается столько раз,
            # сколько у него привязок, и каждый раз со своими числами.
            # Тело, объявившее своё имя тем же словом, файловую константу
            # не получает: какое из двух значений стои́т в этом месте, разбор
            # по тексту не решает.
            own = _redeclared(body, shared)
            outer = {k: v for k, v in shared.items() if k not in own}
            context = _field_context(body, _head(lines, start), registry, rel,
                                     {**signed, **outer})
            fields = (context, registry, rel)
            for index, bound in enumerate(_bindings(lines, start, name)
                                          or [{}]):
                pairs.extend(_body_pairs(body, path, start, name,
                                         {**outer, **bound}, fields,
                                         counting=index == 0))
    seen_rows = set()
    unique = []
    for row in pairs:
        key = (row[0], row[1], row[2], row[3], row[6], row[7])
        if key in seen_rows:
            continue
        seen_rows.add(key)
        unique.append(row)
    return unique, loose


def _head(lines: list[str], start: int) -> str:
    """Подпись тела, начинающегося со строки `start`: строки выше до головы."""
    first = start - 1
    while first > 0 and start - first < 7 and not _START.match(lines[first]):
        first -= 1
    return " ".join(line.strip() for line in lines[max(first, 0):start])


def _body_pairs(body, path, start, name, bound, fields=None, counting=False):
    """Пары одного тела при одной привязке параметров шаблона.

    `fields` -- имена-структуры тела, раскладка дерева и путь файла: с ними
    обращение полем (`obj->field_d0`) идёт в пару наравне с `At<>`, а
    `At<>(obj, 0x10)` у имени-структуры переводится к её базе.
    """
    context, registry, rel = fields if fields else ({}, None, "")
    pairs = []
    # Все обращения тела, сложенные по месту: строка, вид, запись ли.
    # Пара берётся из любых двух обращений разного вида к одному
    # месту, в том порядке, в каком они стоя́т в тексте. Порядок
    # «запись выше, чтение ниже» — только половина класса: обратный
    # (чтение выше записи) и есть `ReadCurveRecord_828c6b`, где GCC
    # вынес чтение указателя из цикла, потому что запись ниже была
    # написана другим типом и по правилу не могла его задеть.
    seen: dict[tuple, list[tuple[int, str, bool]]] = {}
    for offset, line in enumerate(body):
        for place, kind, end_at, indirect in _places(line):
            # Байтовый доступ в пару не идёт ни записью, ни чтением:
            # см. `_kind` — язык разрешает его к любому виду, и он же
            # лежит в основе `::nfs::StoreWord`. Указатель на байт
            # этой поблажки не наследует и в пары идёт.
            if kind == "byte":
                continue
            rest = line[end_at:].lstrip()
            # Составное присваивание и инкремент — это и чтение, и
            # запись, и записью здесь считается именно оно: вопрос
            # проверки в том, обязано ли чужое чтение увидеть след.
            # Без этого `At<unsigned*>(self, 0xa4) += 1` в цикле
            # числился чтением, и поле, которое двумя десятками
            # строк ниже читают как `unsigned char*`, расхождением
            # не выглядело — та самая форма, что стоила распада
            # звука.
            is_write = not indirect and (
                (rest.startswith("=") and not rest.startswith("=="))
                or _COMPOUND.match(rest)
                or rest.startswith("++") or rest.startswith("--"))
            if counting:
                STATS["at"] = STATS.get("at", 0) + 1
            place = _translate(place, context, offset)
            seen.setdefault(_resolve(place, bound), []).append(
                (offset, kind, is_write, False))
        if registry is None:
            continue
        for place, kind, is_write in _field_places(line, offset, context,
                                                   registry, rel, counting):
            if kind == "byte":
                continue
            seen.setdefault(_resolve(place, bound), []).append(
                (offset, kind, is_write, True))

    for place, hits in seen.items():
        pairs.extend(_pairs_at(body, path, start, name, place,
                               [(line, kind, write, False, field)
                                for line, kind, write, field in hits],
                               cross=False))

    # Второй заход: обращение с посчитанным смещением против
    # обращений той же базы по литеральному. Чему равен индекс,
    # разбор не знает, и потому такое обращение задевает любое поле
    # базы; ключ по тексту выражения этой пары не собирает, потому
    # что тексты разные по построению. Это и есть `BoundPointArray`
    # (`0x00767180`): шесть часовых записаны `At<unsigned>` по
    # литеральным смещениям, а сужаются циклом как
    # `At<float>(lowest, part * 4)`.
    names = _locals(body)
    # Величины, которые только растут: их начальное выражение годится
    # на одну нижнюю границу и ни на что больше — см. `_monotone`.
    growing = _monotone(body, names)
    for base in {place[0] for place in seen}:
        wild = [(place[1][len(_WILD):], line, kind, write, field)
                for place, hits in seen.items()
                if place[0] == base and isinstance(place[1], str)
                for line, kind, write, field in hits]
        plain = [(place[1], line, kind, write, field)
                 for place, hits in seen.items()
                 if place[0] == base and isinstance(place[1], int)
                 for line, kind, write, field in hits]
        if not wild or not plain:
            continue
        # Постоянное слагаемое посчитанного смещения — нижняя граница
        # того, куда оно достаёт: индекс неотрицателен. Литеральное
        # смещение ниже неё этим обращением не задевается.
        for text, line, kind, write, field in wild:
            # Счётный цикл даёт обе границы; без него известна одна —
            # постоянное слагаемое, ниже которого неотрицательный
            # индекс не достаёт.
            # Параметр шаблона в посчитанном смещении подставляется до
            # разбора границ. Без этого `Values+index*4` при `Values` в
            # 0x78 давал нижнюю границу 0 — то есть «достаёт до любого
            # поля», — и поле по 0x10 попадало в пару, хотя лежит ниже
            # самого начала массива.
            filled = _substitute(text, bound)
            # Имя локальной величины разворачивается в её выражение — но
            # только раз: цепочка имён здесь не встречается, а круговая
            # подстановка была бы бесконечной. Разворачивается оно и внутри
            # выражения: у `Construct_4b92c0` смещение написано `band + 0x04`
            # при `const unsigned band = 0x44u + k * 0x1cu`, и без подстановки
            # внутрь окно цикла по `k` не читалось вовсе.
            filled = re.sub(r"(?<![\w.])[A-Za-z_]\w*",
                            lambda m: names.get(m.group(0), m.group(0)),
                            filled)
            filled = _substitute(filled, bound)
            picked = _choices(_plain(filled))
            span = frozenset(picked) if picked else _window(body, line, filled)
            if span is None:
                floor = _constant_term(filled)
                if growing:
                    # Накопитель разворачивается ТОЛЬКО здесь и только ради
                    # пола. В `_window` и `_choices` его пускать нельзя: они
                    # прочли бы счётный цикл по имени из начального выражения
                    # (`player`) и выдали окно 0x118..0x134, тогда как виток
                    # внутреннего цикла уводит `slot` до 0x334. Слишком тесное
                    # окно гасит настоящую пару — то есть ошибку худшего вида.
                    #
                    # Берётся лучший из двух полов, а не «пол, которого нет»:
                    # голое имя `_constant_term` читает как 0, то есть даёт
                    # верный, но пустой ответ, и ветвь по `floor is None` не
                    # срабатывала бы никогда.
                    grown = re.sub(r"(?<![\w.])[A-Za-z_]\w*",
                                   lambda m: growing.get(m.group(0),
                                                         m.group(0)),
                                   filled)
                    if grown != filled:
                        low = _constant_term(_substitute(grown, bound))
                        # Шаг не обещается: правок у величины больше одной.
                        if low and (floor is None or low[0] > floor[0]):
                            floor = (low[0], 1)
                span = (floor[0], None, floor[1]) if floor else None
            reachable = [(other_line, other_kind, other_write, False,
                          other_field)
                         for offset, other_line, other_kind, other_write,
                         other_field in plain
                         if span is None or _reaches(span, offset)]
            if not reachable:
                continue
            pairs.extend(_pairs_at(
                body, path, start, name, (base, _WILD),
                [(line, kind, write, True, field)] + reachable, cross=True))
    return pairs


# Заголовок счётного цикла: `for (unsigned slot = 0; slot < 3; ++slot)`,
# `for (unsigned offset = 0; offset < 0x30; offset += 0x10)`. Разбирается
# только такая форма — от неё и есть польза: она даёт границы индекса.
_FOR = re.compile(
    r"^\s*for\s*\(\s*(?:[A-Za-z_][A-Za-z0-9_:<>* ]*\s+)?([A-Za-z_]\w*)\s*=\s*"
    r"(0[xX][0-9a-fA-F]+|\d+)[uUlL]*\s*;\s*\1\s*(<=?)\s*"
    r"(0[xX][0-9a-fA-F]+|\d+)[uUlL]*\s*;\s*(.+?)\s*\)")


def _plain(text: str) -> str:
    """Смещение без приведений и суффиксов: `static_cast<unsigned>(x)` -> `x`."""
    previous = None
    while previous != text:
        previous = text
        text = re.sub(r"(?:static_cast|reinterpret_cast|const_cast)\s*<[^<>]*>"
                      r"\s*\(([^()]*)\)", r"\1", text)
        text = re.sub(r"\(([A-Za-z_]\w*)\)", r"\1", text)
    return re.sub(r"\b(0[xX][0-9a-fA-F]+|\d+)[uUlL]+", r"\1", text)


def _window(body: list[str], line: int, offset: str):
    """Куда достаёт посчитанное смещение, если индекс ведёт счётный цикл.

    Ответ — тройка «наименьшее, наибольшее, шаг», либо `None`, когда границы
    не читаются. Без этого грубая пара собиралась
    по одной лишь базе, и счётчик массива по большому смещению спорил с самими
    элементами по маленькому: `At<void*>(self, slot * 4u)` при `slot < 3`
    против `At<int>(self, 0x28)` — семьдесят шесть пар, и ни одной настоящей.

    Разбирается ровно счётный `for` с литеральными границами и шагом. Всё
    прочее — `while`, шаг по значению, индекс из поля — оставляет пару.
    """
    text = _plain(offset)
    indent_of = lambda row: len(row) - len(row.lstrip())
    for above in range(line):
        header = _FOR.match(body[above])
        if not header or indent_of(body[above]) >= indent_of(body[line]):
            continue
        close = indent_of(body[above])
        end = len(body)
        for probe in range(above + 1, len(body)):
            if body[probe].lstrip().startswith("}") \
                    and indent_of(body[probe]) == close:
                end = probe
                break
        if end <= line:
            continue

        name, low, relation, high, step = header.groups()
        # Шаг бывает составным: `++index, entry += 4`. Берётся тот кусок,
        # который двигает сам индекс; остальные к смещению отношения не имеют.
        if "," in step:
            depth, pieces, begin = 0, [], 0
            for at, char in enumerate(step):
                if char in "([":
                    depth += 1
                elif char in ")]":
                    depth -= 1
                elif char == "," and depth == 0:
                    pieces.append(step[begin:at])
                    begin = at + 1
            pieces.append(step[begin:])
            moves = [p.strip() for p in pieces
                     if re.search(r"(?<![\w.])%s(?![\w])" % re.escape(name), p)]
            if len(moves) != 1:
                continue
            step = moves[0]
        low, high = int(low, 0), int(high, 0)
        if relation == "<":
            high -= 1
        stride = re.match(r"^(?:\+\+%s|%s\+\+)$" % (name, name), step)
        by = 1
        if not stride:
            stride = re.match(r"^%s\s*\+=\s*(0[xX][0-9a-fA-F]+|\d+)[uUlL]*$"
                              % name, step)
            if not stride:
                continue
            by = int(stride.group(1), 0)
        high -= (high - low) % by

        # Куда достаёт смещение при этом счётчике, считается подстановкой,
        # а не образцом. Образцов было шесть — `C+имя*K`, `имя*K+C` и прочие,
        # — и всякая седьмая форма роняла окно молча: `0x44u+k*0x1cu+0x04`
        # у `Construct_4b92c0` не подошла ни к одному, и поле по 0xf4
        # объявлялось достижимым, хотя цикл кончается на 0xd8. Выражение здесь
        # состоит из счётчика и чисел, сложенных и умноженных, — такое растёт
        # вместе со счётчиком, и довольно посчитать его на трёх значениях.
        if not re.fullmatch(r"[0-9A-Za-z_\s+*()]+", text):
            continue
        others = {word for word in re.findall(r"(?<![\w.])[A-Za-z_]\w*", text)}
        if others != {name}:
            continue
        def at(value: int):
            try:
                return eval(text, {"__builtins__": {}},  # noqa: S307
                            {name: value})
            except Exception:
                return None
        first, final, second = at(low), at(high), at(low + by)
        if not all(isinstance(v, int) for v in (first, final, second)):
            continue
        if final < first:
            continue
        return first, final, max(second - first, 1)
    return None


# Инстанцирование шаблона числами: `PublishPair<0x4u, 0xcu, 0x30u, 0x38u>`.
_INSTANCE = re.compile(
    r"\b([A-Za-z_]\w*)\s*<\s*((?:0[xX][0-9a-fA-F]+|\d+)[uUlL]*"
    r"(?:\s*,\s*(?:0[xX][0-9a-fA-F]+|\d+)[uUlL]*)*)\s*>")

# Заголовок шаблона с параметрами-числами: `template <unsigned Field>`.
_TEMPLATE = re.compile(r"^template\s*<(.+)>\s*$")


def _bindings(lines: list[str], start: int, name: str) -> list[dict[str, int]]:
    """Чему равны числовые параметры шаблона у его инстанцирований.

    Смещение, написанное параметром шаблона (`At<unsigned>(self, StoreA)`), —
    не посчитанное смещение, а несколько литеральных: какое именно, решает
    каждое `NFS_BIND_CODE` со своим списком чисел. Без этого разбора такое
    обращение уходило в грубые и спорило со всяким полем своей базы; с ним
    оно даёт по месту на значение, и пара собирается точно.

    Параметры сопоставляются позиционно, а значения берутся по всему файлу:
    инстанцирование стои́т внизу, рядом с `NFS_BIND_CODE`, а не при теле.

    Ответ — список привязок целиком, а не набор значений на каждый параметр
    порознь. Порознь нельзя: у `ClampIntoField` из `frontend/clampintofield.cpp`
    `Previous` равен `0x14` у одного инстанцирования, а `Low` — у другого, и
    в перекрёстном наборе они сходятся на одном месте, тогда как в одном теле
    не встречаются никогда.
    """
    # Шапка шаблона переносится: у `ClearAllAndGlobals` одиннадцать
    # параметров и три строки. Читалась она только однострочной, и всякий
    # переносный шаблон оставался без привязок — то есть его смещения
    # оставались джокерами и спорили со всяким полем своей базы.
    header = None
    for above in range(start - 1, max(start - 9, -1), -1):
        text = lines[above].strip()
        if text.startswith("template") and "<" in text:
            joined, depth = [], 0
            for row in lines[above:start]:
                for char in row:
                    if char == "<":
                        depth += 1
                    elif char == ">":
                        depth -= 1
                joined.append(row.strip())
                if depth == 0:
                    break
            if depth != 0:
                return []
            found = _TEMPLATE.match(" ".join(joined))
            if found:
                header = found.group(1)
            break
        if not text:
            break
    if header is None:
        return []
    names = []
    for part in header.split(","):
        words = part.split()
        if len(words) < 2 or words[0] not in ("unsigned", "int", "short",
                                              "long", "size_t"):
            return []
        names.append(words[-1])

    # Инстанцирование тоже переносится: длинный список чисел не влезает в
    # строку, и построчный поиск не видел его вовсе.
    found: list[dict[str, int]] = []
    for instance in _INSTANCE.finditer("\n".join(lines)):
        if instance.group(1) != name:
            continue
        numbers = [int(re.sub(r"[uUlL]+$", "", item.strip()), 0)
                   for item in instance.group(2).split(",")]
        if len(numbers) != len(names):
            continue
        binding = dict(zip(names, numbers))
        if binding not in found:
            found.append(binding)
    return found


def _balanced(text: str, opening: int) -> int:
    """Позиция за скобкой, закрывающей ту, что стои́т в `opening`."""
    depth = 0
    for index in range(opening, len(text)):
        if text[index] in "([":
            depth += 1
        elif text[index] in ")]":
            depth -= 1
            if depth == 0:
                return index + 1
    return -1


def _factor(part: str) -> int:
    """Произведение числовых сомножителей слагаемого, если они есть.

    Сомножители берутся с верхнего уровня: `(a+b)*0x54` -- это `0x54`, а
    `a*(b+4)` -- ничего, потому что скобка числом не является.
    """
    depth, pieces, start = 0, [], 0
    for index, char in enumerate(part):
        if char in "([":
            depth += 1
        elif char in ")]":
            depth -= 1
        elif char == "*" and depth == 0:
            pieces.append(part[start:index])
            start = index + 1
    pieces.append(part[start:])
    if len(pieces) < 2:
        return 0
    total = 1
    for piece in pieces:
        literal = _LITERAL.match(piece.strip())
        if literal:
            total *= int(literal.group(1), 0)
    return 0 if total == 1 else total


def _constant_term(offset: str):
    """Постоянное слагаемое посчитанного смещения, если оно читается.

    Смещение вида `0x48u+count*4u` начинается с постоянного слагаемого, а
    дальше идёт неотрицательный индекс: до полей ниже `0x48` такое обращение
    не достаёт никогда. Это и есть единственное, что о посчитанном смещении
    известно наверняка, и им гасится большая часть грубых пар — счётчик
    массива по маленькому смещению против самих элементов по большому.

    Второе значение — шаг, с которым обращение ходит по базе: у `C+i*4` это
    четыре, и смещение, не кратное четырём от `C`, таким обращением не
    задевается вовсе. Шаг `1` значит «не читается» и не гасит ничего.

    Ответ `None` значит «не читается»: вычитание на верхнем уровне, скобка
    вокруг всей суммы, приведение типа. Тогда пара остаётся.
    """
    # `->` -- обращение к полю, а не вычитание: с пунктом 4 индекс бывает
    # полем (`0x10u + race_database->field_4 * 4u` после подстановки
    # `index`), и знак `-` в нём ронял постоянное слагаемое -- обращение
    # объявлялось достающим до любого поля базы.
    offset = offset.replace("->", ".")
    # Приведение и скобка вокруг всей суммы прячут её слагаемые:
    # `static_cast<int>(0x48u+count*4u)` на верхнем уровне не содержит `+`
    # вовсе. Снимается это до тех пор, пока снимается.
    while True:
        cast = re.match(r"^(?:static_cast|reinterpret_cast|const_cast)"
                        r"\s*<[^<>]*>\s*\(", offset)
        if cast and _balanced(offset, cast.end() - 1) == len(offset):
            offset = offset[cast.end():-1]
            continue
        if offset.startswith("(") and _balanced(offset, 0) == len(offset):
            offset = offset[1:-1]
            continue
        break
    # Вычитание отменяет ответ только на верхнем уровне: `0x30+(count-1)*4`
    # ходит по базе с шагом четыре начиная с 0x30, сколько бы ни было внутри
    # скобки. Проверка по всей строке роняла такие смещения целиком, и поле
    # ниже постоянного слагаемого объявлялось достижимым.
    depth = 0
    for index, char in enumerate(offset):
        if char in "([":
            depth += 1
        elif char in ")]":
            depth -= 1
        elif char == "-" and depth == 0:
            return None
    depth, parts, start = 0, [], 0
    for index, char in enumerate(offset):
        if char in "([":
            depth += 1
        elif char in ")]":
            depth -= 1
        elif char == "+" and depth == 0:
            parts.append(offset[start:index])
            start = index + 1
    parts.append(offset[start:])
    total, stride = 0, 0
    for part in parts:
        part = part.strip()
        literal = _LITERAL.match(part)
        if literal:
            total += int(literal.group(1), 0)
            continue
        # Слагаемое, у которого есть числовой сомножитель: шаг, с которым
        # обращение ходит по базе. Смещение, не кратное ему от постоянного
        # слагаемого, этим обращением не задевается никогда. Сомножителем
        # бывает не только имя: `(record[0]+1u)*0x54u` из `NextArgument_464ae0`
        # кратно 0x54 при любом байте, и поле по 0x160 таким обращением не
        # задевается — 0x160 на 0x54 не делится.
        step = _factor(part)
        if step:
            stride = step if stride in (0, step) else 1
        else:
            stride = 1
    return total, (stride or 1)


# Смещение, целиком составленное из чисел и параметров шаблона: `List + 0x8`,
# `Base + 4u`, `(Count) * 4`. Складывать и умножать здесь нечего опасаться --
# ни одно из слагаемых не зависит от данных, — а вот делить и вычитать нельзя:
# отрицательное смещение законно (`At<unsigned>(slot, -0x4)`), и приводить его
# к месту наравне с положительным значило бы уравнять два разных поля.
_ARITH = re.compile(r"^[0-9A-Za-z_\s+*()]+$")


def _fold(offset: str, bound: dict[str, int]):
    """Число, если смещение считается из чисел и связанных параметров.

    Джокер заводится на всякое посчитанное смещение, но посчитано оно бывает
    по-разному. `count * 4` зависит от данных и остаётся джокером; `List + 0x8`
    при известном `List` -- обычное место, и держать его джокером значит
    сводить его со всеми полями той же базы разом. Так `AcquirePoolNode`
    давала пару «`block+0x8` против `block+List+0x8`» при `List` в 0x200c:
    поля разные, а разбор их не различал.
    """
    if not _ARITH.match(offset):
        return None
    text = re.sub(r"\b(0[xX][0-9a-fA-F]+|\d+)[uUlL]+\b", r"\1", offset)
    # Имя, а не хвост числа: в `0xc` подстрока `xc` тоже начинается с буквы,
    # и без отсечки по предыдущему знаку `Offset+0xc` объявлялся зависящим от
    # неизвестного `xc` и оставался джокером.
    names = set(re.findall(r"(?<![\w.])[A-Za-z_]\w*", text))
    if not names <= set(bound):
        return None
    try:
        value = eval(text, {"__builtins__": {}},  # noqa: S307 -- только числа
                     {n: bound[n] for n in names})
    except Exception:
        return None
    return value if isinstance(value, int) and value >= 0 else None


# Файловая неизменяемая величина: `constexpr unsigned kSource = 0x80;` в
# безымянном пространстве. Смещение в этом дереве часто написано таким именем,
# и без подстановки обращение считается посчитанным, то есть задевающим любое
# поле своей базы.
_FILE_CONST = re.compile(
    r"^\s*(?:constexpr|const)\s+(?:unsigned\s+)?"
    r"(?:unsigned|int|short|long|size_t|char)?\s*[\w]*\s+"
    r"\b([A-Za-z_]\w*)\s*=\s*([^;]+);\s*$")


def _file_constants(lines: list[str], bodies) -> dict[str, int]:
    """Имя -> число у неизменяемых величин вне тел.

    Берутся только строки за границами всех разобранных тел: то, что объявлено
    внутри тела, разбирается своим проходом (`_locals`) и может отличаться от
    файлового у каждого тела. Значение сворачивается в число повторными
    проходами, чтобы константа, посчитанная из соседней, тоже стала числом.
    """
    inside = set()
    for start, _, body in bodies:
        inside.update(range(start, start + len(body)))
    raw: dict[str, str] = {}
    for at, line in enumerate(lines):
        if at in inside:
            continue
        found = _FILE_CONST.match(line)
        if found is None:
            continue
        name, text = found.group(1), "".join(found.group(2).split())
        if name in raw and raw[name] != text:
            raw[name] = ""
        else:
            raw.setdefault(name, text)
    out: dict[str, int] = {}
    for _ in range(4):
        grew = False
        for name, text in raw.items():
            if not text or name in out:
                continue
            value = _fold(text, out)
            if value is not None:
                out[name] = value
                grew = True
        if not grew:
            break
    return out


_DECLARES = re.compile(r"(?:^|[^\w.])([A-Za-z_]\w*)\s*=[^=]")


def _redeclared(body: list[str], shared: dict[str, int]) -> set[str]:
    """Имена файловых констант, которые тело присваивает или объявляет само."""
    own: set[str] = set()
    if not shared:
        return own
    for line in body:
        for found in _DECLARES.finditer(line):
            if found.group(1) in shared:
                own.add(found.group(1))
    return own


# Локальная неизменяемая величина, объявленная и посчитанная одной строкой.
# Смещение в этом дереве часто написано именем: `const unsigned slot =
# (record[0] + 1u) * 0x54u;`, а ниже `At<char*>(self, slot)`. Само имя разбору
# не говорит ничего, и обращение задевало любое поле базы.
_LOCAL = re.compile(
    r"^\s*const\s+(?:unsigned|int|short|long|size_t|auto)[\w\s]*?"
    r"\b([A-Za-z_]\w*)\s*=\s*(.+?);\s*$")


def _locals(body: list[str]) -> dict[str, str]:
    """Имя -> выражение у неизменяемых величин тела.

    Берутся только те, что объявлены и посчитаны одной строкой и больше нигде
    не встречаются слева от присваивания: `const` тут и есть доказательство.
    Имя, объявленное дважды с разными выражениями, отбрасывается — какое из
    двух стои́т в этом месте, разбор по тексту не решает.
    """
    out: dict[str, str] = {}
    for at, line in enumerate(body):
        # Объявление переносится: `const unsigned field =` и выражение под
        # ним. Строки склеиваются до точки с запятой — не дальше четырёх,
        # чтобы случайная строка без неё не съела полтела.
        joined, probe = line, at
        while ";" not in joined and probe + 1 < len(body) and probe - at < 4:
            probe += 1
            joined = joined.rstrip() + " " + body[probe].strip()
        found = _LOCAL.match(joined)
        if not found:
            continue
        name, text = found.group(1), "".join(found.group(2).split())
        if name in out and out[name] != text:
            out[name] = ""
        else:
            out.setdefault(name, text)
    return {k: v for k, v in out.items() if v}


# Объявление изменяемой величины: `unsigned slot = 0x118u + player * 4u;`.
# `const` здесь как раз НЕ требуется — вся суть в том, что величина потом
# растёт.
_GROWING = re.compile(
    r"^\s*(?:unsigned|int|short|long|size_t|auto)[\w\s]*?"
    r"\b([A-Za-z_]\w*)\s*=\s*(.+?);\s*$")

# Правка величины вверх: `slot += 0x20u`, `++slot`, `slot++`. Ищется
# ВХОЖДЕНИЕМ, а не строкой целиком: шаг накопителя чаще всего стои́т в
# заголовке `for` рядом с шагом самого индекса — `for (...; cursor +=
# kIconRecord, slot += 0x20u)`, — и разбор по целой строке его не видит.
_STEP_UP = re.compile(r"(?<![\w.])([A-Za-z_]\w*)\s*\+=\s*"
                      r"(?:0x[0-9a-fA-F]+|\d+)[uU]?[lL]*")
_INC = re.compile(r"(?<![\w.+])(?:\+\+([A-Za-z_]\w*)|([A-Za-z_]\w*)\+\+)")

# Всякая иная правка: присваивание, вычитание, умножение, взятие адреса. Одной
# такой хватает, чтобы про величину нельзя было сказать ничего.
_SPOILED = re.compile(r"(?<![\w.])([A-Za-z_]\w*)\s*"
                      r"(?:-=|--|\*=|/=|%=|&=|\|=|\^=|>>=|<<=|=(?![=]))")

# Убыль ПРЕФИКСОМ, `--name`. Отдельным образцом потому, что имя у неё стои́т
# СПРАВА от знака, и `_SPOILED`, который ищет имя слева, её не видит вовсе.
# Асимметрия эта опасна ровно тем, что рост префиксом (`++name`) правило
# засчитывает: без этой строки `int left = limit;` с `--left;` в цикле
# (`nfs::str::CompareFoldedUpTo`, string.cpp:327) объявлялся бы растущим.
_DEC = re.compile(r"--\s*([A-Za-z_]\w*)")

# Шаг вверх на неизвестную величину: `slot += stride`. Он не портит нижнюю
# границу, но и в доказательство роста не идёт -- знак неизвестен.
_STEP_ANY = re.compile(r"(?<![\w.])([A-Za-z_]\w*)\s*\+=")


def _monotone(body: list[str], const_names: dict[str, str]) -> dict[str, str]:
    """Имя -> начальное выражение у величины, которая только растёт.

    `_locals` берёт лишь неизменяемые: `const` там и есть доказательство того,
    что имя стои́т за одним значением. Но накопитель цикла неизменяемым не
    бывает по построению — `unsigned slot = 0x118u + player * 4u;` и
    `slot += 0x20u` на каждом витке, — и всякое обращение через него уходило в
    грубый ярус по базе, хотя нижняя граница у него известна точно.

    Известна она потому, что все правки идут ВВЕРХ. Значение такой величины
    никогда не меньше начального, и обращение через неё не достаёт до полей
    ниже нижней границы начального выражения. Это ровно то же рассуждение, что
    и у `_constant_term`, только слагаемое стои́т не в тексте смещения, а на
    строку выше.

    Шаг при этом НЕ обещается: `slot` ходит и по `player * 4`, и по `+= 0x20`,
    а сводить их к общему делителю значило бы поверить, что других правок нет
    ни одной. Ответ несёт одну нижнюю границу — самое слабое утверждение,
    какое здесь верно наверняка.

    10 сентября 2026 этим сняты четыре грубые пары `ConstructTrackMap_59d500`:
    `slot` там лежит в [0x118, 0x334], а спорные поля — 0x10 и 0xA4.
    """
    started: dict[str, str] = {}
    grown: set[str] = set()
    spoiled: set[str] = set()
    for line in body:
        found = _GROWING.match(line)
        if found:
            name, text = found.group(1), "".join(found.group(2).split())
            # Второе объявление того же имени с другим выражением: какое из
            # двух стои́т в этом месте, разбор по тексту не решает.
            if name in started and started[name] != text:
                spoiled.add(name)
            started.setdefault(name, text)
            # Само объявление -- не правка: `=` в нём под `_SPOILED` подходит,
            # и без этой отсечки всякая величина портила бы себя сама.
            continue
        for m in _STEP_UP.finditer(line):
            grown.add(m.group(1))
        for m in _INC.finditer(line):
            grown.add(m.group(1) or m.group(2))
        for m in _SPOILED.finditer(line):
            spoiled.add(m.group(1))
        for m in _DEC.finditer(line):
            spoiled.add(m.group(1))
        for m in _STEP_ANY.finditer(line):
            name = m.group(1)
            if not _STEP_UP.match(line, m.start()):
                spoiled.add(name)
        for name in list(started):
            if re.search(r"&\s*" + re.escape(name) + r"\b", line):
                spoiled.add(name)
    return {k: v for k, v in started.items()
            if k in grown and k not in spoiled and k not in const_names}


def _substitute(text: str, bound: dict[str, int]) -> str:
    """Смещение, в котором параметры шаблона заменены их значениями."""
    if not bound:
        return text
    return re.sub(r"(?<![\w.])[A-Za-z_]\w*",
                  lambda m: (f"{bound[m.group(0)]:#x}"
                             if m.group(0) in bound else m.group(0)),
                  text)


def _resolve(place, bound: dict[str, int]):
    """Место, у которого смещение — параметр шаблона, при данной привязке."""
    base, offset = place
    if not isinstance(offset, str) or not bound:
        return place
    text = offset[len(_WILD):]
    value = bound.get(text)
    if value is None:
        value = _fold(text, bound)
    return place if value is None else (base, value)


def _choices(text: str):
    """Множество значений, если смещение — выбор из чисел.

    `onFirst ? 0x4cu : 0x4eu` достаёт ровно до двух полей, а не до любого:
    ветвление здесь стои́т вместо индекса. Разбирается вложенный тернарник,
    у которого все листья — числа; всё прочее оставляет пару.
    """
    text = text.strip()
    while text.startswith("(") and _balanced(text, 0) == len(text):
        text = text[1:-1].strip()
    if "?" not in text:
        literal = _LITERAL.match(text)
        return {int(literal.group(1), 0)} if literal else None
    depth = 0
    for index, char in enumerate(text):
        if char in "([":
            depth += 1
        elif char in ")]":
            depth -= 1
        elif char == "?" and depth == 0:
            tail, level = text[index + 1:], 0
            for at, sign in enumerate(tail):
                if sign in "([":
                    level += 1
                elif sign in ")]":
                    level -= 1
                elif sign == "?" and level == 0:
                    return None      # вложенность в первой ветви -- не берём
                elif sign == ":" and level == 0:
                    left = _choices(tail[:at])
                    right = _choices(tail[at + 1:])
                    return None if left is None or right is None \
                        else left | right
            return None
    return None


def _reaches(span, offset: int) -> bool:
    """Достаёт ли обращение с посчитанным смещением до этого поля."""
    if isinstance(span, frozenset):
        return offset in span
    low, high, step = span
    if low is not None and offset < low:
        return False
    if high is not None and offset > high:
        return False
    return step <= 1 or low is None or (offset - low) % step == 0


def _pairs_at(body, path, start, name, place, hits, cross: bool):
    """Пары «два вида доступа к одному месту» из накопленных обращений.

    По одной паре на «место и два вида»: остальные скажут то же самое.
    Выбирается при этом не первая по тексту, а опасная, если такая есть. Без
    этого правила формальная пара занимала ключ и прятала настоящую: у
    `PullWords_828b2f` поле `+0xa4` читается как `unsigned*` в цикле,
    двигается там же `+= 1` и ниже пишется как `unsigned char*` — и первой по
    тексту выходила безобидная пара «чтение, ниже запись», после которой
    опасная «запись, ниже чтение» уже не печаталась.

    `cross` берёт только те пары, у которых одна сторона с посчитанным
    смещением, а другая с литеральным: обращения одного вида между собой уже
    сравнены своим местом.
    """
    best: dict[frozenset, tuple] = {}
    ranks: dict[frozenset, tuple[bool, bool]] = {}
    for first in range(len(hits)):
        line_a, kind_a, write_a, wild_a, field_a = hits[first]
        for second in range(len(hits)):
            line_b, kind_b, write_b, wild_b, field_b = hits[second]
            if kind_a == kind_b or line_a >= line_b:
                continue
            if cross and wild_a == wild_b:
                continue
            # Два чтения разного вида ничего не портят: право компилятора
            # переставлять относится к записи.
            if not write_a and not write_b:
                continue
            if _cut(body, line_a, line_b):
                continue
            # Опасна пара, у которой чтение обязано увидеть запись. Это либо
            # «запись выше, чтение ниже» на прямом пути, либо любой порядок
            # внутри цикла: там следующий виток читает после записи. Чтение
            # выше записи на прямом пути значение уже потратило, и переставить
            # их местами компилятор может без вреда — такая пара считается
            # формальной и идёт числом.
            grave = write_a or _in_loop(body, line_a, line_b)
            key = frozenset((kind_a, kind_b))
            # Представитель ключа -- самая сильная пара, а не первая
            # встреченная: опасная сильнее формальной, а из опасных та, где
            # вторая сторона читает (строгий алиасинг разрешает поднять
            # именно чтение). У грубого места ключ собирает все пары базы, и
            # 1 октября 2026 первая встреченная «запись float -> запись int»
            # (`field_6c`, до которого индекс не достаёт) спрятала настоящую
            # «запись float -> чтение int» у `PushEntry_4b0040`.
            rank = (bool(grave), not write_b)
            if key in ranks and ranks[key] >= rank:
                continue
            ranks[key] = rank
            best[key] = (
                str(path), start + line_a + 1, start + line_b + 1,
                name, place[0], place[1],
                ("запись " if write_a else "чтение ") + kind_a
                + (" полем" if field_a else ""),
                ("запись " if write_b else "чтение ") + kind_b
                + (" полем" if field_b else ""),
                grave, cross)
    return list(best.values())


def _in_loop(body: list[str], first: int, second: int) -> bool:
    """Обе строки пары стоя́т внутри одного цикла.

    Это и есть разница между настоящим дефектом и формальностью, когда чтение
    написано выше записи. На прямом пути такое чтение уже случилось и его
    значение уже потрачено; в цикле же следующий виток читает после записи, и
    правило разрешает компилятору чтение из цикла вынести — ровно это он и
    сделал у `ReadCurveRecord_828c6b`.

    Границы берутся отступом: заголовок цикла выше пары и левее её, а закрытая
    им скобка — ниже пары.
    """
    head = re.compile(r"^\s*(for|while|do)\b")
    indent_of = lambda line: len(line) - len(line.lstrip())
    for line_no in range(first):
        line = body[line_no]
        if not head.match(line) or indent_of(line) >= indent_of(body[first]):
            continue
        close = indent_of(line)
        end = len(body)
        for probe in range(line_no + 1, len(body)):
            stripped = body[probe].lstrip()
            if stripped.startswith("}") and indent_of(body[probe]) == close:
                end = probe
                break
        if end > second:
            return True
    return False


def _cut(body: list[str], write: int, read: int) -> bool:
    """Пара мнимая: до второго обращения по этому пути не дойти.

    Две причины, и обе видны отступом.

    `return` между ними на уровне первого или выше: путь кончился. `return`
    глубже стои́т во вложенной ветви и путь мимо себя оставляет.

    Считать глубину надо от **ещё открытого** блока, а не от самой записи.
    Как только между ними закрылся блок, в котором запись стои́т, всё, что
    ниже, — соседняя ветвь, и её `return` нашего пути не пересекает:

        if (state == 2) {
            StoreWord(record, 0x04, 0);   // запись, отступ 8
        } else if (state != 1) {
            return;                       // отступ 8, но ветвь другая
        }
        ... At<float>(record, 0x04) ...   // чтение, дойти сюда можно

    Пока это считалось от записи, пара гасилась молча, и в `RunSettlingSpring`
    (`0x00651b50`) за ней сидело настоящее расхождение: зануление поля +0x04
    словом не доходило до чтения его же вещественным, и `make diff` отвечал
    5e29 там, где оригинал отвечает 0.125.

    Развилка `else` между ними, охватывающая обе строки: одно обращение в
    одной ветви, второе в другой, и вместе они не исполняются никогда. Так
    `BuildBasis_46a040` пишет `+0x0` вещественным в одной ветви и словом в
    другой — это один и тот же перенос, записанный дважды, а не смена вида.
    Чтобы не погасить заодно честную пару «ветвь, а под ней общий хвост»,
    спрашивается отступ второго обращения: в ветви он глубже `else`, в хвосте
    вровень с ним.
    """
    indent = len(body[write]) - len(body[write].lstrip())
    second = len(body[read]) - len(body[read].lstrip())
    reach = indent
    for line in body[write + 1:read]:
        depth = len(line) - len(line.lstrip())
        head = line.lstrip()
        if depth < reach and (head.startswith("}") or head.startswith("else")):
            reach = depth
        if "return" in line and depth <= reach:
            return True
        if (head.startswith("else") or head.startswith("} else")) \
                and depth < indent and depth < second:
            return True
    return False


def load_baseline(path: Path) -> set[tuple[str, str, int]]:
    """Разобранный остаток: «функция база смещение» по строке на пару."""
    known = set()
    if not path.exists():
        return known
    for line in path.read_text(encoding="utf-8").split("\n"):
        head = line.split("#", 1)[0].split()
        if len(head) >= 3:
            # Третье поле — смещение: число у поля с литеральным смещением,
            # само выражение у посчитанного.
            try:
                where = int(head[2], 0)
            except ValueError:
                where = head[2]
            known.add((head[0], head[1], where))
    return known


# ---------------------------------------------------------------------------
# Поля структур (1 октября 2026).
#
# Пункт 4 перевёл `At<T>(self, 0xNN)` в поля структур: `auto* const obj =
# static_cast<Class*>(self); obj->field_d0 = 0;`. Разбор выше видел только
# `At<>` и `Global<>`, и обращение полем выпадало из проверки молча: пары
# пропадали, а счёт показывал это только тем, что стал меньше. Здесь поле
# сводится к той же тройке, что и `At<>`: база — имя, от которого приведена
# структура, смещение — место поля по заголовку (`nfsre/fieldmap.py`) плюс
# сдвиг подобъекта, вид — из объявления поля.

# Знаменатель: сколько обращений разобрано, из них полями, и сколько
# обращений полем разбор не понял — по причине.
STATS: dict[str, int] = {}
FIELD_DEBT: dict[str, int] = {}
FIELD_DEBT_SAMPLES: dict[str, list[str]] = {}
DEBT_SAMPLES = 8

_ALIAS = re.compile(
    r"(?:\bauto|(?<![\w:])(?:::)?[A-Za-z_][\w:]*)\s*\*\s*(?:const\s+)?"
    r"([A-Za-z_]\w*)\s*=\s*(?:static_cast|reinterpret_cast)\s*<\s*"
    r"(?:const\s+)?((?:::)?[A-Za-z_][\w:]*)\s*\*\s*(?:const\s*)?>\s*\(")
_SHIFTED = re.compile(
    r"^(?:static_cast|reinterpret_cast)<(?:const)?(?:unsigned)?char\*>\(")
_INLINE_CAST = re.compile(
    r"\b(?:static_cast|reinterpret_cast)\s*<\s*(?:const\s+)?"
    r"((?:::)?[A-Za-z_][\w:]*)\s*\*\s*(?:const\s*)?>\s*\(")
_ARROW = re.compile(r"(?<![\w.])([A-Za-z_]\w*)\s*->\s*([A-Za-z_]\w*)")
_PARAM = re.compile(r"((?:::)?[A-Za-z_][\w:]*)\s*\*\s*(?:const\s+)?"
                    r"([A-Za-z_]\w*)\s*(?=[,)])")
_FIELD_NAME = re.compile(r"field_[0-9a-fA-F]+$")
_FIELD_TOKEN = re.compile(r"(?:->|\.)\s*field_[0-9a-fA-F]+\b")


_SIGNED = re.compile(r"^\s*(?:static\s+)?(?:constexpr|const)\s+(?:int|long)\s+"
                     r"([A-Za-z_]\w*)\s*=\s*(-)\s*(0[xX][0-9a-fA-F]+|\d+)"
                     r"[lL]?\s*;")


def _debt(reason: str, where: str):
    FIELD_DEBT[reason] = FIELD_DEBT.get(reason, 0) + 1
    samples = FIELD_DEBT_SAMPLES.setdefault(reason, [])
    if len(samples) < DEBT_SAMPLES:
        samples.append(where)


def _source(inner: str, consts=None):
    """База и сдвиг у приведения: `self` -> (self, 0); `p - 0x48` -> (p, -0x48)."""
    text = "".join(inner.split())
    cast = _SHIFTED.match(text)
    if cast:
        close = _balanced(text, cast.end() - 1)
        # Сдвиг -- литерал, неизменяемая величина файла (`+ kNear`) либо
        # выражение без вызовов (`+ firstTerm * 12u + 4u`): тогда место
        # посчитано, и обращение уходит в грубый ярус своей базы.
        tail = re.fullmatch(r"([-+])(.+)", text[close:]) if close > 0 \
            else None
        if tail is None:
            return None
        base = text[cast.end():close - 1]
        amount = tail.group(2)
        literal = _LITERAL.match(amount)
        if literal:
            delta = int(literal.group(1), 0)
        elif consts and amount in consts:
            delta = consts[amount]
        elif re.fullmatch(r"[\w\s+*()]+", amount) and _pure_base(amount):
            delta = amount if tail.group(1) == "+" else f"-({amount})"
            return (base, delta) if (re.fullmatch(r"[A-Za-z_]\w*", base)
                                     or _pure_base(base)) else None
        else:
            return None
        if re.fullmatch(r"[A-Za-z_]\w*", base) or _pure_base(base):
            return base, (-delta if tail.group(1) == "-" else delta)
        return None
    if re.fullmatch(r"[A-Za-z_]\w*", text) or _pure_base(text):
        return text, 0
    return None


def _block_end(body: list[str], line: int) -> int:
    """Первая строка за блоком, в котором стои́т строка `line` (по отступу)."""
    indent = len(body[line]) - len(body[line].lstrip())
    for probe in range(line + 1, len(body)):
        text = body[probe]
        if text.lstrip().startswith("}") \
                and len(text) - len(text.lstrip()) < indent:
            return probe
    return len(body)


def _field_context(body, head, registry, rel, consts=None):
    """Имена тела, за которыми стои́т структура: имя -> {строка: (раскладка, (база, сдвиг))}.

    Имя берётся, если оно объявлено приведением (`auto* const obj =
    static_cast<C*>(self);`, в том числе через `unsigned char*` со сдвигом
    подобъекта) либо параметром-указателем на известную структуру. Действует
    оно от объявления до конца своего блока, кроме вложенных блоков, где то же
    имя объявлено заново (`void* const cop = ...` под `auto* const cop`).
    Имя, которому в его области что-то присваивается, не берётся вовсе: на
    какой адрес оно указывает в данной строке, разбор по тексту не решает.
    """
    joined = "\n".join(body)
    line_of = lambda pos: joined.count("\n", 0, pos)
    decls: dict[str, list[tuple[int, object]]] = {}
    for m in _ALIAS.finditer(joined):
        name = m.group(1)
        args, after = _arguments(joined, m.end() - 1)
        if args is None or len(args) != 1 \
                or not joined[after:].lstrip().startswith(";"):
            continue
        layout = registry.lookup(m.group(2), rel)
        source = _source(args[0], consts)
        entry = (layout, source) if layout is not None and source else None
        # Приведение к указателю на слово, на функцию (`using SlotFn =
        # ...`), к параметру шаблона -- не структура, и в долг не идёт.
        bare = fieldmap.normalize(m.group(2)).split("::")[-1]
        plain = layout is None and (
            bare in ("void", *fieldmap._PRIMITIVE)
            or bare in registry.aliases or bare in registry.enums
            or re.fullmatch(r"[A-Z]|__m\w+", bare))
        if entry is None and not plain:
            _debt("приведение не разобрано" if layout is not None
                  else "структура не найдена или спорна",
                  f"{rel}: {name} = {m.group(2)}")
        decls.setdefault(name, []).append((line_of(m.start(1)), entry))
    params: dict[str, object] = {}
    found = re.search(r"\(([^()]*(?:\([^()]*\)[^()]*)*)\)\s*(?:const\s*)?"
                      r"\{?\s*$", head)
    if found:
        for m in _PARAM.finditer(found.group(1)):
            layout = registry.lookup(m.group(1), rel)
            if layout is not None:
                params[m.group(2)] = (layout, (m.group(2), 0))
    out = {}
    for name in set(decls) | set(params):
        valid: dict[int, object] = {}
        if name in params:
            valid = {line: params[name] for line in range(len(body))}
        taken = {line for line, _ in decls.get(name, [])}
        events = list(decls.get(name, []))
        assigns = []
        pattern = re.compile(
            r"(?<![\w.>])%s\s*(?:[-+*/%%&|^]|<<|>>)?=(?!=)|"
            r"(?:\+\+|--)\s*%s\b(?!\s*(?:->|\.|\[))|"
            r"(?<![\w.>])%s\s*(?:\+\+|--)" % ((re.escape(name),) * 3))
        for m in pattern.finditer(joined):
            line = line_of(m.start())
            before = joined[max(0, m.start() - 64):m.start()].rstrip()
            text = m.group(0)
            declaring = text.rstrip().endswith("=") and before \
                and (before[-1].isalnum() or before[-1] in "_*&>") \
                and not before.endswith("return")
            if declaring:
                if line not in taken:
                    events.append((line, None))     # то же имя, другое
            else:
                assigns.append(line)
        for line, entry in sorted(events, key=lambda e: e[0]):
            for probe in range(line, _block_end(body, line)):
                valid[probe] = entry
        spoiled = {id(valid[line]) for line in assigns
                   if valid.get(line) is not None}
        if spoiled:
            _debt("имя переприсвоено", f"{rel}: {name}")
        kept = {line: entry for line, entry in valid.items()
                if entry is not None and id(entry) not in spoiled}
        if kept:
            out[name] = kept
    return out


def _prefix(line: str, start: int) -> str:
    """Что стои́т перед выражением: `addr`, `deref`, `step`, `sizeof` или ``."""
    before = line[:start].rstrip()
    if re.search(r"\b(?:sizeof|decltype|alignof)\s*\(\s*$", before):
        return "sizeof"
    if before.endswith("++") or before.endswith("--"):
        return "step"
    for sign, answer in (("&", "addr"), ("*", "deref")):
        if before.endswith(sign) and not before.endswith(sign * 2):
            left = before[:-1].rstrip()
            # Бинарный знак: слева операнд, а не оператор или скобка.
            if left and (left[-1].isalnum() or left[-1] in "_)]"):
                return ""
            return answer
    return ""


def _walk(registry, layout, line: str, pos: int, first: str):
    """Путь `->a.b[i].c` от раскладки: (смещение, слагаемые, тип, конец, причина).

    Конец — `end` (поле-скаляр, значение читается или пишется здесь),
    `deref` (поле-указатель, через которое идут дальше: его читают),
    `decay` (массив без индекса — это адрес), `aggregate` (структура
    целиком), `fail` (разбор не понял; причина в пятом значении).
    """
    steps, index = [(".", first)], pos
    while True:
        while index < len(line) and line[index] in " \t":
            index += 1
        if line.startswith("[", index):
            close = _balanced(line, index)
            if close < 0:
                return None, None, None, "fail", "скобка", index
            steps.append(("[", line[index + 1:close - 1]))
            index = close
            continue
        if line.startswith("->", index):
            steps.append(("->", None))
            break
        dotted = re.match(r"\.\s*([A-Za-z_]\w*)", line[index:])
        if dotted:
            steps.append((".", dotted.group(1)))
            index += dotted.end()
            continue
        break
    end = index
    offset, terms = 0, []
    current, type_text, dims, element = layout, None, [], None
    for step, value in steps:
        if step == ".":
            if current is None or dims:
                return None, None, None, "fail", "член не структуры", end
            member = current.by_name.get(value)
            if member is None:
                return None, None, None, "fail", "поля нет в раскладке", end
            if member.offset is None:
                return None, None, None, "fail", "место поля неизвестно", end
            offset += member.offset
            type_text, dims = member.type, list(member.dims)
            info = registry.member_info(member, current.path)
            element = info[0] if info else None
            current = info[2] if info else None
            if info is None and not fieldmap.normalize(type_text).endswith("*"):
                return None, None, None, "fail", "тип поля неизвестен", end
            continue
        pointer = fieldmap.normalize(type_text or "").endswith("*")
        if step == "[" and dims:
            stride = element
            for dim in dims[1:]:
                stride = None if stride is None or dim is None \
                    else stride * dim
            if stride is None:
                return None, None, None, "fail", "размер элемента неизвестен", end
            dims = dims[1:]
            literal = _LITERAL.match("".join(value.split()))
            if literal:
                offset += int(literal.group(1), 0) * stride
            else:
                terms.append(f"({''.join(value.split())})*{stride:#x}")
            continue
        if pointer and not dims:
            return offset, terms, type_text, "deref", "", end
        return None, None, None, "fail", "индекс не массива", end
    if dims:
        return offset, terms, type_text, "decay", "", end
    if current is not None:
        return offset, terms, type_text, "aggregate", "", end
    return offset, terms, type_text, "end", "", end


def _field_places(line: str, row: int, context, registry, rel: str,
                  counting: bool):
    """Обращения полем в строке `row` тела: место, вид, запись ли."""
    hits = []
    candidates = []
    for m in _ARROW.finditer(line):
        name = m.group(1)
        entry = context.get(name, {}).get(row)
        if entry is not None:
            layout, (base, shift) = entry
            candidates.append((m.start(), m.end(), layout, base, shift,
                               m.group(2)))
        elif counting and _FIELD_NAME.match(m.group(2)):
            _debt("имя без приведения", f"{rel}: {name}->{m.group(2)}")
    for m in _INLINE_CAST.finditer(line):
        args, after = _arguments(line, m.end() - 1)
        if args is None or len(args) != 1:
            continue
        arrow = re.match(r"\s*->\s*([A-Za-z_]\w*)", line[after:])
        if not arrow:
            continue
        layout = registry.lookup(m.group(1), rel)
        source = _source(args[0])
        if layout is None or source is None:
            if counting:
                _debt("приведение на месте не разобрано",
                      f"{rel}: {line.strip()[:80]}")
            continue
        candidates.append((m.start(), after + arrow.end(), layout, source[0],
                           source[1], arrow.group(1)))
    # Знаменатель по буквам: сколько в строке звеньев `field_XX` и сколько
    # из них прошло через разбор пути. Разница -- звенья, которых разбор
    # не понял ни полем, ни долгом с причиной.
    tokens = {m.start() for m in _FIELD_TOKEN.finditer(line)}
    parsed: set[int] = set()
    if counting:
        STATS["field_tokens"] = STATS.get("field_tokens", 0) + len(tokens)
    for start, stop, layout, base, shift, member in candidates:
        offset, terms, type_text, how, why, end = _walk(
            registry, layout, line, stop, member)
        if how != "fail":
            parsed.update(at for at in tokens if start <= at < end)
        if how == "fail":
            if counting:
                _debt(why, f"{rel}: {line.strip()[:80]}")
            continue
        if line[end:].lstrip().startswith("(") and how != "deref":
            if counting:
                _debt("вызов через поле", f"{rel}: {line.strip()[:80]}")
            continue
        prefix = _prefix(line, start)
        if prefix == "sizeof" or how in ("aggregate", "decay") or \
                (prefix == "addr" and how == "end"):
            if counting:
                STATS["field_address"] = STATS.get("field_address", 0) + 1
            continue
        kind = _kind(fieldmap.spelling(type_text))
        rest = line[end:].lstrip()
        is_write = how == "end" and prefix not in ("deref", "addr") and (
            prefix == "step"
            or (rest.startswith("=") and not rest.startswith("=="))
            or bool(_COMPOUND.match(rest))
            or rest.startswith("++") or rest.startswith("--"))
        if isinstance(shift, str):
            # Сдвиг посчитан: место -- джокер от его выражения.
            place = (base, _WILD + "+".join([shift, f"{offset:#x}"] + terms))
        elif terms:
            total = offset + shift
            head = f"{total:#x}" if total >= 0 else f"-{-total:#x}"
            place = (base, _WILD + head + "+" + "+".join(terms))
        else:
            place = (base, offset + shift)
        if counting:
            STATS["field"] = STATS.get("field", 0) + 1
        hits.append((place, kind, is_write))
    if counting:
        STATS["field_tokens_parsed"] = STATS.get("field_tokens_parsed", 0) \
            + len(parsed)
    return hits


def _translate(place, context, row: int):
    """`At<>(obj, off)` у имени-структуры -- то же место от её базы."""
    base, offset = place
    entry = context.get(base, {}).get(row)
    if entry is None:
        return place
    _, (source, shift) = entry
    if isinstance(shift, str):
        text = f"{offset:#x}" if isinstance(offset, int) \
            else offset[len(_WILD):]
        return source, f"{_WILD}{shift}+{text}"
    if isinstance(offset, int):
        return source, offset + shift
    if not shift:
        return source, offset
    text = offset[len(_WILD):]
    if shift > 0:
        return source, f"{_WILD}{shift:#x}+{text}"
    return source, f"{_WILD}({text})-{-shift:#x}"

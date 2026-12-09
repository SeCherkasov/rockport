"""Число аргументов у вызова по адресу: наше объявление против оригинала.

Двадцать первая проверка, заведённая после краха 3 сентября 2026.

Граница «наш код / чужой» проходит по вызовам, и каждый такой вызов мы
объявляем рукой: `CodeAt<Сигнатура>(адрес)`. Соглашение у этого объявления
сверяет `make livein`, набор портящихся регистров — `make regs`, ответ в eax —
`make retval`. **Числа аргументов не сверял никто.**

`bStrCat` (`0x00460ED0`) собирает приёмник из двух источников и читает три
слова: `[esp+0x4]` приёмник, `[esp+0x8]` голову, `[esp+0xC]` хвост.
`driverecord.cpp` объявил его двумя аргументами — и третий приходил со стека
тем, что там оказалось. На упавшем прогоне это было `0x10`, прочитанное как
адрес строки. Соглашение cdecl, поэтому кадр не съезжает и не ломается ничего
другого: функция просто читает мусор, и падает она у нас, в `nfs::str::Concat`,
на первом же байте хвоста.

Оригинал говорит своё число двумя способами, и оба здесь используются:

  * **операнд `ret`**. У stdcall и thiscall он и есть число стековых
    аргументов, умноженное на четыре. Ответ точный, и потому сверяется в обе
    стороны;
  * **что вызванный читает из своего кадра**. У cdecl `ret` голый, и число
    приходится брать из тела: самый дальний слот входящего кадра, к которому
    тело обращается, и есть номер последнего нужного ему аргумента. Ответ
    неточен снизу — аргумент, которого тело не касается вовсе, невидим, — и
    потому сверяется только в одну сторону: мы кладём МЕНЬШЕ, чем оригинал
    читает. Обратное с этим свидетельством недоказуемо.

Уборка стека у вызывающего для этого не годится, и первый прогон это показал.
`add esp,N` снимает всё накопленное, а не аргументы одного вызова: MSVC
откладывает уборку и сливает её, а слот умеет переиспользовать — в
`0x00518A70` тот же `push edi` служит аргументом `0x006CBE20` и третьим
аргументом `bStrCat`. Число оттуда выходит верхней границей, а не числом:
`tolower` (`0x007C5F80`) читает ровно `[ebp+0x8]`, а у вызывающих стои́т
`add esp,0x8`, и один аргумент объявлялся двумя.

Регистровые аргументы вычитаются из нашей стороны, а не прибавляются к их:
`this` у thiscall, `ecx`/`edx` у fastcall, первые три у `NFS_REGPARM3`.
Переменное число аргументов (`...`) не сверяется — у `bSPrintf` числа нет.

Расхождения разделены по знаку, потому что цена у них разная:

  * **меньше, чем у оригинала** — вызванный читает со стека мусор, а у stdcall
    и thiscall ещё и снимает больше, чем мы положили: кадр вызывающего уезжает;
  * **больше** — у cdecl безвредно (лишнее уберём сами), у stdcall и thiscall
    кадр уезжает в другую сторону.
"""

from __future__ import annotations

import itertools
import re
import subprocess
from pathlib import Path

from .binary import Binary
from .cppsrc import strip_comments
from .disasm import Insn, disassemble
from . import cppsrc
from .livein import (_ORIGINAL_AT, _ORIGINAL_AT_NAMED, _convention,
                     aliases, sources)  # noqa: F401

__all__ = ["sources", "declared_sites", "stack_args", "from_ret",
           "from_callers", "load_baseline"]


def declared_sites(paths: list[Path],
                   root: Path) -> tuple[list[tuple[int, str, str, int]], int]:
    """Каждый `CodeAt<...>(адрес)`: адрес, сигнатура, файл, строка.

    Псевдоним разрешается ровно так же, как в `livein.call_sites`: ближайшим
    ПРЕДШЕСТВУЮЩИМ объявлением, потому что `using Fn = ...` пишется заново в
    каждой функции.
    """
    seen: dict[tuple[int, str, str, int], None] = {}
    unresolved = 0
    # Ширины структур по значению собираются один раз на прогон: параметр
    # такого вида занимает на стеке не слово, и без его определения вопрос о
    # числе аргументов задать нельзя вовсе.
    STRUCTS.update(struct_widths(paths, root))
    # Имя вместо литерала: константа файла и нетиповой параметр шаблона.
    # См. `cppsrc.name_resolver` -- дыра, закрытая 7 сентября 2026.
    insts = cppsrc.instantiations(root / "src")
    # Вызов по имени -- адрес тела в `NFS_BIND_CODE`; см. `cppsrc.NAMED_CALL`.
    bodies = cppsrc.replaced_bodies(root / "src")
    for path in paths:
        text = strip_comments(
            path.read_text(encoding="utf-8", errors="replace"))
        alias_list = aliases(text)
        resolve = cppsrc.name_resolver(text, insts)
        named = cppsrc.named_resolver(text, bodies)
        for m in itertools.chain(_ORIGINAL_AT.finditer(text),
                                 _ORIGINAL_AT_NAMED.finditer(text),
                                 cppsrc.NAMED_CALL.finditer(text)):
            signature = m.group(1).strip()
            for _ in range(8):
                nearest = None
                short = signature.rsplit("::", 1)[-1]
                for start, name, value in alias_list:
                    if start < m.start() and name == signature:
                        nearest = value
                if nearest is None:
                    for start, name, value in alias_list:
                        if start < m.start() and name == short:
                            nearest = value
                if nearest is None:
                    break
                signature = nearest.strip()
            if "(" not in signature:
                unresolved += 1
                continue
            line = text.count("\n", 0, m.start()) + 1
            written = m.group(2)
            if m.re is cppsrc.NAMED_CALL:
                addresses = named(written, m.start())
            elif written.lower().startswith("0x"):
                addresses = [int(written.rstrip("uUlL"), 16)]
            else:
                addresses = resolve(written, m.start())
            for address in addresses:
                seen[(address, " ".join(signature.split()),
                      str(path.relative_to(root)), line)] = None
    return sorted(seen), unresolved


def _parameter_list(signature: str) -> str | None:
    """Текст между скобками списка параметров.

    Первая группа на нулевой глубине — она и есть список, кроме случая
    указателя на функцию (`void (*)(int)`), где первая группа держит звёздочку.
    """
    depth = 0
    start = -1
    for i, ch in enumerate(signature):
        if ch == "(":
            if depth == 0:
                start = i
            depth += 1
        elif ch == ")":
            depth -= 1
            if depth == 0 and start >= 0:
                inner = signature[start + 1:i].strip()
                if inner.startswith("*") or inner == "":
                    if inner.startswith("*"):
                        continue
                return inner
    return None


def _split(text: str) -> list[str]:
    """Разбить список параметров по запятым нулевой глубины."""
    out: list[str] = []
    depth = 0
    piece = ""
    for ch in text:
        if ch in "(<[":
            depth += 1
        elif ch in ")>]":
            depth -= 1
        if ch == "," and depth == 0:
            out.append(piece.strip())
            piece = ""
        else:
            piece += ch
    if piece.strip():
        out.append(piece.strip())
    return out


# Скаляры, ширину которых на стеке мы знаем наверняка. Всё прочее -- скорее
# всего структура по значению, и слов она занимает столько, сколько в ней
# байт: `Quad first, Quad second, Quad third` у 0x00469B90 -- это двенадцать
# слов, а не три, и `SessionRecord` у 0x0053F1A0 -- сто пятьдесят семь.
# Считать такую подпись нельзя, и она уходит в неразобранные.
# Имя типа пишется у нас и от корня -- `::nfs::attrib::CollectionHandle*`, --
# и без ведущего `::` в образце такой указатель не совпадал ни разу: 46 мест из
# 59, стоявших в счётчике «подпись не разобрана», были им. Указатель на что бы
# то ни было -- всегда одно слово, и настоящий остаток счётчика не в нём, а в
# структурах по значению.
_ONE_WORD = re.compile(
    r"^(?:const\s+|volatile\s+|struct\s+|class\s+|unsigned\s+|signed\s+)*"
    r"(?:void|bool|char|short|int|long|float|wchar_t|size_t|unsigned|signed"
    r"|(?:::)?[A-Za-z_][\w:]*)\s*[*&]")
# `long` стои́т здесь наравне с `int`: у i686-w64-mingw32 он четырёхбайтовый,
# и восьмибайтовый вариант ловится выше `_TWO_WORDS`. Пока его тут не было,
# `long(int, long, int)` уходила в «подпись не разобрана» -- то есть в долг, а
# не в проверку.
#
# `va_list` -- одно слово по той же причине: у mingw это `__builtin_va_list`,
# то есть `char*`. Список аргументов за ним переменный, но сам он на стеке
# занимает ровно указатель, и вызов с ним сверяется как обычный.
_SCALAR = re.compile(
    r"^(?:const\s+|volatile\s+)*"
    r"(?:(?:unsigned|signed)(?:\s+(?:char|short|int|long))?"
    r"|bool|char|short|int|long|float|wchar_t"
    r"|va_list|__builtin_va_list)"
    r"(?:\s+[A-Za-z_]\w*)?\s*$")
_TWO_WORDS = re.compile(
    r"^(?:const\s+|volatile\s+)*"
    r"(?:double|long\s+double|(?:unsigned\s+|signed\s+)?long\s+long"
    r"|__int64|long\s+double)"
    r"(?:\s+[A-Za-z_]\w*)?\s*$")


# Ширина скалярного члена структуры в байтах. Всё, чего здесь нет -- битовое
# поле, объединение, вложенная структура, метод, -- повод отказаться от всего
# определения, а не угадать его размер.
_MEMBER_WIDTH = {
    "bool": 1, "char": 1, "signed char": 1, "unsigned char": 1,
    "short": 2, "unsigned short": 2, "signed short": 2, "wchar_t": 2,
    "int": 4, "unsigned": 4, "unsigned int": 4, "signed int": 4,
    "long": 4, "unsigned long": 4, "signed long": 4, "float": 4,
    "double": 8, "long long": 8, "unsigned long long": 8,
    "signed long long": 8, "long double": 12,
}
_MEMBER = re.compile(
    r"^(?P<type>[A-Za-z_][\w:\s]*?)\s*(?P<star>\*+)?\s*"
    r"(?P<name>[A-Za-z_]\w*)\s*(?:\[\s*(?P<count>[^\]]+?)\s*\])?"
    r"\s*;\s*$")
_STRUCT = re.compile(r"\bstruct\s+([A-Za-z_]\w*)\s*(?:final\s*)?\{")
# Граница массива пишется и константой файла: `unsigned word[kRecordWords];`
# при `constexpr unsigned kRecordWords = 0x47u;`. Та же подстановка, что уже
# делает `make types` для смещения.
_FILE_CONST = re.compile(
    r"\bconst(?:expr)?\s+(?:unsigned|int|short|long|size_t)[\w\s]*?"
    r"\b([A-Za-z_]\w*)\s*=\s*(0x[0-9a-fA-F]+|\d+)[uU]?[lL]*\s*;")


def _struct_words(text: str,
                  consts: dict[str, int] | None = None) -> int | None:
    """Сколько слов занимает структура, чьё тело передано текстом.

    None -- в теле есть то, чего разбор не знает. Отказ здесь честнее догадки:
    неверная ширина даёт расхождение из ничего в той самой проверке, ради
    которой всё написано.
    """
    total = 0
    align = 1
    for line in text.splitlines():
        line = " ".join(line.split())
        if not line or line == "{" or line == "}":
            continue
        found = _MEMBER.match(line)
        if found is None:
            return None
        kind = " ".join(found.group("type").split())
        kind = re.sub(r"^(?:const|volatile)\s+", "", kind)
        if found.group("star"):
            width = 4  # указатель на что бы то ни было -- одно слово
        elif kind in _MEMBER_WIDTH:
            width = _MEMBER_WIDTH[kind]
        else:
            return None
        count = found.group("count")
        if count is None:
            items = 1
        else:
            count = count.strip().rstrip("uUlL")
            if re.fullmatch(r"0x[0-9a-fA-F]+|\d+", count):
                items = int(count, 0)
            elif consts and count in consts:
                items = consts[count]
            else:
                return None
        step = min(width, 4)
        align = max(align, step)
        total = (total + step - 1) // step * step
        total += width * items
    if total == 0:
        return None
    total = (total + align - 1) // align * align
    return (total + 3) // 4


def struct_widths(paths: list[Path],
                  root: Path) -> dict[tuple[str, str], int | None]:
    """Карта «(файл, имя структуры) -> ширина в словах».

    Ключ полный намеренно. `Record` определён в дереве пять раз, и все пять
    разные -- от шести слов в `attrib/recordshares.cpp` до 0x40A байт в
    `net/telemetry.cpp`. Сложить их в один ключ значило бы проверять место
    чужой шириной: та же ошибка, что однажды смешала инстанцирования тёзок
    шаблонов, и здесь она даёт расхождение из ничего.
    """
    out: dict[tuple[str, str], int | None] = {}
    for path in paths:
        text = strip_comments(
            path.read_text(encoding="utf-8", errors="replace"))
        consts = {m.group(1): int(m.group(2), 0)
                  for m in _FILE_CONST.finditer(text)}
        where = str(path.relative_to(root))
        for m in _STRUCT.finditer(text):
            depth = 0
            at = m.end() - 1
            while at < len(text):
                if text[at] == "{":
                    depth += 1
                elif text[at] == "}":
                    depth -= 1
                    if depth == 0:
                        break
                at += 1
            body = text[m.end():at]
            out[(where, m.group(1))] = _struct_words(body, consts)
    return out


# Ширины структур по значению: заполняется `declared_sites` один раз на
# прогон. Ключ -- пара «файл, имя»: см. `struct_widths`.
STRUCTS: dict[tuple[str, str], int | None] = {}


def _words(parameter: str, where: str | None = None) -> int | None:
    """Сколько слов параметр занимает на стеке. None — не разобрано.

    `where` — файл, в котором написано объявление: имя структуры само по себе
    в этом дереве не единственно, и ширину надо спрашивать у определения,
    стоящего рядом с подписью, а не у первого попавшегося тёзки.
    """
    text = " ".join(parameter.split())
    if "(" in text and "*" in text:
        return 1  # указатель на функцию
    if _ONE_WORD.match(text):
        return 1
    if _TWO_WORDS.match(text):
        return 2
    if _SCALAR.match(text):
        return 1
    # Структура по значению: её ширину видно в определении, если оно у нас
    # есть и однозначно. Имя берётся первым словом -- за ним может стоять имя
    # параметра, а может не стоять ничего.
    parts = text.split()
    name = parts[0] if parts else ""
    if name in ("const", "volatile") and len(parts) > 1:
        name = parts[1]
    return STRUCTS.get((where, name)) if where else None


# Вариадический вызов -- это не долг разбора, а отсутствие вопроса: число
# аргументов у него не задано ни подписью, ни оригиналом, и сверять нечего.
# Пока он шёл общим `None`, 119 таких вызовов из 134 стояли в счётчике
# «подпись не разобрана» и делали его нечитаемым: настоящий остаток там
# восемь структур по значению.
VARIADIC = -1


def stack_args(signature: str, where: str | None = None) -> int | None:
    """Сколько слов наше объявление кладёт на стек.

    None — разобрать не удалось (структура по значению); `VARIADIC` — вопроса
    нет вовсе. `where` — файл объявления: по нему ищется определение структуры.
    """
    # `__attribute__((...))` в голове -- не список параметров, а атрибут, и
    # первая группа скобок на нулевой глубине принадлежала ему: подпись с
    # сырым `regparm(1)` уходила в «не разобрано» целиком. Само число
    # регистровых аргументов при этом существенно и снимается ниже.
    regparm = _RAW_REGPARM.search(signature)
    signature = _ATTRIBUTE.sub(" ", signature)
    inner = _parameter_list(signature)
    if inner is None:
        return None
    if "..." in inner:
        return VARIADIC  # переменное число: у `bSPrintf` его нет и у оригинала
    if inner == "" or inner == "void":
        count = 0
    else:
        count = 0
        for piece in _split(inner):
            words = _words(piece, where)
            if words is None:
                return None  # структура по значению: её ширина нам не видна
            count += words
    convention = _convention(signature)
    if convention in ("NFS_THISCALL", "NFS_FASTCALL"):
        # Оба несут первый аргумент в ecx; fastcall — ещё и второй в edx.
        count -= 2 if convention == "NFS_FASTCALL" else 1
    elif convention == "NFS_REGPARM3":
        count -= 3
    elif regparm:
        count -= int(regparm.group(1))
    return max(count, 0)


# Атрибут в голове объявления и число регистровых аргументов в нём.
# Скобки считаются, а не ищутся нежадно: у `__attribute__((regparm(1)))`
# первая пара `))` стои́т внутри, и нежадный образец оставлял за собой
# висячую скобку, которая ломала разбор списка не хуже самого атрибута.
_ATTRIBUTE = re.compile(
    r"__attribute__\s*\(\((?:[^()]|\([^()]*\))*\)\)")
_RAW_REGPARM = re.compile(r"regparm\s*\(\s*(\d+)\s*\)")

_RET_IMM = re.compile(r"^0x([0-9a-fA-F]+)$")


def _body(binary: Binary, va: int, end: int,
          insns: dict[int, Insn] | None) -> list[Insn]:
    """Инструкции отрезка. Готовый указатель на общий разбор -- без objdump.

    Отдельный запуск objdump на отрезок стои́т тысячные доли секунды, но
    вызовов у нас три тысячи: первый прогон не кончился и за десять минут.
    Общий проход по .text уже делает `livein.Analysis`, и здесь берётся он же.
    """
    if insns is None:
        return disassemble(binary, va, end)
    out: list[Insn] = []
    at = va
    while at < end:
        insn = insns.get(at)
        if insn is None:
            break
        out.append(insn)
        at = insn.end
    if not out:
        # Общий проход по .text идёт подряд и на данных между телами теряет
        # границу инструкции; в пяти местах начало тела не совпало с ней, и
        # отрезок выходил пустым -- то есть «свидетельства нет» вместо
        # ответа. Свой разбор от самого адреса такой рассинхронизации не
        # знает, и цена его здесь — пять тел на прогон.
        out = disassemble(binary, va, end)
    # Выравнивающий паддинг за концом тела — не инструкция тела. У
    # `0x0058c930` за хвостовым `jmp 0x5a0710` стои́т один `nop`, и последней
    # инструкцией тела он и оказывался: хвост объявлялся непрослеженным, а
    # свидетельство лежало одним переходом дальше.
    while out and out[-1].mnem in ("nop", "int3"):
        out.pop()
    return out


def from_ret(binary: Binary, va: int, end: int,
             insns: dict[int, Insn] | None = None) -> int | None:
    """Число стековых аргументов по операнду `ret`, если он есть."""
    answer: set[int] = set()
    for insn in _body(binary, va, end, insns):
        if insn.mnem != "ret":
            continue
        if not insn.ops.strip():
            return 0  # голый `ret` — cdecl, число знает только вызывающий
        m = _RET_IMM.match(insn.ops.strip())
        if m is None:
            return None
        answer.add(int(m.group(1), 16) // 4)
    if len(answer) != 1:
        return None
    return next(iter(answer))


_MEM = re.compile(r"\[(esp|ebp)((?:[+-]0x[0-9a-fA-F]+)?)\]")


def _delta_change(mnem: str, ops: str) -> int | None:
    """На сколько инструкция сдвигает esp. None — сдвиг неизвестен."""
    if mnem == "push":
        return 4
    if mnem == "pop":
        return -4
    if mnem in ("pusha", "pushad"):
        return 32
    if mnem in ("popa", "popad"):
        return -32
    if mnem in ("pushf", "pushfd"):
        return 4
    if mnem in ("popf", "popfd"):
        return -4
    # `esp` внутри скобок -- это чтение кадра, а не сдвиг: `mov edx,[esp+0x10]`
    # ничего не двигает. Без этого различия смещение обнулялось на первом же
    # обращении к аргументу, и bStrCat читал два слова вместо трёх.
    outside = re.sub(r"\[[^\]]*\]", "", ops)
    if "esp" not in outside:
        return 0
    if mnem in ("sub", "add"):
        m = re.fullmatch(r"esp,0x([0-9a-fA-F]+)", ops.strip())
        if m is None:
            return None
        value = int(m.group(1), 16)
        return value if mnem == "sub" else -value
    if mnem == "cmp" or mnem == "test":
        return 0
    # `mov esp,ebp`, `and esp,-16`, `lea esp,[...]`, `leave`, `enter`: дальше
    # положение кадра неизвестно.
    return None


_TAIL_TARGET = re.compile(r"^0x([0-9a-fA-F]+)$")


def from_tail(binary: Binary, va: int, end: int,
              insns: dict[int, Insn] | None,
              bounds, depth: int = 3) -> tuple[int, str] | None:
    """Свидетельство цели хвостового перехода.

    Тело, у которого своего `ret` нет вовсе, кончается переходом в чужое: стек
    при этом не тронут, и цель видит ровно тот кадр, что положил наш
    вызывающий. Значит её свидетельство -- и наше: `ret N` у stdcall-цели
    снимает те же N слов, а чтения кадра у cdecl-цели считают те же аргументы.

    Пока этого не было, 74 вызова по адресу стояли в счётчике «свидетельства
    нет» -- то есть числились долгом, тогда как ответ лежал одним переходом
    дальше.
    """
    if depth <= 0:
        return None
    body = _body(binary, va, end, insns)
    if not body:
        return None
    last = body[-1]
    if last.mnem != "jmp":
        return None
    m = _TAIL_TARGET.match((last.ops or "").strip())
    if m is None:
        return None
    target = int(m.group(1), 16)
    if va <= target < end:      # переход внутрь себя -- не хвостовой
        return None
    target_end = bounds(target)
    if target_end is None:
        return None
    byret = from_ret(binary, target, target_end, insns)
    if byret:
        return byret, "операнд `ret` цели перехода"
    byframe = from_frame(binary, target, target_end, insns)
    if byframe is not None:
        return byframe, "цель перехода читает"
    return from_tail(binary, target, target_end, insns, bounds, depth - 1)


_IMPORT_TAIL = re.compile(r"^DWORD PTR ds:0x([0-9a-fA-F]+)$")


def _import_slots(binary: Binary) -> set[int]:
    """Адреса слотов IAT. Считаются один раз на прогон."""
    cached = getattr(binary, "_arity_iat", None)
    if cached is None:
        cached = {slot for slot, _dll, _name in binary.imports()}
        setattr(binary, "_arity_iat", cached)
    return cached


_CALL_DIRECT = re.compile(r"^0x([0-9a-fA-F]+)$")
_MOV_EAX_IMM = re.compile(r"^eax,0x([0-9a-fA-F]+)$")


def _is_stack_probe(binary: Binary, target: int,
                    insns: dict[int, Insn]) -> bool:
    """`_alloca_probe` (`_chkstk` у MSVC): вызов, опускающий `esp` на `eax`.

    Для разбора кадра это не вызов, а `sub esp,eax`: адрес возврата он
    сохраняет, а место под локальные слоты открывает. Считать его нулевым
    сдвигом нельзя -- тогда весь выделенный им блок выглядит слотами
    ВХОДЯЩЕГО кадра. `0x0084C1E0` объявлялась читающей девять аргументов при
    пяти, и «девятым» был её собственный `[esp+0x34]`.

    Узнаётся по телу, а не по адресу: голова `cmp eax,0x1000` и `xchg esp,eax`
    ниже по ветви малого размера. В розничном образе такой ровно один --
    `0x007C94B0` с 39 местами вызова.
    """
    memo = getattr(binary, "_arity_probes", None)
    if memo is None:
        memo = {}
        setattr(binary, "_arity_probes", memo)
    known = memo.get(target)
    if known is not None:
        return known

    head = insns.get(target)
    answer = False
    if head is not None and head.mnem == "cmp" and head.ops.strip() == "eax,0x1000":
        at = head.end
        for _ in range(24):
            insn = insns.get(at)
            if insn is None:
                break
            if insn.mnem == "xchg" and "esp" in insn.ops and "eax" in insn.ops:
                answer = True
                break
            at = insn.end
    memo[target] = answer
    return answer


def no_evidence_reason(binary: Binary, va: int, end: int,
                       insns: dict[int, Insn] | None,
                       bounds=None, depth: int = 3) -> str:
    """Почему у оригинала нет свидетельства о числе аргументов.

    Разделять их надо, потому что долг здесь только один из двух. Голый `ret`
    у тела, которое кадра не касается, -- это не дыра разбора, а отсутствие
    свидетеля: аргумент, которого никто не читает, невидим по построению, и
    при cdecl он же безвреден -- стек убирает вызывающий, и лишнее слово ни
    во что не упирается. Непрослеженный хвостовой переход -- другое дело: там
    ответ существует, просто мы до него не дошли.
    """
    body = _body(binary, va, end, insns)
    if not body:
        return "тело пусто"
    rets = [i for i in body if i.mnem == "ret"]
    if not rets:
        # Переходник к импорту: `jmp DWORD PTR ds:0x890470`. Свидетельства о
        # числе аргументов у него нет и быть не может -- подпись принадлежит
        # чужой DLL, а не образу, -- и долгом разбора это не является. Из 92
        # «непрослеженных хвостов» 8 сентября 2026 такими были почти все, и в
        # общем счёте они делали остаток нечитаемым.
        last = body[-1]
        if last.mnem == "jmp":
            ops = (last.ops or "").strip()
            m = _IMPORT_TAIL.match(ops)
            if m is not None and int(m.group(1), 16) in _import_slots(binary):
                return "цель — импорт"
            # Косвенный хвост: таблица `switch` (`jmp DWORD PTR
            # [eax*4+0x7c48a0]`) или слот вне IAT. Адреса у такого перехода
            # нет по построению — то же правило, что записано у слота таблицы
            # в docs/CHECKS.md, — и дырой разбора он не является.
            # Слот записываемых данных, которого нет в IAT, ведёт себя
            # так же: `ds:0x907fac` лежит в `.data` и держит `0x007f10e8`,
            # переписать его волен кто угодно.
            if "[" in ops or m is not None:
                return "хвост косвенный"
            # Хвост прослежен, а свидетельства нет и у цели. Причина тогда
            # принадлежит ей, а не переходу: `0x0059bff0` уходит в
            # `0x00593b10`, у которой голый `ret` и кадра она не касается.
            # Без этой передачи такой случай числился дырой разбора, тогда как
            # разбор дошёл до конца и ответа там нет.
            target = _TAIL_TARGET.match(ops)
            if target is not None:
                where = int(target.group(1), 16)
                if va <= where < end:
                    # Переход назад внутрь себя: тело кончается циклом и
                    # своего `ret` не имеет вовсе. Ответа тут нет и не будет.
                    return "выхода нет"
                if bounds is not None and depth > 0:
                    target_end = bounds(where)
                    if target_end is not None:
                        return no_evidence_reason(binary, where, target_end,
                                                  insns, bounds, depth - 1)
                    # Цель лежит в середине чужого тела: `0x0085eaec` уходит
                    # на `0x007d893e` при теле, начатом с `0x007d8900`. Кадр,
                    # который она там видит, — не свежий, и её
                    # свидетельство наше число не описывает.
                    return "хвост в середину тела"
        else:
            # Последняя инструкция — не переход и не `ret`: тело в базе
            # обрезано и продолжается за своей границей (`0x007594a0`
            # кончается на `mov ebp,0x4`, за которым идёт выравнивание).
            # Это долг разметки, а не разбора.
            return "тело обрезано"
        return "хвост не прослежен"
    if all(not (i.ops or "").strip() for i in rets):
        return "кадра не касается"
    return "операнд `ret` неоднозначен"


def from_frame(binary: Binary, va: int, end: int,
               insns: dict[int, Insn]) -> int | None:
    """Номер самого дальнего аргумента, к которому тело обращается.

    Ответ -- нижняя граница числа аргументов: слот, которого тело не касается,
    отсюда не виден. Считается по потоку управления, а не подряд: смещение
    esp у второй ветви своё, и линейный проход приписал бы ей чужое. Блок,
    в который пришли с двумя разными смещениями, обрывает разбор -- такой
    ответ доверия не заслуживает.

    У кадра с `ebp` обращения вида `[ebp+K]` от смещения не зависят вовсе, и
    они же у MSVC несут аргументы: `[ebp+0x8]` -- первый.
    """
    entry = insns.get(va)
    if entry is None:
        return None

    # Канонический пролог: `push ebp; mov ebp,esp`. Только при нём ebp держит
    # кадр, и только тогда `[ebp+K]` можно читать как аргумент.
    #
    # Держит он его при этом не до конца тела. У выровненного кадра
    # (`push ebp; mov ebp,esp; and esp,-8`) MSVC сохраняет ebp вторым `push` и
    # дальше берёт его под обычный регистр: `mov ebp,ecx` у 0x00554AD0 и
    # 0x005400B0. Всё, что читается через ebp после этого, -- поля объекта, а
    # не аргументы, и без этого правила обе функции объявлялись читающими
    # десять и три аргумента там, где стековых у них нет вовсе.
    framed_at_entry = False
    second = insns.get(entry.end)
    if (entry.mnem == "push" and entry.ops.strip() == "ebp"
            and second is not None and second.mnem == "mov"
            and second.ops.strip() == "ebp,esp"):
        framed_at_entry = True

    furthest = 0
    seen: dict[int, int] = {va: 0}
    queue: list[tuple[int, int, bool]] = [(va, 0, framed_at_entry)]
    steps = 0
    while queue:
        at, delta, framed = queue.pop()
        previous: Insn | None = None
        while True:
            steps += 1
            if steps > 4000:
                return None
            if at >= end or at < va:
                break
            insn = insns.get(at)
            if insn is None:
                break

            # `lea` берёт АДРЕС слота, а не значение, и у переменного числа
            # аргументов это ровно `va_start`: адрес за последним именованным.
            # Считать его чтением значит приписывать каждой такой функции один
            # лишний аргумент -- так выходили одиннадцать находок из четырнадцати,
            # от `0x00464780` до `0x00598FA0`. Ответ и без него нижняя граница,
            # а это здесь и нужно.
            for who, offset in ([] if insn.mnem == "lea"
                                else _MEM.findall(insn.ops)):
                if who == "ebp":
                    if not framed:
                        continue
                    value = int(offset, 16) if offset else 0
                    if offset.startswith("-"):
                        value = -int(offset[1:], 16)
                    if value < 8:
                        continue
                    index, rest = divmod(value - 4, 4)
                else:
                    if delta is None:
                        continue
                    value = int(offset, 16) if offset else 0
                    if offset.startswith("-"):
                        value = -int(offset[1:], 16)
                    index, rest = divmod(value - delta, 4)
                if rest == 0 and 0 < index <= 64:
                    furthest = max(furthest, index)

            if insn.mnem in ("ret", "retf", "iret", "iretd", "ud2", "hlt"):
                break

            # Запись в ebp кончает кадр: дальше это обычный регистр.
            # Кроме самого пролога -- `mov ebp,esp` его и заводит.
            if framed and at != entry.end:
                target_operand = re.sub(r"\[[^\]]*\]", "", insn.ops)
                target_operand = target_operand.split(",")[0].strip()
                if target_operand == "ebp" and insn.mnem not in (
                        "push", "cmp", "test"):
                    framed = False
                elif insn.mnem in ("leave", "popa", "popad"):
                    framed = False

            move = _delta_change(insn.mnem, insn.ops)

            # Вызов зонда стека -- это `sub esp,eax`, и число берётся у
            # непосредственно предшествующего `mov eax,imm`: так его и пишет
            # MSVC. Пришло оно иначе -- сдвиг неизвестен, и это честнее нуля:
            # ответ проверки нижняя граница по построению.
            if insn.mnem == "call":
                hit = _CALL_DIRECT.fullmatch(insn.ops.strip())
                if hit is not None and _is_stack_probe(
                        binary, int(hit.group(1), 16), insns):
                    loaded = (_MOV_EAX_IMM.fullmatch(previous.ops.strip())
                              if previous is not None
                              and previous.mnem == "mov" else None)
                    move = int(loaded.group(1), 16) if loaded else None
            after = None if move is None or delta is None else delta + move

            target = None
            if insn.mnem.startswith("j") or insn.mnem == "loop":
                m = re.fullmatch(r"0x([0-9a-fA-F]+)", insn.ops.strip())
                if m is None:
                    # Косвенный переход: куда он ведёт, отсюда не видно.
                    return None
                target = int(m.group(1), 16)
                if not (va <= target < end):
                    break  # хвостовой переход наружу -- это уже чужой кадр
                if seen.get(target, after) != after:
                    return None  # два разных смещения в одном месте
                if target not in seen:
                    seen[target] = after
                    queue.append((target, after, framed))
                if insn.mnem == "jmp":
                    break

            previous = insn
            at = insn.end
            delta = after
            if seen.get(at, delta) != delta and at in seen:
                return None
            seen.setdefault(at, delta)
    return furthest


# "  701fc1a0:\tb8 f0 8d 45 00       \tmov    $0x458df0,%eax"
_ASM = re.compile(r"^\s*[0-9a-fA-F]+:\t[0-9a-fA-F ]+\t(\S+)\s*(.*)$")
_MOV_IMM = re.compile(r"^\$0x([0-9a-fA-F]+),%(e[a-ds][xip])$")
_BYTES_ONLY = re.compile(r"^\s*[0-9a-fA-F]+:\t[0-9a-fA-F ]+$")
# Регистр-приёмник инструкции AT&T (последний операнд) -- как 32-битный.
_DEST = re.compile(r",%([a-d][lhx]|e[a-ds][xip]|[sd]il?|[sb]p)$")
_WIDE = {"al": "eax", "ah": "eax", "ax": "eax", "bl": "ebx", "bh": "ebx",
         "bx": "ebx", "cl": "ecx", "ch": "ecx", "cx": "ecx", "dl": "edx",
         "dh": "edx", "dx": "edx", "si": "esi", "sil": "esi", "di": "edi",
         "dil": "edi", "sp": "esp", "bp": "ebp"}


def tail_jump_targets(asi: Path) -> set[int]:
    """Адреса игры, на которые наш модуль уходит ХВОСТОВЫМ переходом.

    Обёртка над голым `jmp` цели -- это весь `msvc/relay.cpp`, двести с
    лишним штук, -- объявлена по операнду `ret` цели, а не по тому, сколько
    слов цель читает. Расхождением это не является, и разобрано было 29
    августа: при -O3 GCC собирает такую обёртку в `mov eax,АДРЕС; jmp eax`,
    который `esp` не трогает вовсе. Адрес возврата и аргументы вызывающего
    остаются на местах, и цель видит ровно тот же стек, что видела при голом
    `jmp` оригинала, — сколько бы слов она ни читала.

    Существен здесь не вид подписи, а вид собранного тела: стои́т арности
    разойтись так, что хвостовой переход невозможен, и GCC строит кадр
    (`sub esp,N; … call`), а тогда цель получает стек обёртки. Поэтому
    спрашивается модуль, а не исходник.
    """
    out: set[int] = set()
    try:
        text = subprocess.run(
            ["i686-w64-mingw32-objdump", "-d", str(asi)],
            capture_output=True, text=True, check=True).stdout
    except (OSError, subprocess.CalledProcessError):
        return out
    # Адрес в регистре держится до записи в этот регистр и до любой
    # передачи управления: загрузку адреса наша сборка (своего exe --
    # вставкой `movl $nfs_code_N`) ставит не обязательно вплотную к
    # `jmp`, и регистр бывает любым.
    held: dict[str, int] = {}
    for line in text.splitlines():
        m = _ASM.match(line)
        if m is None:
            # Продолжение байт длинной инструкции -- не граница.
            if not _BYTES_ONLY.match(line):
                held.clear()
            continue
        mnem, ops = m.group(1), m.group(2).split("#")[0].strip()
        if mnem == "mov":
            imm = _MOV_IMM.match(ops)
            if imm:
                held[imm.group(2)] = int(imm.group(1), 16)
                continue
        if mnem == "jmp" and ops.lstrip("*").startswith("%"):
            reg = ops.lstrip("*%")
            if reg in held:
                out.add(held[reg])
        if mnem.startswith(("j", "call", "ret", "loop")):
            held.clear()
            continue
        dest = _DEST.search("," + ops if mnem == "pop" else ops)
        if dest:
            held.pop(_WIDE.get(dest.group(1), dest.group(1)), None)
        if mnem in ("xchg", "cmpxchg", "xadd"):
            held.clear()
        elif mnem == "imul" and "," in ops:
            # `imul $0x16,0x4(%esp),%eax` -- приёмник назван, он снят выше.
            pass
        elif mnem in ("mul", "imul", "div", "idiv", "cltd", "cdq",
                      "rdtsc", "cpuid", "stos", "lods", "movs", "rep",
                      "popa", "leave"):
            # Приёмник неявный: eax/edx, esi/edi/ecx -- не гадать.
            held.clear()
    return out


def load_baseline(path: Path) -> set[tuple[int, int]]:
    """Законный остаток: строка «0xАДРЕС число» гасит ровно одну пару."""
    out: set[tuple[int, int]] = set()
    if not path.exists():
        return out
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        parts = line.split()
        out.add((int(parts[0], 16), int(parts[1])))
    return out

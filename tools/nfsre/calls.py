"""Структура вызовов: кого зовёт оригинал и кого зовём мы.

Двадцать четвёртая проверка, заведённая 7 сентября 2026. Все двадцать три
предыдущие спрашивают про **границу** — соглашение, число аргументов, ширину
ответа, набор регистров, предел записи. Про то, из чего тело собрано изнутри,
спрашивает одна `polarity`, и спрашивает она про **значение**: какое выражение
уходит вызывающему. Кого тело зовёт по дороге, не спрашивал никто.

Вопрос этот не про корректность. Подмена, которая считает то же самое своим
кодом там, где оригинал звал помощника, отвечает верно, и все проверки на ней
молчат по праву. Он про **расхождение, которое растёт молча**: MSVC 7.1
разворачивал таблицу из ста одинаковых конструкций в сто вызовов, а мы пишем
цикл; GCC при `-O3` инлайнит то, что MSVC оставил вызовом, и выносит в
`.constprop`-клон то, что MSVC держал на месте. На 46 % покрытия таких тел
2 617 из 36 528; к полному покрытию их будет около пяти тысяч семисот, и без
счётчика ни одно из них не будет отличимо от сознательного решения.

Отсюда её устройство: она ничего не предлагает чинить. Она отвечает, сколько
тел зовут ровно то же, что и оригинал, и печатает остальные — чтобы партия,
добавившая расхождение, показала это в тот же день, а не через полгода.

Обе стороны приводятся к одному словарю — **адресам игры**:

* прямой `call rel32` оригинала — адрес игры как есть;
* наш прямой `call` в модуле ведёт в символ модуля; если этот символ несёт
  `NFS_BIND_CODE`, он и есть тот же адрес игры. Если не несёт — это наш
  помощник, у оригинала соответствия ему нет вовсе, и он считается отдельно;
* наш `mov eax,0xАДРЕС; call eax` — это `CodeAt`/`OriginalAt`, то есть вызов,
  который оригинал делает прямым `call`. Без приведения этой пары к адресу
  граница «наш код / чужой» даёт ложное расхождение у половины дерева: на
  первом замере 7 сентября так потерялось 12 834 тела из 36 528;
* **хвостовой переход — это вызов** с немедленным возвратом, и считается им с
  обеих сторон. Иначе обёртка на голый `jmp` (весь `msvc/relay.cpp`, двести с
  лишним штук) выглядела бы телом без единого вызова у оригинала и у нас.

Четыре приведения сверх этого разобраны у своих мест в коде, и без каждого
проверка врёт целыми классами: имя, несущее адрес (`tagged_address` — 549
вызовов); копия и переходник (`twins.canon`, тот же, что у `polarity` — 1 229
тел); свёрнутое звено, то есть обёртка, чью цель мы зовём напрямую
(`fold_links` — 881 пара); и подменённый переходник, у которого сверяются обе
стороны, потому что наше тело для него законно и перебросом, и телом цели
(142 тела).

Косвенный вызов (`call DWORD PTR [eax+0x34]`, слот таблицы) к адресу не
приводится ни у кого — у него адреса нет по построению, о чём записано
отдельным правилом в docs/CHECKS.md. Он считается числом, и сравниваются числа:
слот против слота — не расхождение, слот против прямого вызова — расхождение.

Чего проверка не видит, и это надо помнить:

* **порядок вызовов**. Сравниваются мультимножества, а не последовательности.
  Тело, которое зовёт то же самое в другом порядке, здесь молчит; про порядок
  спрашивает `polarity` там, где он влияет на ответ;
* **вызов через переменную**. `mov eax,[esi+0x10]; call eax` — тот же слот
  таблицы, только через регистр, и адреса у него нет;
* **инлайн вглубь**. Если оригинал звал X, а X звал Y, и мы заинлайнили обоих,
  расхождение будет одно (потерян X), а не два. Это верно по существу: Y мы
  и не должны были звать;
* **границы тела нашей стороны**. Символ модуля кончается там, где начинается
  следующий; `.cold`-часть, вынесенная GCC наружу, читается как отдельное тело,
  и переход в неё считается хвостовым вызовом помощника. Такие видны в счётчике
  помощников по имени с суффиксом `[clone`.
"""

from __future__ import annotations

import re
from collections import Counter
from pathlib import Path

# Образ игры: ImageBase 0x00400000, конец `.text` с запасом. Всё, что вне
# этого окна и вне символов модуля, адресом игры не считается.
IMAGE_LOW = 0x00400000
IMAGE_HIGH = 0x00A00000

_BARE_HEX = re.compile(r"^(?:0x)?([0-9a-f]+)$")
_IMM = re.compile(r"^(\w+),(?:0x)?([0-9a-f]+)$")
_WRITES = re.compile(r"^(\w+),")

# `jmp DWORD PTR [eax*4+0x4b3e70]` — это `switch`, а не вызов: цель лежит в
# таблице, и веток у неё столько, сколько строк. Обе стороны пишут его так же,
# и считать его косвенным вызовом значило бы сравнивать число веток.
_SCALED = re.compile(r"\*\s*[1248]")

# Регистры, которые вызванный волен занять под своё: после `call` число в них
# забывается. То же правило, что у `regs` и у `width`.
_SCRATCH = ("eax", "ecx", "edx")


# Наше соглашение об именах несёт адрес: `Copy_703e00`, `Sort_5d60c0`,
# `sub_00703e00`. Такое тело — восстановленный оригинал того самого адреса, и
# вызов к нему не расхождение, а тот же вызов, записанный по имени. Приводится
# оно к адресу **с проверкой по базе**: суффикс принимается, только если по
# нему стои́т известное начало тела. Без приведения 320 наших же тел выглядели
# помощниками, которых у оригинала нет.
_NAME_TAG = re.compile(r"_((?:0x)?[0-9a-f]{5,8})$")


def tagged_address(symbol: str, known: set[int]) -> int | None:
    """Адрес игры, зашитый в имя нашей функции, если такое тело есть в базе."""
    name = symbol.split("(")[0].split("[clone")[0].strip()
    name = name.split("::")[-1].split("<")[0]
    m = _NAME_TAG.search(name)
    if m is None:
        return None
    value = int(m.group(1), 16)
    return value if value in known else None


# Заливка и копирование, свёрнутые оптимизатором в вызов рантайма. Рядом с
# игрой libc нет — `memset` и `memcpy` в модуле это переходники в msvcrt.dll, —
# и правило «заливки писать развёрнутыми, не циклом» записано в docs/CHECKS.md
# именно затем, чтобы их не было. Считаются отдельно от прочих помощников:
# это не разница раскладки, а нарушенное правило.
RUNTIME = ("memset", "memcpy", "memmove", "strlen", "strcpy", "wcslen",
           "memcmp", "strcmp")


def module_layout(bodies: dict[str, list[tuple[int, str, str]]]):
    """Символы модуля -> где каждый начинается и где кончается.

    Нужно затем, что прямой вызов в модуле объявлен адресом, а не именем:
    `module_bodies` срезает `<имя>` из операнда, оставляя голый `701c1420`.
    """
    starts: dict[int, str] = {}
    extent: dict[str, tuple[int, int]] = {}
    for name, insns in bodies.items():
        if not insns:
            continue
        starts.setdefault(insns[0][0], name)
        extent[name] = (insns[0][0], insns[-1][0])
    return starts, extent


def _immediate(mnem: str, ops: str, known: dict[str, int]) -> None:
    """Пронести известное число по регистрам до места вызова."""
    if mnem == "call":
        for reg in _SCRATCH:
            known.pop(reg, None)
        return
    if mnem == "mov":
        m = _IMM.match(ops)
        if m is not None and m.group(1).isalpha():
            known[m.group(1)] = int(m.group(2), 16)
            return
    # Всякая иная запись в регистр число забывает. Забывать надо у каждой
    # записи, а не только у `mov`: `xor eax,eax` и `pop eax` тоже пишут.
    m = _WRITES.match(ops)
    if m is not None and m.group(1) in known:
        known.pop(m.group(1))


# Сколько разных чисел терпит один регистр, прежде чем разбор сдаётся: у
# хвостового перехода из шаблона `Sort` их бывает два, у таблицы сравнений --
# больше, и там честнее ответить «не знаю», чем перечислять полтаблицы.
_CHOICES = 4


def _reaching(insns: list[tuple[int, str, str]]) -> list[dict | None]:
    """Какие числа лежат в регистрах на входе в каждую инструкцию.

    Линейный проход здесь врал молча, и врал в обе стороны. Запись
    `mov esi,eax`, стоящая в блоке, который условный переход обходит стороной,
    забирала у разбора число, живое на самой ветви: у
    `ConstructRotatedPlacement_601790` девять `call esi` подряд оставались
    неопознанными потому, что между ними и загрузкой лежал блок, куда `je`
    как раз не заходит. Обратная сторона — хвостовой переход шаблона `Sort`:
    в `jmp eax` сходятся две загрузки (`0x457270` и `0x457a00`), и линейный
    проход брал ту, что ближе по тексту, то есть угадывал.

    Ответ на каждый регистр — **множество** чисел, приходящих по всем путям;
    регистр, у которого хоть на одном пути число неизвестно, из ответа
    выпадает. Недостижимая инструкция получает `None`: у неё нет ни одного
    пути, и досыпать ей состояние соседа нельзя — фальшивое ребро гасит
    верные числа ниже по потоку (проверено: досев отнимал больше, чем давал).
    """
    n = len(insns)
    at = {va: i for i, (va, _mnem, _ops) in enumerate(insns)}
    state: list[dict | None] = [None] * n
    work: list[tuple[int, dict]] = [(0, {})]
    steps = 0
    limit = 60 * n + 2000

    def step(index: int, incoming: dict) -> tuple[dict, list[int]]:
        _va, mnem, ops = insns[index]
        known = dict(incoming)
        after: list[int] = []
        if mnem == "call":
            for reg in _SCRATCH:
                known.pop(reg, None)
            after.append(index + 1)
        elif mnem == "jmp":
            target = _branch_target(ops)
            if target is not None and target in at:
                after.append(at[target])
        elif mnem[:1] == "j" or mnem[:4] == "loop":
            target = _branch_target(ops)
            if target is not None and target in at:
                after.append(at[target])
            after.append(index + 1)
        elif mnem[:3] == "ret" or mnem in ("hlt", "ud2", "int3"):
            pass
        else:
            loaded = _IMM.match(ops) if mnem == "mov" else None
            if loaded is not None and loaded.group(1).isalpha():
                known[loaded.group(1)] = frozenset(
                    (int(loaded.group(2), 16),))
            else:
                _forget(mnem, ops, known)
            after.append(index + 1)
        return known, after

    while work and steps < limit:
        steps += 1
        index, incoming = work.pop()
        if index >= n:
            continue
        old = state[index]
        if old is None:
            merged = dict(incoming)
        else:
            merged = {reg: vals | incoming[reg]
                      for reg, vals in old.items() if reg in incoming}
            merged = {reg: vals for reg, vals in merged.items()
                      if len(vals) <= _CHOICES}
            if merged == old:
                continue
        state[index] = merged
        known, after = step(index, merged)
        for nxt in after:
            work.append((nxt, known))
    return state


def _forget(mnem: str, ops: str, known: dict) -> None:
    """Убрать регистр, в который эта инструкция пишет что-то неизвестное."""
    if mnem == "mov":
        m = _IMM.match(ops)
        if m is not None and m.group(1).isalpha():
            return
    m = _WRITES.match(ops)
    if m is not None:
        known.pop(m.group(1), None)


def _branch_target(ops: str) -> int | None:
    m = _BARE_HEX.match(ops.strip())
    return int(m.group(1), 16) if m is not None else None


def ours(insns: list[tuple[int, str, str]], extent, starts: dict[int, str],
         own: frozenset[int] = frozenset()):
    """Вызовы нашего тела: адреса игры, символы модуля, число косвенных.

    Символ модуля к адресу игры здесь не приводится нарочно. Одно имя стои́т
    на многих адресах — MSVC инстанцировал шаблон заново в каждой единице
    трансляции, и близнецов у нас подменяет одно тело, — так что выбор адреса
    зависит от того, какой из них зовёт оригинал. Делает этот выбор
    вызывающий, у которого перед глазами обе стороны.
    """
    # `extent` — либо одна пара, либо список пар: у частично вынесенного тела
    # своих отрезков два, и ветвь внутри клона не должна выглядеть переходом
    # наружу. `own` — начала наших же клонов: переход туда не вызов помощника,
    # а продолжение того же тела.
    spans = [extent] if extent and isinstance(extent[0], int) else list(extent)

    def inside(target: int) -> bool:
        return any(lo <= target <= hi for lo, hi in spans)

    game: Counter[int] = Counter()
    syms: Counter[str] = Counter()
    indirect = 0
    known: dict[str, int] = {}

    # Состояние регистров по потоку управления. Линейный `known` остаётся
    # запасным ответом — и только для инструкций, до которых обход не дошёл:
    # блок, куда ведёт одна таблица `switch`, недостижим по прямым рёбрам, и
    # отвечать по нему «ничего не известно» значило бы отнять то, что разбор
    # умел до починки.
    reach = _reaching(insns)
    choices: dict[str, list[int]] = {}

    def through(index: int, reg: str) -> bool:
        """Опознать цель косвенного вызова. Ответ: разобрались ли."""
        state = reach[index]
        if state is None:
            if reg in known:
                land(known[reg])
                return True
            return False
        values = state.get(reg)
        if not values:
            return False
        if len(values) == 1:
            land(next(iter(values)))
            return True
        if not all(IMAGE_LOW <= value < IMAGE_HIGH for value in values):
            return False
        # Во время исполнения цель одна, её определяет путь. Статически
        # возможны все доказанные цели: отдаём их множество вызывающему,
        # чтобы слитое место не потеряло отдельные CFG-ветви. Это не covers,
        # где несколько адресов относятся к одному имени и выбирается один.
        key = "@" + ",".join(f"0x{value:08x}" for value in sorted(values))
        choices[key] = sorted(values)
        syms[key] += 1
        return True

    def land(target: int) -> None:
        nonlocal indirect
        if IMAGE_LOW <= target < IMAGE_HIGH:
            game[target] += 1
        elif target in own:
            return                        # свой же клон: то же тело, не помощник
        elif target in starts:
            syms[starts[target]] += 1
        else:
            # Прямой переход в модуль, где символа нет: паддинг компоновщика
            # либо середина чужого тела. Именем такое не назвать, и в счёт
            # помощников оно идёт адресом.
            syms[f"0x{target:08x}"] += 1

    for index, (_va, mnem, ops) in enumerate(insns):
        if mnem not in ("call", "jmp"):
            _immediate(mnem, ops, known)
            continue
        target = _branch_target(ops)
        if mnem == "jmp":
            if target is not None:
                if inside(target):
                    continue              # обычная ветвь внутри тела
                land(target)
                continue
            if _SCALED.search(ops):
                continue                  # таблица `switch`, а не вызов
            if not through(index, ops.strip()):
                indirect += 1
            continue
        if target is not None:
            land(target)
        elif not through(index, ops.strip()):
            indirect += 1
        for scratch in _SCRATCH:
            known.pop(scratch, None)
    return game, syms, indirect, choices


def theirs(binary, address: int, end: int, disassemble):
    """Вызовы оригинала: адреса игры и число косвенных."""
    game: Counter[int] = Counter()
    indirect = 0
    for insn in disassemble(binary, address, end):
        ops = (insn.ops or "").strip()
        if insn.mnem == "jmp":
            target = _branch_target(ops)
            if target is not None:
                if address <= target < end:
                    continue                  # ветвь внутри тела
                game[target] += 1
                continue
            if not _SCALED.search(ops):
                indirect += 1
            continue
        if insn.mnem != "call":
            continue
        target = _branch_target(ops)
        if target is not None:
            game[target] += 1
        else:
            indirect += 1
    return game, indirect


def load_mark(path: Path) -> int | None:
    """Рубеж: сколько тел с расхождением записано как уже разобранный долг.

    Долг здесь законен по построению — MSVC разворачивал таблицу в сотню
    вызовов там, где мы пишем цикл, — и красная проверка на нём была бы
    красной всегда, то есть нечитаемой. Поэтому падает она не на долге, а на
    **приросте**: партия, добавившая расхождение, видна в тот же день.
    """
    if not path.is_file():
        return None
    for line in path.read_text().splitlines():
        line = line.split("#")[0].strip()
        if line.startswith("рубеж"):
            parts = line.split()
            if len(parts) >= 2 and parts[1].isdigit():
                return int(parts[1])
    return None


def load_baseline(path: Path) -> dict[int, set[str]]:
    """Разобранный остаток: одна строка гасит одну пару «функция, цель».

    Гасить можно адрес (`0x0044df50`), помощника (`helper:nfs::str::Concat`)
    и расхождение по косвенным (`indirect`).
    """
    out: dict[int, set[str]] = {}
    if not path.is_file():
        return out
    for line in path.read_text().splitlines():
        line = line.split("#")[0].strip()
        if not line:
            continue
        parts = line.split()
        if len(parts) < 2 or not parts[0].startswith("0x"):
            continue
        out.setdefault(int(parts[0], 16), set()).add(parts[1])
    return out


def token(target) -> str:
    return target if isinstance(target, str) else f"0x{target:08x}"

def outgoing(db, canon: dict[int, int]) -> dict[int, set[int]]:
    """Тело -> адреса, которые оно зовёт прямо. Для свёрнутого звена.

    В `xref` лежат адреса **инструкций**, а не тел, и владельца надо искать
    поиском по отсортированным началам: та же ошибка однажды заставила
    `make route` молчать двумя свидетельствами из трёх.
    """
    import bisect
    starts = [va for (va,) in db.execute("SELECT va FROM func ORDER BY va")]
    out: dict[int, set[int]] = {}
    for src, dst in db.execute("SELECT src, dst FROM xref WHERE kind = 'call'"):
        i = bisect.bisect_right(starts, src) - 1
        if i < 0:
            continue
        out.setdefault(starts[i], set()).add(canon.get(dst, dst))
    return out


def fold_links(missing: Counter, extra: Counter, out: dict[int, set[int]],
               depth: int = 2) -> int:
    """Свести пары «мы свернули звено, которое звал оригинал».

    MSVC оставлял обёртку отдельным телом: `0x0042d790` только доталкивает
    нулевой аргумент и зовёт `0x0040fa90`. Наш шаблон её не имеет, и вызов
    идёт сразу в цель. Расхождением это не является — вызвано то же самое, на
    звено короче, — но и молчать о нём нельзя: пара находится по образу, а не
    по догадке, и считается своим числом.

    Пара берётся, только если звено ведёт к цели, которую мы **и правда**
    зовём лишний раз: обёртка, чью цель не зовёт никто, остаётся потерей.
    """
    folded = 0
    for link in [a for a, n in missing.items() if n > 0]:
        reach = {link}
        for _ in range(depth):
            step = set()
            for node in reach:
                step |= out.get(node, set())
            if not step - reach:
                break
            reach |= step
        reach.discard(link)
        while missing[link] > 0:
            hit = next((a for a in reach if extra.get(a, 0) > 0), None)
            if hit is None:
                break
            missing[link] -= 1
            extra[hit] -= 1
            folded += 1
    missing += Counter()          # выбросить нули
    extra += Counter()
    return folded

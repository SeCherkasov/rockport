"""Атрибуция подсистемы по доказательствам, а не по соседству.

Каталог под `src/game` — это подсистема игры, и попасть туда функция должна
не потому, что рядом лежит адрес. Соседство здесь уже врало: `NewRingHead`
числилась в `msvc/` по расположению, а зовёт её `ListConstruct`. Ошибка
правдоподобной папки хуже ошибки в имени: имя видно в диффе, а папка тихо
портит `make subs` и следующий отбор пула.

Поэтому адресное расстояние здесь не участвует вовсе. Свидетельств три:

- **вызывающие**. Тот, кто зовёт, почти всегда из своей подсистемы: звук
  зовёт звук. Самое сильное свидетельство.
- **соседи по vtable**. Порядок слотов задаёт объявление класса, а класс
  целиком принадлежит одной подсистеме. Сильнее вызывающих, но достаёт
  только до виртуальных.
- **вызываемые**. Слабое и требует оговорки: концентраторы -- `msvc`, `stl`,
  `string`, `memory` -- зовут все, и вызов туда не говорит ничего. Такие цели
  в свидетели не идут вовсе, а остальные весят вчетверо меньше вызывающего.
  Набор концентраторов измерен, см. `HUBS` ниже.
- **общая глобальная переменная**. MSVC клал глобали единицы трансляции
  подряд, и переменную обычно читает только то, что ею владеет. Свидетелем
  считается адрес данных, на который ссылается не больше `DATA_RARITY`
  функций; концентраторы, как и у вызываемых, молчат. Замер на функциях,
  чью подсистему мы уже знаем: одно это свидетельство отвечает верно в 78.6%
  случаев, а вместе с прочими прибавляет 127 решений к 985 ценой 0.6
  процентного пункта точности.

Ответ принимается, только когда он один: доля лидера не ниже `share` и
свидетелей о нём не меньше `witnesses`. Всё прочее остаётся в `unknown/` —
это долг, и он честнее выдуманной папки.

Точность порога измерена на функциях, чей ответ уже известен: при 0.7 и двух
свидетелях она отвечает верно в 86.3% случаев, при 0.9 и трёх — в 91.5%, и
дальше не растёт. Крупнейший класс расхождений — `stl` против `msvc` (36 из
116 при самом строгом пороге): это не ошибка разводки, а наше собственное
деление рантайма надвое. Поднимать порог поэтому смысла нет: четверть решений
он отнимает, а ошибку почти не убирает.
"""

from __future__ import annotations

import bisect
import collections
import re
import sqlite3
from pathlib import Path

# Подсистемы-концентраторы: их зовут отовсюду, поэтому вызов в них
# свидетельством не является и целью атрибуции по вызываемым не бывает.
#
# Набор измерен, а не выбран. Счёт вызовов через границу подсистемы даёт
# `string` 621 вызов из 19 подсистем и `memory` 1 744 из 13 -- больше, чем у
# `stl` (994 из 15), который концентратором числился с самого начала. Пока их
# здесь не было, свидетельством по вызываемым служили `bStringHash`, `bStrCpy`
# и `bSPrintf`, и функция, которая просто считает хеш имени текстуры,
# объявлялась подсистемой `string`. Так были разведены две подмены из
# семидесяти одной, и обе неверно.
#
# Цена и выгода замерены на функциях, чья подсистема уже известна, тем же
# способом, что и порог: с `msvc`/`stl` -- 5 646 решений и 86.5% верных, с
# добавленными `string` и `memory` -- 5 572 и 87.6%. То есть 74 решения ушли,
# и 69 из них были неверными. `math` пробовался следом и отвергнут: решений
# он отнимает 21, а точности не прибавляет вовсе.
HUBS = frozenset({"runtime_support", "stl", "string", "memory"})

# Не подсистемы: долг и место, куда партии ложатся до разводки.
NOT_SUBSYSTEMS = frozenset({"unknown", "plain"})

# Не свидетели: тела, мёртвые в самом оригинале (ни вызова, ни ссылки, ни
# слота vtable, адрес не встречается в образе ни словом, ни целью rel32).
# Подсистему такого тела не доказать графом, и о своих вызываемых оно тоже
# не говорит ничего: его никто не исполняет. В долг они не входят.
SILENT = frozenset({"dead"})

# Сколько функций вправе трогать глобаль, чтобы она осталась свидетелем.
# Восемь -- операционная точка замера: выше растёт охват и падает точность,
# ниже свидетельство почти никого не достаёт.
DATA_RARITY = 8

_REPLACE = re.compile(
    r"NFS_BIND_CODE\(\s*(0[xX][0-9a-fA-F]+)\s*,\s*\(?\s*"
    r"([A-Za-z_][\w:<>,&*\s-]*?)\s*\)?\s*\)\s*;")


def known_subsystems(game: Path, strip) -> dict[int, str]:
    """Адрес → подсистема, по каталогу файла с его `NFS_BIND_CODE`.

    Долговые каталоги пропускаются: они не свидетельствуют ни о чём.
    """
    out: dict[int, str] = {}
    for path in sorted(game.rglob("*.cpp")):
        subsystem = path.relative_to(game).parts[0]
        if subsystem in NOT_SUBSYSTEMS or subsystem in SILENT:
            continue
        text = strip(path.read_text(encoding="utf-8", errors="replace"))
        for va, _name in _REPLACE.findall(text):
            out[int(va, 16)] = subsystem
    return out


def placed_in_debt(game: Path, strip) -> dict[int, Path]:
    """Адрес → файл, для того, что лежит в долговых каталогах."""
    out: dict[int, Path] = {}
    for path in sorted(game.rglob("*.cpp")):
        if path.relative_to(game).parts[0] not in NOT_SUBSYSTEMS:
            continue
        text = strip(path.read_text(encoding="utf-8", errors="replace"))
        for va, _name in _REPLACE.findall(text):
            out[int(va, 16)] = path
    return out


def _owner_of(con: sqlite3.Connection):
    """Адрес внутри тела → начало тела.

    В `xref` лежат адреса **инструкций**, а не функций: у вида `call` в
    `src` стои́т сам `call`, и с началом какого-нибудь тела он совпадает
    155 раз из 79 032. Спрашивать по нему `known` — значит не получить
    почти ничего; так свидетельство «вызывающие» и молчало целиком.
    Цель вызова тоже приводится к началу владельца: компоновщик ставил
    переходники, и `dst` бывает серединой чужого тела.
    """
    bounds = con.execute("SELECT va, end FROM func ORDER BY va").fetchall()
    starts = [va for va, _end in bounds]
    ends = [end for _va, end in bounds]

    def owner(addr: int):
        i = bisect.bisect_right(starts, addr) - 1
        if i >= 0 and addr < ends[i]:
            return starts[i]
        return None

    return owner


def evidence(con: sqlite3.Connection, known: dict[int, str]):
    """Свидетельства о каждом адресе: подсистема → вес, и кто свидетель."""
    owner = _owner_of(con)

    callers: dict[int, list[int]] = collections.defaultdict(list)
    callees: dict[int, list[int]] = collections.defaultdict(list)
    for src, dst in con.execute("SELECT src, dst FROM xref WHERE kind = 'call'"):
        here, there = owner(src), owner(dst)
        if here is None or there is None or here == there:
            continue
        callers[there].append(here)
        callees[here].append(there)

    # Кто ссылается на каждый адрес данных. Адрес, который трогают многие, --
    # это общая куча, счётчик кадров или пул констант, и он не говорит ни о
    # чём; редкий -- это переменная своей единицы трансляции.
    users: dict[int, set[int]] = collections.defaultdict(set)
    for src, dst in con.execute("SELECT src, dst FROM xref WHERE kind = 'data'"):
        here = owner(src)
        if here is not None:
            users[dst].add(here)
    globals_of: dict[int, set[int]] = collections.defaultdict(set)
    for address, touching in users.items():
        if len(touching) <= DATA_RARITY:
            for va in touching:
                globals_of[va].add(address)

    siblings: dict[int, list[int]] = collections.defaultdict(list)
    slots: dict[int, list[int]] = collections.defaultdict(list)
    for vtable, target in con.execute(
            "SELECT vtable_va, target FROM vtable_entry"):
        slots[vtable].append(target)
    for members in slots.values():
        unique = sorted(set(members))
        for va in unique:
            siblings[va].extend(other for other in unique if other != va)

    def weigh(va: int):
        score: dict[str, float] = collections.Counter()
        witness: dict[str, set[int]] = collections.defaultdict(set)

        for other in siblings.get(va, ()):
            name = known.get(other)
            if name is not None:
                score[name] += 4.0
                witness[name].add(other)
        for other in callers.get(va, ()):
            name = known.get(other)
            if name is not None:
                score[name] += 2.0
                witness[name].add(other)
        for other in callees.get(va, ()):
            name = known.get(other)
            if name is not None and name not in HUBS:
                score[name] += 0.5
                witness[name].add(other)
        for address in globals_of.get(va, ()):
            for other in users[address]:
                if other == va:
                    continue
                name = known.get(other)
                if name is not None and name not in HUBS:
                    score[name] += 1.0
                    witness[name].add(other)
        return score, witness

    return weigh


def decide(score, witness, share: float, witnesses: int):
    """Один ответ или ничего. Перевес считается долей от всей суммы."""
    if not score:
        return None, 0.0, 0
    total = sum(score.values())
    name, best = max(score.items(), key=lambda kv: kv[1])
    seen = len(witness[name])
    if total <= 0.0 or best / total < share or seen < witnesses:
        return None, best / total if total else 0.0, seen
    return name, best / total, seen

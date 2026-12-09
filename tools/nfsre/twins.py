"""Байт-идентичные копии уже восстановленных функций.

MSVC 7.1 инстанцировал шаблоны заново в каждой единице трансляции и не свёл
одинаковые тела в одно: одна и та же функция лежит в образе по десятку
адресов. Часть копий мы уже подменяем, часть — нет, и разница между ними не
смысловая, а случайная: какая попалась при разборе.

Проверка ищет группы функций с побайтно совпадающими телами, в которых хотя
бы одна подменена, и предлагает подменить остальные той же реализацией.

Сравниваются не байты, а разбор. У инструкции с ОТНОСИТЕЛЬНЫМ операндом —
call, jmp, jcc — цель считается от адреса следующей инструкции, и отсюда две
ошибки с противоположными знаками. Две копии с ОДИНАКОВЫМИ байтами по разным
адресам зовут РАЗНОЕ; две копии, зовущие ОДНО И ТО ЖЕ, байтами не совпадают
вовсе. Поэтому ключом группы служит последовательность «мнемоника, операнды,
длина», в которой относительная цель заменена на абсолютный адрес, а цель
внутри самого тела — на смещение от его начала. Абсолютные операнды
(`ds:0x...`, imm32) лежат в байтах как есть и от адреса не зависят.

Сравнение по сырым байтам стоило целого класса: 7 сентября 2026 переход на
разбор открыл копии, которые зовут те же самые адреса и различаются ровно
кодировкой `call rel32`. `SetVtableMaybeFree<0x8c1fa4>` лежит в образе восемью
копиями, и все восемь ставят ту же таблицу и зовут тот же `0x652b00`.

Второе, чего мало: чтобы копия была не подменена. Копия, к которой наш же код
идёт через `OriginalAt`, подмене не подлежит — `OriginalAt` не переходник, а
обычный `reinterpret_cast`, и после подмены такой вызов вернулся бы к нам.
Проверка заведена 30 августа 2026, когда первый же прогон предложил девять
таких копий, все девять были поставлены, и все девять поймал `make abi`
разделом ORIGINALAT. Своего списка `OriginalAt` у этой проверки нет: он берётся
там же, где его берёт `abi`.
"""

from __future__ import annotations

import re
import struct
from collections import defaultdict

from .binary import Binary
from .disasm import disassemble

# Меньше пяти байт не подменить: переход E9 rel32 занимает ровно пять.
_MIN_SIZE = 5

# Границы образа: ниже -- заголовки, выше -- ничего. Розничный `speed.exe`
# отображается с 0x00400000 и кончается около 0x009_00000.
_IMAGE_LOW = 0x00401000
_IMAGE_HIGH = 0x00900000

# Штампованные копии одной реализации различаются только адресом в имени:
# PairInit_452e90 против PairInit_500490. Хвост из 5–8 шестнадцатеричных
# цифр (хотя бы одна десятичная — чтобы не срезать слово вроде _added)
# после последнего подчёркивания срезается перед сравнением имён.
_ADDR_SUFFIX = re.compile(r"_(?=[0-9a-f]*[0-9])[0-9a-f]{5,8}$")


def _stem(name: str) -> str:
    """Имя реализации без хвостового адресного суффикса."""
    return _ADDR_SUFFIX.sub("", name)


def _not_code(binary: Binary, va: int, size: int, called: bool) -> bool:
    """Запись базы, которая вовсе не тело: таблица `switch` либо блок данных.

    Свидетельств два, и порознь не годится ни одно. Первое слово, ведущее
    внутрь образа, -- это сходство, а не доказательство: ему отвечает каждое
    четвёртое настоящее тело. Зато **никто не зовёт** -- утверждение: тело,
    которого разбор не осилил, всё равно кого-то зовёт или зовётся само, а
    таблица не зовётся никогда. Спрашивать оба можно только там, где разбор
    УЖЕ не сошёлся с границей тела.

    Все четырнадцать записей, стоявших 10 сентября 2026 в счётчике «не
    разобрано», отвечают обоим: двенадцать -- таблицы `switch` (подряд адреса
    чуть выше самой таблицы), две -- блоки шестнадцатибайтовых записей по
    0x007E7DB0 и 0x00860FA0, у которых первое слово указатель в 0x008C05xx.
    """
    if called:
        return False
    raw = binary.read(va, 4)
    if raw is None or len(raw) < 4:
        return False
    word = struct.unpack("<I", raw)[0]
    return _IMAGE_LOW <= word < _IMAGE_HIGH


def _canonical(binary: Binary, va: int, size: int):
    """Тело, приведённое к виду, не зависящему от его адреса.

    Относительная цель внутри тела заменяется смещением от начала — так две
    копии одного цикла совпадают; цель наружу заменяется своим абсолютным
    адресом — так две копии, зовущие разное, расходятся, а две копии, зовущие
    одно, сходятся. Длина инструкции входит в ключ: короткий и ближний переход
    к одной цели — не одно и то же тело, и разбираться с такой парой надо
    руками, а не через предложение подменить.

    Ответ `None` значит, что разбор не сошёлся с границей тела: такое тело в
    группы не идёт.
    """
    key: list = []
    end = va + size
    cursor = va
    for insn in disassemble(binary, va, end):
        if insn.va != cursor:
            return None
        cursor += insn.size
        mnem = insn.mnem
        ops = (insn.ops or "").strip()
        if (mnem == "call" or mnem.startswith("j") or mnem.startswith("loop")) \
                and ops.startswith("0x") and "[" not in ops:
            try:
                target = int(ops.split()[0], 16)
            except ValueError:
                return None
            if va <= target < end:
                ops = "+0x%x" % (target - va)
            else:
                ops = "0x%x" % target
        key.append((mnem, ops, insn.size))
    if cursor != end:
        return None
    return tuple(key)


def groups(db, binary: Binary, replaced: dict[int, str],
           reached: set[int] | None = None) -> tuple[list, dict]:
    """Группы одинаковых тел, где что-то подменено, а что-то нет.

    `reached` — адреса, по которым наш код зовёт оригинал через `OriginalAt`.
    Такие копии откладываются отдельно: подменить их нельзя, пока вызов не
    переписан, а молча выбросить — значит потерять готовую работу из виду.
    """
    reached = reached or set()
    by_bytes: dict[tuple, list[int]] = defaultdict(list)
    sizes: dict[tuple, int] = {}
    unparsed = 0
    not_code = 0
    # Кого в образе зовут: свидетельство «это не тело» см. в `_not_code`.
    called = {row[0] for row in db.execute(
        "SELECT DISTINCT dst FROM xref WHERE kind = 'call'")}
    for va, size in db.execute(
            "SELECT va, size FROM func WHERE size >= ? ORDER BY va", (_MIN_SIZE,)):
        if binary.read(va, size) is None:
            continue
        body = _canonical(binary, va, size)
        if body is None:
            # Разбор не сошёлся с границей тела -- и это два разных
            # утверждения. Чаще всего запись в базе вовсе не функция: анализ
            # заводит `func` и на таблицу `switch`, и на блок данных за
            # паддингом. См. `_not_code`.
            if _not_code(binary, va, size, va in called):
                not_code += 1
            else:
                unparsed += 1
            continue
        by_bytes[body].append(va)
        sizes[body] = size

    found = []
    stats = {"групп": 0, "конфликтов": 0, "не разобрано": unparsed,
             "не код": not_code, "копий": 0, "занятых": 0}
    for body, members in by_bytes.items():
        if len(members) < 2:
            continue
        done = [va for va in members if va in replaced]
        todo = [va for va in members if va not in replaced and va not in reached]
        held = [va for va in members if va not in replaced and va in reached]
        if not done or not (todo or held):
            continue
        stats["групп"] += 1

        if held:
            stats["занятых"] += len(held)
            found.append(("OriginalAt", sorted({replaced[va] for va in done}),
                          done, held, sizes[body]))
        if not todo:
            continue

        names = {replaced[va] for va in done}
        if len({_stem(name) for name in names}) > 1:
            stats["конфликтов"] += 1
            found.append(("конфликт", sorted(names), done, todo, sizes[body]))
            continue

        stats["копий"] += len(todo)
        found.append(("годно", sorted(names), done, todo, sizes[body]))

    found.sort(key=lambda row: (row[0] != "годно", -len(row[3])))
    return found, stats


def canon(db, binary) -> dict[int, int]:
    """Адрес копии -> наименьший адрес её группы одинаковых тел.

    Нужен не поиску работы, а сравнению: две байт-идентичные копии считают
    одно и то же, и вызов одной вместо другой -- не расхождение. Группа
    принимается по тому же правилу, что и в `groups`: относительный операнд
    считается от адреса следующей инструкции, поэтому уходящий за пределы
    тела переход у двух копий зовёт разное.
    """
    # Ключ -- разобранное тело с приведёнными целями, а не сырые байты: две
    # копии, зовущие один и тот же адрес, байтами различаются полем `rel32`,
    # а две копии с одинаковыми байтами зовут разное. См. `_canonical`.
    by_bytes: dict[tuple, list[int]] = defaultdict(list)
    for va, size in db.execute(
            "SELECT va, size FROM func WHERE size >= 2 ORDER BY va"):
        key = _canonical(binary, va, size)
        if key is not None:
            by_bytes[key].append(va)
    out: dict[int, int] = {}
    # Переходник: тело из одного `E9 rel32`. Компоновщик MSVC ставил такие
    # при инкрементальной сборке, и зовут их вперемешку с самой целью --
    # `Create_44e4d0` у оригинала идёт через 0x652ad0, у нас напрямую в
    # 0x7c66d0. Цепочка разворачивается до конца, но не глубже десяти
    # звеньев: замкнутый на себя переходник в игре не встречался, а
    # бесконечный цикл здесь стоил бы всего прогона.
    thunk: dict[int, int] = {}
    for va, size in db.execute("SELECT va, size FROM func WHERE size = 5"):
        body = binary.read(va, 5)
        if body and body[0] == 0xE9:
            target = (va + 5 + int.from_bytes(body[1:], "little", signed=True)) & 0xFFFFFFFF
            thunk[va] = target
    for va in list(thunk):
        seen, cur = {va}, thunk[va]
        for _ in range(10):
            if cur not in thunk or cur in seen:
                break
            seen.add(cur)
            cur = thunk[cur]
        out[va] = cur

    for members in by_bytes.values():
        if len(members) < 2:
            continue
        head = members[0]
        for va in members[1:]:
            out.setdefault(va, head)
    # Переходник мог указывать на копию, у которой канон свой: свести оба
    # шага в один, иначе одна сторона остановится на середине цепочки.
    for va in list(out):
        cur = out[va]
        for _ in range(10):
            nxt = out.get(cur)
            if nxt is None or nxt == cur:
                break
            cur = nxt
        out[va] = cur
    return out


def noreturn(db, binary) -> set[int]:
    """Функции, из которых управление не возвращается.

    Признак -- ни одного `ret` в теле, и последняя инструкция это `call`:
    так выглядят `throw`, `abort` и вся семья `_Xlen`. Функции без `ret`,
    кончающиеся иначе, сюда не идут: там либо осколок разбора, либо таблица,
    и обрывать по ним путь значило бы терять сравнение на ровном месте.
    """
    out: set[int] = set()
    for va, end, size in db.execute(
            "SELECT va, end, size FROM func WHERE size >= 5"):
        try:
            ins = list(disassemble(binary, va, end))
        except Exception:
            continue
        if not ins:
            continue
        if _longjmp_shape(ins):
            out.add(va)
            continue
        if ins[-1].mnem != "call":
            continue
        if any(i.mnem.startswith("ret") or i.mnem == "iret" for i in ins):
            continue
        out.add(va)
    return out


def _longjmp_shape(ins) -> bool:
    """longjmp: вершина стека из памяти и переход по ячейке, `ret` мёртв.

    0x007CA5AC кончается `mov esp,[edx+0x10]; add esp,4; jmp [edx+0x14]`, а
    за переходом стои́т `ret`, на который не ведёт ни одна ветвь. Правило
    выше его не брало (последняя инструкция -- `ret`), и `make replies`
    звала ответом longjmp то, что 0x00606980 читает на другой ветви: адрес
    за вызовом у оригинала -- цель `je` в обход него.

    Одного мёртвого `ret` мало: хвостовой `jmp [r+N]` через слот тоже
    стои́т перед выравниванием и управление возвращает. Решает загрузка
    esp из памяти перед переходом -- так стек не восстанавливает никто,
    кроме longjmp.
    """
    targets = set()
    for i in ins:
        if i.mnem.startswith("j") and i.ops and i.ops.startswith("0x"):
            try:
                targets.add(int(i.ops, 16))
            except ValueError:
                pass
    reset = False
    for k, i in enumerate(ins):
        if i.mnem == "mov" and (i.ops or "").replace(" ", "").startswith(
                "esp,DWORD PTR[".replace(" ", "")):
            reset = True
        if i.mnem.startswith("ret"):
            previous = ins[k - 1].mnem if k else ""
            if k == 0 or i.va in targets or previous not in ("jmp", "ret"):
                return False
        if i.mnem == "jmp" and not (i.ops or "").startswith("0x") \
                and not reset:
            return False
        if i.mnem == "jmp" and (i.ops or "").startswith("0x"):
            try:
                target = int(i.ops, 16)
            except ValueError:
                return False
            if not (ins[0].va <= target < ins[-1].end):
                return False
    return reset and any(i.mnem == "jmp" and not (i.ops or "").startswith(
        "0x") for i in ins)

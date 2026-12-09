"""Запись за границу объекта: мы пишем дальше, чем оригинал.

Шестнадцатая механическая проверка, заведённая после порчи кучи 31 августа
2026. Игра упала внутри собственного менеджера кучи (`ntdll+0x510f1`) при
записи по 0x5003ed40: в блоке был затёрт указатель. Затёр его не тот, кто
упал, — порча кучи всегда приходит позже и не туда, и потому единственная
улика, которую она оставляет, это лишняя запись где-то раньше.

Предыдущие пятнадцать проверок смотрят на границу вызова: соглашение, набор
регистров, адреса, ответ в eax. Внутрь тела заходит только `polarity`, и она
спрашивает не про это: она сверяет ветвления, приведя обе стороны к одному
выражению, и потому её разбор дорог, а на циклах он и вовсе сдаётся. Эта —
про одну-единственную величину: как далеко от базы объекта каждая сторона
пишет. Величина грубая, зато считается по всему корпусу за минуты.

Смысл сравнения. Объект выделен по размеру, который знает оригинал; запись за
этим размером попадает в служебные поля соседнего блока кучи. Оригинал —
свидетельство о размере, и другого у нас нет: заголовков структур в игре не
осталось. Если оригинал пишет не дальше `+0x2c`, а мы пишем `+0x30`, то либо
раскладка прочитана со сдвигом, либо поле придумано.

Обе стороны считаются одним и тем же кодом: у оригинала он читает speed.exe,
у нас — собранный модуль. Иначе сравнивать нечего: любая разница в разборе
выглядит разницей в поведении.

Первый прогон 31 августа 2026 дал 49 расхождений, и все 49 оказались дырами
самого разбора — по три причины, каждая на своём классе тел:

- **строковая операция не считалась записью вовсе**. `lea edi,[eax+8];
  mov ecx,0xf; rep movsd` пишет от `+0x8` до `+0x44`, а линейный проход не
  видел там ни одной записи: `rep movs` не мнемоника записи в первый операнд,
  и `es:[edi]` не разбиралось как адресация. Наша сторона те же поля пишет
  развёрнуто (при `-O3` цикл всё равно ушёл бы в `memset`, а libc рядом с
  игрой нет), и потому была видна целиком. Тринадцать находок;
- **цикл читался линейно, за один проход**. `ClearTwoBanks` крутит внутренние
  восемь итераций внутри внешних двух, не сбрасывая базу: `edx` проходит от
  `+0x40` до `+0x7c`, и запись кончается на `+0x80`. Один проход давал
  `+0x44`. Двадцать находок;
- **прямой `call` не раскрывался**. `ShaderConstruct00` — восемнадцать байт,
  из которых работа вся в `call 0x6c3d20`; вызванный пишет до `+0x4c`, и наш
  GCC его заинлайнил. Шестнадцать находок.

Отсюда нынешнее устройство: тело не читается подряд, а **исполняется** —
модель регистров носит и смещение от базы, и известное число, счётный цикл
докручивается до конца, `rep` считается записью, а прямой `call` с базой в
`ecx` раскрывается вглубь. Всё, что модель не осилила, откладывается в
счётчик и печатается числом: неизвестный индекс, неразобранный цикл,
исчерпанный лимит шагов. Счётчик — долг, а не примечание.

Чего проверка не видит, и это надо помнить:

- **запись по индексу**. `mov [ecx+eax*4+0x10]` уходит настолько далеко,
  насколько велик индекс, а он неизвестен;
- **цикл, чей счётчик не виден**. Докручивается только форма «регистр получил
  число, в конце тела `dec`/`sub` и переход по неравенству»; всё прочее
  откладывается, а не досчитывается наполовину;
- **база, пришедшая из памяти**. Прослеживается выход из `ecx` (`this`)
  через прямые пересылки и сохранение в абсолютный DWORD-слот с последующей
  загрузкой на том же пути; другие чтения памяти не доказывают связь с базой;
- **косвенный переход, чью таблицу не прочесть**. Форма `switch` у MSVC —
  `cmp eax,N; ja default; jmp DWORD PTR [eax*4+таблица]` — читается из образа,
  и каждая ветка разбирается своим путём; всё прочее косвенное откладывается в
  счётчик. Раньше такой переход просто падал насквозь, и из восьми веток
  `FileByKind_4b3e60` проверка видела ровно первую: оригинал объявлялся
  пишущим до `+0x2c` там, где он пишет до `+0x34`;
- **прямой хвост, чью базу или цель не доказать**. Внешний `jmp` раскрывается
  для сохранённого `this` либо узкого неизменённого стекового аргумента;
  остальное остаётся отдельным долгом, а не мнимым отсутствием записи;
- **числа на пути, который сюда пришёл первым**. Цель берётся в разбор один
  раз на каждый набор регистров, связанных с базой; известные числа в отметку
  не идут, и счётный цикл докручивается по тому из них, что пришёл первым.
"""

from __future__ import annotations

import re
import subprocess
from dataclasses import dataclass, field
from pathlib import Path

# Ничьи регистры: после чужого вызова в них лежит ответ вызванного, а не наша
# база. Сохраняемые переживают вызов и потому не сбрасываются.
_VOLATILE = ("eax", "ecx", "edx")

_SYMBOL = re.compile(r"^([0-9a-f]+) <(.+)>:$")
_INSN = re.compile(r"^\s*([0-9a-f]+):\s+(\S+)\s*(.*)$")

# "DWORD PTR [ecx+0x2c]", "BYTE PTR [ebx+eax*4+0x10]", "[esi]"
_MEM = re.compile(r"(?:(BYTE|WORD|DWORD|QWORD|TBYTE|XMMWORD)\s+PTR\s+)?"
                  r"\[(e[a-z]{2})"
                  r"(?:\+(e[a-z]{2})\*(\d))?"
                  r"(?:([-+])0x([0-9a-fA-F]+))?\]")

_WIDTH = {"BYTE": 1, "WORD": 2, "DWORD": 4, "QWORD": 8, "TBYTE": 10,
          "XMMWORD": 16}

_PTR = re.compile(r"\b(BYTE|WORD|DWORD|QWORD|TBYTE|XMMWORD)\s+PTR\b")
_REG = re.compile(r"^e[a-z]{2}$")
_ABSOLUTE = re.compile(
    r"(BYTE|WORD|DWORD|QWORD|TBYTE|XMMWORD) PTR "
    r"(?:ds:0x([0-9a-fA-F]+)|\[0x([0-9a-fA-F]+)\])")
_ABSOLUTE_DWORD = re.compile(
    r"DWORD PTR (?:ds:0x([0-9a-fA-F]+)|\[0x([0-9a-fA-F]+)\])")


def _forget_absolute(slots: dict, address: int | None = None,
                     width: int = 0) -> None:
    for key in list(slots):
        if key[0] == "absolute" and (address is None
                or address < key[1] + 4 and key[1] < address + width):
            del slots[key]


def _finite_scope(body) -> bool:
    """Finite indices require a leaf with fully modelled CPU effects."""
    allowed = {"mov", "lea", "add", "sub", "xor", "inc", "dec",
               "cmp", "test", "nop", "ret"}
    partial = re.compile(r"\b(?:[abcd][lh]|[abcd]x|[sd]i|[bs]p|ip)\b")
    special = re.compile(r"\b(?:[cdefgs]s|[cd]r\d+)\b")
    for mnem, ops, _nxt in body.code.values():
        if (mnem not in allowed or partial.search(ops)
                or special.search(ops)):
            return False
        if mnem == "nop" and ops.strip():
            return False
        first = ops.partition(",")[0].strip()
        if first == "esp" and mnem not in {"cmp", "test"}:
            return False
        if mnem == "lea" and (_MEM.search(ops) is None
                              or not _REG.fullmatch(first)):
            return False
    return True

# "DWORD PTR [eax*4+0x4b3ea8]" -- адресация таблицы `switch`: индекс без базы.
_TABLE = re.compile(r"\[(e[a-z]{2})\*4\+0x([0-9a-fA-F]+)\]")
_IMM = re.compile(r"^(?:0x[0-9a-fA-F]+|\d+)$")

# Мнемоники, пишущие в свой первый операнд (Intel). Всё, что пишет в память,
# нас интересует; чтения — нет.
_WRITES_FIRST = {
    "mov", "movzx", "movsx", "add", "sub", "adc", "sbb", "and", "or", "xor",
    "not", "neg", "inc", "dec", "shl", "shr", "sar", "rol", "ror", "xadd",
    "bts", "btr", "btc", "cmpxchg", "movaps", "movups", "movd", "movq",
    "movdqa", "movdqu", "setne", "sete", "setg", "setl", "setge", "setle",
    "seta", "setb", "setae", "setbe", "sets", "setns", "fstp", "fst",
    "fistp", "fist", "fbstp",
    # Пишут первый операнд-регистр и ничего больше. Без них регистр сохранял
    # метку базы через `imul ecx,[ecx+0xa0],0x68`: `AddBankListing_4ca7c0`
    # следом кладёт `add ecx,0x912858` и зовёт `0x4ca1a0`, и раскрытый вызов
    # писал «до `+0x9128bc`» от объекта -- по глобальной таблице, а не по нему.
    "imul", "bsf", "bsr", "shld", "shrd", "rcl", "rcr", "cmove", "cmovne",
    "cmovg", "cmovge", "cmovl", "cmovle", "cmova", "cmovae", "cmovb",
    "cmovbe", "cmovs", "cmovns",
}

# Пересылки, после которых регистр несёт ровно то, что в источнике.
_COPY = {"mov", "lea"}


def _slot_key(reg: str, sign: str | None, off: str | None, index: str | None,
              esp: int, frame: bool):
    """Ключ слота кадра: «на сколько байт ниже входного `esp` он лежит».

    Модель ведёт `esp` глубиной от входа (push -> +4, `sub esp,N` -> +N), а
    смещение в операнде отсчитано от нынешнего `esp`. Разность их и есть
    неподвижное имя слота: одно и то же место, записанное при глубине 20 как
    `[esp+0xc]`, читается при глубине 24 как `[esp+0x10]`.

    У настоящего кадра `ebp` не двигается вовсе, поэтому его смещение само
    себе ключ; сводить два пространства в одно нельзя, не помня глубины на
    `mov ebp,esp`, а ошибка здесь дала бы базу не тому слоту.
    """
    if index is not None:
        return None
    delta = int(off, 16) if off else 0
    if sign == "-":
        delta = -delta
    if reg == "esp":
        return ("esp", delta - esp)
    if reg == "ebp" and frame:
        return ("ebp", delta)
    return None

# Строковые операции, ПИШУЩИЕ по edi. Подстрокой этот класс не ловится, и
# 10 сентября 2026 подстрока стоила проверке её крупнейшего счётчика: `"movs"
# in mnem` совпадает с `movsx` -- знаковым ЧТЕНИЕМ, -- и таких в образе 2 488.
# Всякое тело с `movsx` объявлялось пишущим в память и уходило из «оригинал в
# память не пишет» в «их мимо базы». `movsd`/`movss` с операндом xmm -- это
# SSE, а `lods`, `scas` и `cmps` по edi не пишут вовсе; признак записи --
# приёмник `es:[edi]` в операндах, и он же разводит все три случая.
_STRING_HEADS = {"movs", "movsb", "movsw", "movsd", "movsq",
                 "stos", "stosb", "stosw", "stosd", "stosq"}
_REP_PREFIX = {"rep", "repe", "repz", "repne", "repnz"}


def _is_string_write(mnem: str, ops: str) -> bool:
    """Пишет ли эта инструкция по edi строковой операцией."""
    head = mnem
    if mnem in _REP_PREFIX:
        parts = ops.split()
        head = parts[0] if parts else ""
    return head in _STRING_HEADS and "es:[edi]" in ops

# Сколько инструкций разрешено исполнить на одно тело со всеми его циклами и
# раскрытыми вызовами. Тела игры короткие; предел ловит не длину, а зацикливание.
_STEP_LIMIT = 200_000

# Сколько развилок берётся на тело. Проход был однопутевым: условный переход
# вперёд всегда падал насквозь, то есть из каждого `if` проверка видела ровно
# одну ветку. `BeginAnimation_560220` попалась на этом: её `jge 0x5602A0`
# уводит от единственного места, где оригинал пишет `[esi+0x26C]`, и проверка
# объявляла нашу верную запись выходом за границу оригинала. Теперь цель
# невзятого перехода откладывается со снимком регистров и разбирается своим
# путём; каждая цель берётся один раз, поэтому число путей на тело растёт не
# быстрее числа его переходов.
_PATH_LIMIT = 512

# Виток, который базу не двигает, предела записи не меняет.
#
# Счётный цикл модель докручивает; всё прочее -- «регистр пришёл не числом»,
# «сравнение не разобрано», безусловный переход назад -- откладывалось в
# счётчик `loop`, и таких тел оказалось 6 013 при 7 394 сверенных. Но вопрос
# у этой проверки один: **как далеко от базы пишет тело**, и на него у почти
# всякого такого цикла ответ есть. Если за виток не меняется ни один регистр,
# несущий смещение от базы, то второй виток пишет ровно туда же, куда первый,
# — а первый уже пройден и учтён. Число витков тогда не важно вовсе, и
# `loop` здесь говорит не о незнании, а о неспособности его высказать.
#
# Считается это **консервативно и в одну сторону**: изменением признаётся
# всякая запись в первый операнд, а сверх того -- ничьи регистры на `call`,
# `esi`/`edi`/`ecx` на строковой операции, `eax`/`edx` у одноместных `mul` и
# `div` и у `cdq`, `ecx` у `loop`, оба операнда `xchg`. Ошибка в эту сторону
# оставляет флаг там, где его можно было снять; ошибка в обратную -- занижает
# предел оригинала и рождает ложное «мы пишем дальше», то есть ровно тот
# класс, который трижды находился здесь 3 сентября. Поэтому список читающих
# мнемоник короток намеренно: всё, чего в нём нет, считается пишущим.
_READS_FIRST = {"cmp", "test", "push", "ret", "retf", "int", "int3", "nop"}

# Часть регистра -- это регистр: `mov al,0` двигает eax.
_PART_OF = {}
for _whole in ("eax", "ebx", "ecx", "edx"):
    _PART_OF[_whole[1] + "l"] = _whole
    _PART_OF[_whole[1] + "h"] = _whole
    _PART_OF[_whole[1] + "x"] = _whole
for _whole in ("esi", "edi", "esp", "ebp"):
    _PART_OF[_whole[1:]] = _whole

_STRING_OP = re.compile(r"stos|movs|scas|lods|cmps|ins|outs")
_SCRATCH_REGS = ("eax", "ecx", "edx")
_STRING_REGS = ("esi", "edi", "ecx")
_MOVED_CACHE: dict[tuple[int, int, int], frozenset] = {}


def _whole_reg(name: str) -> str | None:
    """Имя регистра целиком: `al` и `ax` -- это `eax`."""
    name = name.strip()
    if _REG.match(name):
        return name
    return _PART_OF.get(name)


def _moved_in(body, start: int, end: int) -> frozenset:
    """Регистры, которые виток [start, end] способен изменить."""
    key = (body.entry, start, end)
    known = _MOVED_CACHE.get(key)
    if known is not None:
        return known
    moved: set[str] = set()
    addr = start
    while addr in body.code and addr <= end:
        mnem, ops, nxt = body.code[addr]
        head = ops.partition(",")[0].strip() if ops else ""
        if mnem == "call":
            # Вызванный волен занять ничьи регистры под своё.
            moved.update(_SCRATCH_REGS)
        elif mnem.startswith("rep") or _STRING_OP.search(mnem):
            moved.update(_STRING_REGS)
        elif mnem in ("mul", "imul", "div", "idiv") and "," not in ops:
            moved.update(("eax", "edx"))
        elif mnem in ("cdq", "cwd", "cbw", "cwde"):
            moved.update(("eax", "edx"))
        elif mnem.startswith("loop"):
            moved.add("ecx")
        elif mnem == "leave":
            moved.update(("esp", "ebp"))
        elif mnem == "xchg":
            for part in ops.split(","):
                whole = _whole_reg(part)
                if whole is not None:
                    moved.add(whole)
        elif mnem not in _READS_FIRST:
            whole = _whole_reg(head)
            if whole is not None:
                moved.add(whole)
        addr = nxt
    answer = frozenset(moved)
    _MOVED_CACHE[key] = answer
    return answer


def _moves_base(body, target, here: int, regs: dict[str, int]) -> bool:
    """Двигает ли этот виток регистр, по которому идёт запись от базы."""
    if target is None or target > here:
        return True                       # не виток: цель наружу или неизвестна
    return bool(_moved_in(body, target, here) & set(regs))


def _can_reach_branch(body, target: int, here: int) -> bool:
    """Может ли цель обратного перехода снова дойти до самого перехода.

    Неизвестное ребро или выход за размеченное тело считаем возможным путём
    назад: отсутствие цикла допустимо утверждать только по полному CFG.
    """
    pending = [target]
    seen: set[int] = set()
    while pending:
        addr = pending.pop()
        if addr == here:
            return True
        if addr in seen:
            continue
        seen.add(addr)
        insn = body.code.get(addr)
        if insn is None:
            return True
        mnem, ops, nxt = insn
        if mnem in ("ret", "retf", "iret", "iretd", "ud2", "hlt"):
            continue
        if mnem.startswith("j") or mnem.startswith("loop"):
            branch = _target_of(ops)
            if branch is None:
                return True
            pending.append(branch)
            if mnem == "jmp":
                continue
        pending.append(nxt)
    return False


# На сколько уровней прямых вызовов разрешено спускаться. Три хватает:
# конструктор зовёт конструктор базы, тот — свой.
_CALL_DEPTH = 3

# Сколько слов читается из таблицы `switch`. Кончается она первым словом, что
# не указывает внутрь тела; предел ловит таблицу, до которой мы не дотянулись.
_SWITCH_LIMIT = 256


def _mark(addr: int, regs: dict[str, int], slots: dict | None = None) -> tuple:
    """Чем один приход в это место отличается от другого.

    Адреса мало. Цель бралась в разбор один раз, и брал её тот путь, что
    дошёл раньше, — со своим набором регистров. `ReleaseLock_84bdf0`
    попалась на этом: её `jne` обходит `mov eax,0x9c3718`, то есть путь
    насквозь теряет базу, и он же занимал адрес второй ветки своим мёртвым
    eax. Ветка, где оригинал пишет `[eax]`, `[eax+4]` и `[eax+8]`, доставалась
    ему, а пришедший следом путь с живой базой до неё уже не допускался:
    оригинал объявлялся пишущим до `+0x8` при записи до `+0xc`.

    Различаем по тому, что связывает регистры с базой; известные числа в
    отметку не идут — в цикле они меняются каждый виток, и путей стало бы
    больше, чем шагов.
    """
    absolute = tuple(sorted((key[1], value) for key, value in (slots or {}).items()
                            if key[0] == "absolute"))
    return (addr, tuple(sorted(regs.items())), absolute)


@dataclass
class Extent:
    """Ответ разбора одного тела."""

    furthest: int | None = None
    indexed: bool = False          # запись по неизвестному индексу
    loop: bool = False             # цикл, чей счётчик не разобран
    overflow: bool = False         # исчерпан лимит шагов
    indirect: bool = False         # косвенный переход, чья таблица не прочтена
    # Писало ли тело в память хоть куда-нибудь. Отличает «проверять нечего»
    # (геттер, сравнение, возврат константы) от «пишет мимо прослеженной
    # базы» — по глобали, по указателю из памяти, по чужому аргументу.
    # Без этого различия долг проверки выглядел в семь раз больше, чем есть.
    touched: bool = False
    # Запись, ушедшая **в свой же кадр** (`[esp+N]`, `[ebp-N]` у настоящего
    # кадра). Она про объект не говорит ничего — это временный слот, а не
    # поле, — и в `touched` не идёт: иначе всякая функция, разложившая
    # аргументы по стеку, объявлялась пишущей «мимо базы». Таких 1 533 из
    # 4 244 на 6 сентября 2026. Считается отдельно, чтобы «писать не во что»
    # и «пишет только себе» не сливались в одно число.
    framed: bool = False
    # Как далеко от базы тело обращается вообще: запись или чтение. Проверке
    # записи за границу это не нужно, ей нужен `furthest`; это нижняя граница
    # размера для карты глобальных объектов (`globalmap`, 28 сентября 2026):
    # вызванная, которая по базе только читает, размер доказывает не хуже
    # пишущей. Считается на тех же путях и тех же регистрах, что и запись.
    reach: int | None = None
    tail: bool = False             # прямое продолжение не раскрыто

    @property
    def usable(self) -> bool:
        return (self.furthest is not None and not self.indexed
                and not self.loop and not self.overflow
                and not self.indirect and not self.tail)


@dataclass
class Body:
    """Тело, готовое к исполнению: адрес -> инструкция и адрес следующей."""

    entry: int
    code: dict[int, tuple[str, str, int]] = field(default_factory=dict)


class Source:
    """Откуда брать тела. У оригинала — из образа, у нас — из модуля."""

    def body(self, addr: int) -> Body | None:  # pragma: no cover - интерфейс
        raise NotImplementedError

    def read(self, va: int, size: int) -> bytes | None:
        """Байты по виртуальному адресу. Нужны на таблицу `switch`.

        Есть они только у оригинала: у нашей стороны разобран objdump, а не
        образ, и таблицы GCC в нём нет. Косвенный переход без таблицы уходит
        в счётчик, а не падает насквозь.
        """
        return None

    def popped(self, addr: int) -> int:
        """Сколько байт аргументов снимает со стека тело по адресу `addr`.

        Операнд `ret N` вызванной: без него глубина `esp` после каждого
        вызова stdcall или thiscall уезжала на N, и слот кадра, записанный до
        вызова, читался после него по чужому ключу. `RebuildPartList_7bea80`
        кладёт объект в `[esp+0xc]` до `call 0x56ecc0` (`ret 0x4`) и
        перечитывает его как `[esp+0x10]` уже за `call 0x747e10`
        (`ret 0x10`): база терялась, и запись `[this+0x70]` оригинала не
        считалась вовсе. У GCC та же поправка встаёт с другого конца: вслед
        за таким вызовом он пишет `sub esp,N`, восстанавливая свой кадр, и
        без снятия N вызванной эта инструкция углубляла стек на N лишних.
        """
        cache = self.__dict__.setdefault("_popped", {})
        if addr not in cache:
            body = self.body(addr)
            most = 0
            if body is not None:
                for mnem, ops, _nxt in body.code.values():
                    if mnem == "ret" and ops.strip():
                        try:
                            most = max(most, int(ops.strip(), 16))
                        except ValueError:
                            pass
            cache[addr] = most
        return cache[addr]


class ImageSource(Source):
    """Тела оригинала: дизассемблер по границам из базы."""

    def __init__(self, binary, con, disassemble) -> None:
        self._binary = binary
        self._con = con
        self._disassemble = disassemble
        self._cache: dict[int, Body | None] = {}

    def body(self, addr: int) -> Body | None:
        if addr in self._cache:
            return self._cache[addr]
        row = self._con.execute(
            "SELECT end FROM func WHERE va=?", (addr,)).fetchone()
        made: Body | None = None
        if row is not None:
            insns = list(self._disassemble(self._binary, addr, row["end"]))
            code: dict[int, tuple[str, str, int]] = {}
            for i, insn in enumerate(insns):
                nxt = (insns[i + 1].va if i + 1 < len(insns) else row["end"])
                code[insn.va] = (insn.mnem, insn.ops or "", nxt)
            made = Body(addr, code)
        self._cache[addr] = made
        return made

    def read(self, va: int, size: int) -> bytes | None:
        return self._binary.read(va, size)


class ModuleSource(Source):
    """Тела нашей стороны: разбор objdump собранного модуля."""

    def __init__(self, bodies: dict[str, list[tuple[int, str, str]]],
                 image: Source | None = None) -> None:
        # Образ нужен нашей стороне ради одного: `ret N` тех адресов игры,
        # которые мы зовём через `CodeAt`, -- их тел в модуле нет.
        self._image = image
        self._by_entry: dict[int, Body] = {}
        for insns in bodies.values():
            if not insns:
                continue
            code: dict[int, tuple[str, str, int]] = {}
            for i, (va, mnem, ops) in enumerate(insns):
                nxt = insns[i + 1][0] if i + 1 < len(insns) else -1
                code[va] = (mnem, ops, nxt)
            self._by_entry[insns[0][0]] = Body(insns[0][0], code)

    def body(self, addr: int) -> Body | None:
        # Адрес игры, который мы зовём через `CodeAt`, исполняется по образу:
        # оригинал раскрывает тот же вызов по тому же телу, и без этого наша
        # сторона молчала о записях, которые обе делают руками вызванной.
        made = self._by_entry.get(addr)
        if made is None and self._image is not None:
            made = self._image.body(addr)
        return made

    def popped(self, addr: int) -> int:
        if addr not in self._by_entry and self._image is not None:
            return self._image.popped(addr)
        return super().popped(addr)


class _Machine:
    """Исполнитель тела: держит смещения от базы и известные числа.

    Базой считается то, что пришло в `ecx` (`this` у thiscall). Прослеживаются
    прямые пересылки: `mov` регистра в регистр, `lea` со смещением,
    `add`/`sub` с числом. Всё остальное рвёт связь регистра с базой.
    """

    def __init__(self, source: Source,
                 allow_acyclic_backedge: bool = False) -> None:
        self._source = source
        self._allow_acyclic_backedge = allow_acyclic_backedge
        self.out = Extent()
        self._steps = 0
        self._writes: list[int] = []
        self._reach: list[int] = []
        self._resolve_indexed = True
        self._clobber_cache: dict[int, set[str]] = {}
        self._seed_base = 0

    # -- запись ответа ---------------------------------------------------

    def _note(self, end: int) -> None:
        self._writes.append(end)
        self._reach.append(end)

    def _touch(self, end: int) -> None:
        self._reach.append(end)

    def finish(self) -> Extent:
        if self._writes:
            self.out.furthest = max(self._writes)
        if self._reach:
            self.out.reach = max(self._reach)
        return self.out

    # -- исполнение ------------------------------------------------------

    def run(self, entry: int, base: int = 0, depth: int = 0,
            seed: str = "ecx") -> None:
        body = self._source.body(entry)
        if body is None:
            return
        outer_seed = self._seed_base
        outer_indexed = self._resolve_indexed
        self._seed_base = base
        # The old path key omits numbers; partial/implicit CPU writes can
        # leave stale numbers too. Only a supported leaf gets exact indices.
        # Callees choose their own scope and restore the caller's afterwards.
        self._resolve_indexed = _finite_scope(body)
        try:
            self._run_paths(body, entry, base, depth, seed)
        finally:
            self._seed_base = outer_seed
            self._resolve_indexed = outer_indexed

    def _run_paths(self, body, entry: int, base: int, depth: int,
                   seed: str) -> None:
        # Начальное состояние пути. Дальше их будет несколько: у каждого свои
        # регистры, свой esp и свой снимок флага, и все они складываются в
        # один ответ — максимум по записям.
        start = ({} if seed.startswith("stack") else {"ecx": base}, {}, None,
                 0, False, False, None, {})
        queue: list[tuple[int, tuple]] = [(entry, start)]
        queued: set[tuple] = {_mark(entry, start[0], start[-1])}

        while queue:
            addr, state = queue.pop()
            if len(queued) > _PATH_LIMIT:
                self.out.overflow = True
                return
            (regs, nums, flag, esp, frame, pushed_ebp, pending_push,
             slots) = state
            regs = dict(regs)
            nums = dict(nums)
            slots = dict(slots)
            self._walk(body, addr, regs, nums, flag, esp, frame, pushed_ebp,
                       pending_push, slots, depth, seed, queue, queued)

    def _walk(self, body, addr: int, regs: dict[str, int],
              nums: dict[str, int], flag, esp: int, frame: bool,
              pushed_ebp: bool, pending_push: int | None,
              slots: dict, depth: int,
              seed: str, queue: list, queued: set[int]) -> None:
        """Один путь: линейный проход, откладывающий невзятые развилки."""
        pushed_base: int | None = None
        while addr in body.code:
            # Аргумент, положенный `push`-ем, считается аргументом вызова
            # только у инструкции, стоящей сразу за ним. Дальше он неотличим
            # от сохранённого регистра, а раскрыть чужое тело по чужой базе
            # значит приписать оригиналу записи, которых он не делает.
            stack_arg, pushed_base = pushed_base, None
            self._steps += 1
            if self._steps > _STEP_LIMIT:
                self.out.overflow = True
                return
            mnem, ops, nxt = body.code[addr]

            # Возврат кончает путь. Раньше проход шёл дальше по байтам, в
            # следующую ветку, — и приходил туда с тем состоянием, которое
            # осталось от предыдущей: `pop esi` перед `ret` снимает базу, и
            # все записи ниже считались «мимо базы». Хуже того, цель берётся
            # в разбор один раз, поэтому такой проход занимал её адрес своим
            # мёртвым состоянием, а отложенный путь с живой базой до неё уже
            # не доходил. Так `Rebind_69d410` объявлялась пишущей до `+0x6c`
            # при записи `[esi+0x6c]` в последней своей ветке.
            if mnem in ("ret", "retf", "iret", "iretd", "ud2", "hlt"):
                return

            # Внешний прямой jmp — продолжение тела, а не переход в его
            # локальный цикл. Destroy_474440/4750f0 уходят в 0x00470a10
            # с тем же this: там есть запись self+0x20, которую GCC инлайнит.
            # Неизвестную цель/базу и предел раскрытия оставляем долгом.
            if mnem == "jmp":
                target = _target_of(ops)
                if target is not None and target not in body.code:
                    following = self._source.body(target)
                    if following is not None and _write_free_leaf(
                            following, self._source):
                        return
                    if depth >= _CALL_DEPTH or following is None:
                        self.out.tail = True
                    elif "ecx" in regs:
                        self._call(ops, regs, nums, depth)
                    elif (seed.startswith("stack") and esp == 0
                            and _stack_tail_intact(body)):
                        self.run(target, self._seed_base, depth + 1, seed)
                    else:
                        self.out.tail = True
                    return

            if mnem.startswith("j") or mnem == "loop":
                # Косвенный переход: `switch` у MSVC. Таблица лежит в образе
                # сразу за телом, число веток даёт `cmp reg,N` перед `ja`.
                if mnem == "jmp" and _target_of(ops) is None:
                    if not self._switch(body, ops, flag, regs, nums, esp,
                                        frame, pushed_ebp, pending_push,
                                        slots, queue, queued):
                        self.out.indirect = True
                    return
                # Цель перехода вперёд: `_branch` её не берёт, и раньше она
                # просто терялась. Кладём её в очередь со снимком состояния —
                # ветка «условие сошлось» разбирается своим путём.
                if mnem != "jmp":
                    ahead = _target_of(ops)
                    mark = _mark(ahead, regs, slots) if ahead is not None else None
                    if (ahead is not None and ahead > addr
                            and ahead in body.code and mark not in queued):
                        queued.add(mark)
                        queue.append((ahead, (dict(regs), dict(nums), flag,
                                              esp, frame, pushed_ebp,
                                              pending_push, dict(slots))))
                # Безусловный переход вперёд уводит путь, а не разветвляет
                # его: байты за ним -- чужая ветка либо выравнивание. Проход
                # вниз приходил туда с состоянием этого пути, и у
                # `LoadMilestoneInfo_5f6430` GCC ставит `jmp` в голову цикла
                # над его телом: указатель на карту `self+0x98`, ещё не
                # сменённый ответом поиска, читался как найденный узел, и
                # запись `[узел+0x18]` выходила на `+0xb4` при `+0xa4` у
                # оригинала.
                if mnem == "jmp":
                    ahead = _target_of(ops)
                    if ahead is not None and ahead > addr and ahead in body.code:
                        addr = ahead
                        continue
                target = self._branch(mnem, ops, nums, flag, addr)
                if target == "unresolved":
                    back = _target_of(ops)
                    if self._allow_acyclic_backedge and mnem != "loop" \
                            and back is not None and back <= addr \
                            and not _can_reach_branch(body, back, addr):
                        mark = _mark(back, regs, slots)
                        if mark not in queued:
                            queued.add(mark)
                            queue.append((back, (dict(regs), dict(nums), flag,
                                                 esp, frame, pushed_ebp,
                                                 pending_push, dict(slots))))
                        if mnem == "jmp":
                            return
                    elif _moves_base(body, back, addr, regs):
                        self.out.loop = True
                    addr = nxt
                    continue
                addr = target if target is not None else nxt
                continue

            first = ops.partition(",")[0].strip()
            rest = ops.partition(",")[2].strip()

            # Аргумент на стеке как база — для всего, что не член класса. Без
            # него проверка молчала о двух третях подмен: у свободной функции в
            # ecx на входе лежит не объект, а что попало.
            #
            # Номер аргумента — часть затравки (`stack0`, `stack1`, …), а не
            # всегда нулевой. Объект приходит первым не у всех: у 325 тел из
            # 2 926, потерявших базу 8 сентября 2026, запись шла через
            # `[esp+0x8]` и `[esp+0xc]`, то есть через второй и третий
            # аргументы, и предела записи по ним не измерялось вовсе.
            if seed.startswith("stack") and mnem in ("mov", "lea"):
                index = int(seed[5:] or 0)
                spot = _MEM.search(ops)
                if (spot is not None and _REG.match(first)
                        and spot.group(3) is None and spot.group(4) != "-"):
                    where, off = spot.group(2), spot.group(6)
                    at = int(off, 16) if off else 0
                    if ((where == "esp" and at == 4 + esp + 4 * index)
                            or (where == "ebp" and frame
                                and at == 8 + 4 * index)):
                        regs[first] = self._seed_base
                        nums.pop(first, None)
                        addr = nxt
                        continue

            if mnem == "cmp" and _REG.match(first) and _IMM.match(rest):
                flag = (first, int(rest, 0))
            elif mnem == "test" and _REG.match(first) and first == rest:
                flag = (first, 0)
            elif mnem in ("cmp", "test"):
                flag = None

            # Цель вызова через регистр берётся до исполнения: `_call`
            # снимает с регистров всё, что вызванная портит, и `call eax`
            # после `mov eax,ADDR` (так свой exe зовёт адрес по имени)
            # терял цель прежде, чем по ней снимались аргументы `ret N`.
            # `esp` уезжал, и слот кадра читался по чужому ключу:
            # `RebuildPartList_7bea80` писала «до +0xdc» через `this+0x68`.
            called = None
            if mnem == "call":
                called = _target_of(ops)
                if called is None and ops.strip() in nums:
                    called = nums[ops.strip()]

            counter = self._step(mnem, ops, regs, nums, depth, stack_arg,
                                 frame, esp, slots)
            if counter is not None:
                flag = (counter, 0)

            # Глубина стека: она и есть то, чем [esp+4] отличается от
            # [esp+0x10] через три push-а.
            if mnem == "push":
                esp += 4
                # `push` занимает слот: что лежало по этому ключу, там
                # больше не лежит.
                slots.pop(("esp", -esp), None)
                if ops.strip() == "ebp":
                    pushed_ebp = True
                pushed_base = regs.get(ops.strip())
                # Перепушивание затравки: `push DWORD PTR [esp+0x10]`, где
                # смещение указывает на слот аргумента-затравки. MSVC так
                # перекладывает аргументы в вызов-продолжение
                # (`Csis::Class::CreateInstance 0x00831A8A` перепушивает
                # свои аргументы один за другим, и база уезжает вглубь
                # копией). Адрес в тексте -- от уже сдвинутого esp: после
                # одного push-а первый аргумент -- [esp+0x8].
                if pushed_base is None and seed.startswith("stack"):
                    spot = _MEM.search(ops)
                    if spot is not None and spot.group(3) is None \
                            and spot.group(5) != "-":
                        where, off = spot.group(2), spot.group(6)
                        at = int(off, 16) if off else 0
                        index = int(seed[5:] or 0)
                        if ((where == "esp" and at == esp + 4 * index)
                                or (where == "ebp" and frame
                                    and at == 8 + 4 * index)):
                            pushed_base = self._seed_base
            elif mnem == "pop":
                esp -= 4
            elif mnem == "sub" and first == "esp" and _IMM.match(rest):
                esp += int(rest, 0)
            elif mnem == "add" and first == "esp" and _IMM.match(rest):
                esp -= int(rest, 0)
            elif mnem == "mov" and first == "ebp" and rest == "esp" and pushed_ebp:
                frame = True
            elif mnem == "call":
                if called is not None:
                    esp -= self._source.popped(called)

            # push imm / pop reg — способ MSVC положить в регистр малое число.
            if mnem == "push" and _IMM.match(ops.strip()):
                pending_push = int(ops.strip(), 0)
            elif mnem == "pop" and _REG.match(ops.strip()):
                if pending_push is not None:
                    nums[ops.strip()] = pending_push
                    regs.pop(ops.strip(), None)
                else:
                    nums.pop(ops.strip(), None)
                    regs.pop(ops.strip(), None)
                pending_push = None
            elif mnem not in ("cmp", "test", "nop"):
                pending_push = None

            addr = nxt

    def _switch(self, body, ops: str, flag, regs, nums, esp, frame,
                pushed_ebp, pending_push, slots, queue, queued) -> bool:
        """Таблица `switch` за косвенным переходом. True — разобрана.

        Форма одна и та же у всего MSVC 7.1: `jmp DWORD PTR [reg*4+таблица]`.
        Границу берём не из `cmp` — он к этому месту мог уже смениться, — а из
        самой таблицы: слово, которое не указывает внутрь тела, её и кончает.
        Так же кончается и таблица, до которой мы не дотянулись вовсе.
        """
        spot = _TABLE.search(ops)
        if spot is None:
            return False
        at = int(spot.group(2), 16)
        taken = 0
        for step in range(_SWITCH_LIMIT):
            word = self._source.read(at + step * 4, 4)
            if word is None or len(word) != 4:
                break
            target = int.from_bytes(word, "little")
            if target not in body.code:
                break
            taken += 1
            mark = _mark(target, regs, slots)
            if mark in queued:
                continue
            queued.add(mark)
            queue.append((target, (dict(regs), dict(nums), flag, esp, frame,
                                   pushed_ebp, pending_push, dict(slots))))
        return taken > 0

    def _branch(self, mnem: str, ops: str, nums: dict[str, int],
                flag: tuple[str, int] | None, here: int):
        """Куда идти после перехода: None — дальше, адрес — назад в цикл."""
        target = _target_of(ops)
        if target is None:
            return None
        if target > here:
            return None                       # переход вперёд не берём
        if mnem == "jmp":
            return "unresolved"               # безусловный назад — не наш случай
        if flag is None or flag[0] not in nums:
            return "unresolved"
        value, want = nums[flag[0]], flag[1]
        if mnem in ("jne", "jnz", "loop"):
            return target if value != want else None
        if mnem in ("je", "jz"):
            return target if value == want else None
        if mnem in ("jg", "jnle", "ja", "jnbe"):
            return target if value > want else None
        if mnem in ("jl", "jnge", "jb", "jnae"):
            return target if value < want else None
        if mnem in ("jge", "jnl", "jae", "jnb"):
            return target if value >= want else None
        if mnem in ("jle", "jng", "jbe", "jna"):
            return target if value <= want else None
        return "unresolved"

    def _offset(self, mem, nums: dict[str, int]) -> int | None:
        _width, _reg, index, scale, sign, off = mem.groups()
        delta = int(off, 16) if off else 0
        if sign == "-":
            delta = -delta
        if index is None:
            return delta
        if not self._resolve_indexed or index not in nums:
            return None
        delta = (delta + nums[index] * int(scale)) & 0xFFFFFFFF
        return delta - 0x100000000 if delta >= 0x80000000 else delta

    def _step(self, mnem: str, ops: str, regs: dict[str, int],
              nums: dict[str, int], depth: int, stack_arg: int | None = None,
              frame: bool = False, esp: int = 0,
              slots: dict | None = None):
        """Один шаг модели. Возвращает имя регистра-счётчика, если он менялся."""
        first, _, rest = ops.partition(",")
        first = first.strip()
        rest = rest.strip()
        if slots is None:
            slots = {}

        # Абсолютный слот известен только после записи прослеженной базы
        # на этом пути. Содержимое образа не доказывает связь с объектом.
        # ArenaInit_81e98c сохраняет block в 0x009c21fc и перечитывает его
        # перед записью +0x10 (0x0081e9dd); без слота предел был +0x0c.
        absolute = _ABSOLUTE.fullmatch(first)
        load = _ABSOLUTE_DWORD.fullmatch(rest)
        # objdump опускает DWORD PTR у accumulator moffs (A1/A3).
        # Ширину доказывает только mov с полным 32-битным регистром.
        if mnem == "mov":
            if (_REG.fullmatch(rest)
                    and re.fullmatch(r"ds:0x[0-9a-fA-F]+", first)):
                absolute = _ABSOLUTE.fullmatch("DWORD PTR " + first)
            if (_REG.fullmatch(first)
                    and re.fullmatch(r"ds:0x[0-9a-fA-F]+", rest)):
                load = _ABSOLUTE_DWORD.fullmatch("DWORD PTR " + rest)
        if mnem == "mov" and _REG.fullmatch(first) and load:
            key = ("absolute", int(load[1] or load[2], 16))
            if key in slots:
                regs[first] = slots[key]
                nums.pop(first, None)
                return None

        if mnem == "call" or _is_string_write(mnem, ops):
            _forget_absolute(slots)
        elif mnem in _WRITES_FIRST and absolute:
            address = int(absolute[2] or absolute[3], 16)
            _forget_absolute(slots, address, _WIDTH[absolute[1]])
            if mnem == "mov" and absolute[1] == "DWORD" and rest in regs:
                slots[("absolute", address)] = regs[rest]
        elif mnem in _WRITES_FIRST and re.fullmatch(
                r"ds:0x[0-9a-fA-F]+", first):
            # A2 prints without a width too (mov ds:ADDR,al). Its partial
            # store must not leave an earlier DWORD alias alive.
            _forget_absolute(slots)
        elif mnem in _WRITES_FIRST and "[" in first:
            spot = _MEM.fullmatch(first)
            if spot is None:
                _forget_absolute(slots)
            else:
                width, reg, *_ = spot.groups()
                delta = self._offset(spot, nums)
                if reg in nums and delta is not None:
                    _forget_absolute(slots, (nums[reg] + delta) & 0xffffffff,
                                    _WIDTH.get(width or "DWORD", 4))
                elif reg not in regs and not (reg == "esp"
                        or reg == "ebp" and frame):
                    _forget_absolute(slots)

        # Строковая операция: пишет по edi столько слов, сколько в ecx.
        if _is_string_write(mnem, ops):
            self._string_op(mnem, ops, regs, nums)
            return None

        if mnem == "call":
            self._call(ops, regs, nums, depth, stack_arg)
            return None

        mem = _MEM.search(ops)

        # Обращение по базе с известным смещением -- в `reach`. `lea`
        # адрес берёт и не обращается никуда.
        if mem is not None and mnem != "lea":
            width, reg, index, _scale, sign, off = mem.groups()
            delta = self._offset(mem, nums)
            if reg in regs and delta is not None:
                self._touch(regs[reg] + delta + _WIDTH.get(width or "DWORD", 4))

        # Запись в память по базе.
        if mem is not None and mnem in _WRITES_FIRST and first.startswith(
                ("BYTE", "WORD", "DWORD", "QWORD", "TBYTE", "XMMWORD", "[")):
            width, reg, index, _scale, sign, off = mem.groups()
            if reg not in regs and (reg == "esp"
                                    or (reg == "ebp" and frame)):
                self.out.framed = True
                # Слот кадра держит базу не хуже регистра. MSVC спиллит
                # `this` туда, как только регистр под ним понадобился под
                # что-то другое: `RebuildPartList_7bea80` (`0x007bea80`)
                # занимает `edi` под индекс поля и кладёт объект в
                # `[esp+0xc]`, а обе свои записи `[this+0x70]` делает по
                # перечитанному оттуда `ebx`. Не помня слота, разбор терял
                # базу на спилле и объявлял оригинал пишущим до `+0x70` при
                # нашем `+0x74` — ложное «мы пишем дальше», ровно тот класс,
                # ради которого проверка заведена.
                key = _slot_key(reg, sign, off, index, esp, frame)
                if key is not None:
                    if (mnem == "mov" and (width or "DWORD") == "DWORD"
                            and rest in regs):
                        slots[key] = regs[rest]
                    else:
                        slots.pop(key, None)
            else:
                self.out.touched = True
            if reg in regs:
                delta = self._offset(mem, nums)
                if delta is None:
                    self.out.indexed = True
                else:
                    self._note(regs[reg] + delta
                               + _WIDTH.get(width or "DWORD", 4))

        # Обратная сторона спилла: база, снятая со слота кадра. Стои́т до
        # общего правила «всякая другая запись в регистр рвёт связь с базой»,
        # иначе перечитанный объект теряется у самого чтения.
        if (mnem == "mov" and mem is not None and _REG.match(first)
                and slots):
            width, reg, index, _scale, sign, off = mem.groups()
            if reg not in regs:
                key = _slot_key(reg, sign, off, index, esp, frame)
                if (key is not None and key in slots
                        and (width or "DWORD") == "DWORD"):
                    regs[first] = slots[key]
                    nums.pop(first, None)
                    return None

        # Обновление регистров.
        if mnem == "lea" and mem is not None:
            _w, reg, index, _s, sign, off = mem.groups()
            delta = self._offset(mem, nums)
            if index is not None and delta is not None and reg in nums:
                value = (nums[reg] + delta) & 0xFFFFFFFF
                regs.pop(first, None)
                nums[first] = value
                return None
            if delta is not None and reg in regs:
                regs[first] = regs[reg] + delta
            else:
                regs.pop(first, None)
            nums.pop(first, None)
            return None

        if mnem == "mov" and mem is None and _REG.match(first):
            if rest in regs:
                regs[first] = regs[rest]
                nums.pop(first, None)
                return None
            if _IMM.match(rest):
                nums[first] = int(rest, 0)
                regs.pop(first, None)
                return None
            if rest in nums:
                nums[first] = nums[rest]
                regs.pop(first, None)
                return None
            regs.pop(first, None)
            nums.pop(first, None)
            return None

        if mnem == "xor" and _REG.match(first) and first == rest:
            nums[first] = 0
            regs.pop(first, None)
            return None

        # Шаг цикла бывает не литералом, а регистром с известным числом.
        # `WidenRowsSse_8187bb` (`0x008187bb`) кладёт `mov eax,0x10` перед
        # циклом и двигает приёмник `add edi,eax` восемь витков: разбор шага
        # не применял, терял базу на первом же витке и объявлял оригинал
        # пишущим до `+0x10` при записи до `+0x80`. Ложное «мы пишем дальше»
        # — ровно тот класс, ради которого проверка заведена.
        if (mnem in ("add", "sub") and _REG.match(first)
                and not _IMM.match(rest) and rest in nums
                and (first in regs or first in nums)):
            step = nums[rest]
            if first in regs:
                regs[first] += step if mnem == "add" else -step
            if first in nums:
                nums[first] += step if mnem == "add" else -step
                return first
            return None

        if mnem in ("add", "sub") and _REG.match(first) and _IMM.match(rest):
            step = int(rest, 0)
            if first in regs:
                regs[first] += step if mnem == "add" else -step
            if first in nums:
                nums[first] += step if mnem == "add" else -step
                return first
            return None

        if mnem in ("dec", "inc") and _REG.match(first):
            step = -1 if mnem == "dec" else 1
            # Смещение от базы шагом на единицу не рвётся: `inc eax` сдвигает
            # его, а не теряет. Строка `regs.pop` стояла здесь после того, как
            # смещение уже поправлено, и выбрасывала базу у всякого цикла,
            # который шагает по единице. `ResetBlockRecords_800899`
            # (`0x00800899`) кончается таким: `add eax,0x12e`, а дальше три
            # записи по `[eax-8]`, `[eax]`, `[eax+8]` и `inc eax; inc eax`.
            # Первый виток учитывался, второй уходил «мимо базы», и оригинал
            # объявлялся пишущим до `+0x138` при записи по `+0x138` шириной в
            # слово, то есть до `+0x13a`. Ложное «мы пишем дальше» — ровно тот
            # класс, что трижды находился здесь 3 сентября.
            carried = first in regs
            if carried:
                regs[first] += step
            if first in nums:
                nums[first] += step
                return first
            if not carried:
                regs.pop(first, None)
            return None

        # Любая другая запись в регистр рвёт связь с базой.
        if (mnem in _WRITES_FIRST and _REG.match(first)
                and (mnem != "imul" or "," in ops)):
            if not (mnem in _COPY and rest in regs):
                regs.pop(first, None)
                nums.pop(first, None)
        return None

    def _string_op(self, mnem: str, ops: str, regs: dict[str, int],
                   nums: dict[str, int]) -> None:
        """`rep movs`/`rep stos`: запись идёт по edi, длина лежит в ecx."""
        self.out.touched = True
        # Ширину брать разбором, а не поиском подстроки: "WORD PTR" лежит
        # внутри "DWORD PTR", и наивный поиск считал слово полусловом —
        # `rep movsd` на пятнадцать слов давал +0x26 вместо +0x44.
        token = _PTR.search(ops)
        width = _WIDTH.get(token.group(1), 4) if token else 4
        count = nums.get("ecx")
        # `movs` ещё и читает по esi -- это в `reach`, и только это.
        head = ops.split()[0] if mnem in _REP_PREFIX and ops.split() else mnem
        if (head in _STRING_HEADS and head.startswith("movs")
                and "esi" in regs and count is not None):
            self._touch(regs["esi"] + count * width)
        if "edi" not in regs:
            return
        if count is None:
            # Длина неизвестна — запись уходит неизвестно куда.
            self.out.indexed = True
            return
        self._note(regs["edi"] + count * width)
        regs["edi"] += count * width
        nums["ecx"] = 0

    def _call(self, ops: str, regs: dict[str, int], nums: dict[str, int],
              depth: int, stack_arg: int | None = None) -> None:
        """Прямой вызов с базой в ecx раскрывается вглубь.

        Оригинал зовёт конструктор базового класса, а наш GCC его инлайнит:
        без спуска вглубь у оригинала не видно ни одной записи, которую мы
        делаем сами.

        Ничьи регистры после вызова сбрасываются не все подряд, а только те,
        которые вызванный действительно пишет. MSVC 7.1 знал, чего его
        функция не трогает, и протаскивал через вызов живое значение — тот же
        `this`. `Fill_7ea050` зовёт `0x7e9ef0`, а `ecx` держит объект и после
        вызова: сбросив его вслепую, разбор терял все записи хвоста и
        объявлял расхождение там, где обе стороны пишут одно.
        """
        operand = ops.strip()
        first = operand.split()[0] if operand else ""
        # `CodeAt` собирается GCC в `mov eax,ADDR; call eax`: адрес известен
        # модели числом, и вызов по нему так же прям, как `call ADDR` у MSVC.
        # Нераскрытый, он оставлял нашу сторону без записей вызванной, тогда
        # как оригинал их видел (`LoadMilestoneInfo_5f6430`, `0x5ec420`).
        if first in nums:
            first = format(nums[first], "x")
        direct = re.fullmatch(r"(?:0x)?[0-9a-f]+", first)
        if direct and depth < _CALL_DEPTH:
            if "ecx" in regs:
                self.run(int(first, 16), regs["ecx"], depth + 1)
            elif stack_arg is not None:
                # У свободной функции объект приходит первым аргументом на
                # стеке, и MSVC оставлял вызовом ровно то, что наш GCC
                # инлайнит. `Shutdown_839440` (`0x00839440`) пишет сама только
                # до `+0x6c`, а всё остальное делают `0x00838930` и
                # `0x008368f0`, которым она кладёт объект через `push esi`.
                self.run(int(first, 16), stack_arg, depth + 1, seed="stack")
        dead = self._clobbers(int(first, 16), depth) if direct else set(_VOLATILE)
        for reg in dead:
            regs.pop(reg, None)
            nums.pop(reg, None)

    def _clobbers(self, entry: int, depth: int) -> set[str]:
        """Ничьи регистры, которые тело по адресу `entry` пишет.

        Считается по всем инструкциям тела, а не по одному исполненному пути:
        нам нужна верхняя оценка порчи, и путь, который модель не прошла,
        портит ровно так же. Нераскрытый вызов внутри считается портящим всё.
        """
        if entry in self._clobber_cache:
            return self._clobber_cache[entry]
        self._clobber_cache[entry] = set(_VOLATILE)   # на время рекурсии
        body = self._source.body(entry)
        if body is None:
            return self._clobber_cache[entry]
        dead: set[str] = set()
        for mnem, ops, _nxt in body.code.values():
            if len(dead) == len(_VOLATILE):
                break
            first = ops.partition(",")[0].strip()
            whole = _whole_reg(first)
            if mnem == "call":
                target = ops.strip().split()[0] if ops.strip() else ""
                if re.fullmatch(r"(?:0x)?[0-9a-f]+", target) and depth + 1 < _CALL_DEPTH:
                    dead |= self._clobbers(int(target, 16), depth + 1)
                else:
                    dead |= set(_VOLATILE)
                continue
            # Счётчик съедает ПРЕФИКС повторения, а не сама строковая
            # операция: `movs` и `stos` без него ecx не трогают вовсе. Та же
            # подстрока, что стояла здесь, совпадала с `movsx` -- знаковым
            # чтением, -- и всякий вызванный, где оно есть, объявлялся
            # затирающим ecx. База, пронесённая вызывающим через вызов, после
            # этого терялась: ровно тот класс, что стои́т в счётчике
            # «мимо базы».
            if mnem in _REP_PREFIX:
                dead.add("ecx")
                continue
            if mnem == "pop" and whole in _VOLATILE:
                dead.add(whole)
                continue
            if (mnem in _WRITES_FIRST and whole in _VOLATILE
                    and (mnem != "imul" or "," in ops)):
                dead.add(whole)
        self._clobber_cache[entry] = dead
        return dead


def _target_of(ops: str) -> int | None:
    """Адрес, на который ведёт переход, или None, если операнд не число."""
    operand = ops.strip()
    if not re.fullmatch(r"(?:0x)?[0-9a-f]+", operand):
        # objdump модуля печатает "701fa780 <имя+0x70>"
        head = operand.split()[0] if operand else ""
        if not re.fullmatch(r"[0-9a-f]+", head):
            return None
        operand = head
    return int(operand, 16)


def _stack_tail_intact(body: Body) -> bool:
    """Узкий wrapper не меняет аргумент и не выдаёт адрес своего стека.

    Без вызовов, выдачи esp/ebp и любых явных записей в память wrapper
    не меняет аргумент ни прямо, ни через неизвестный указатель.
    esp==0 отдельно проверяется на самом ребре; один jmp 0x00652b00
    сохраняет первый аргумент для 0x007c7250.
    """
    plain = {"mov", "lea", "push", "pop", "add", "sub", "cmp", "test", "nop"}
    rows = sorted(body.code.items())
    stack = 0
    for index, (_addr, (mnem, ops, _)) in enumerate(rows):
        first, _, rest = ops.partition(",")
        first, rest = first.strip(), rest.strip()
        if mnem.startswith("j"):
            if (mnem != "jmp" or index != len(rows) - 1
                    or _target_of(ops) is None):
                return False
            continue
        if mnem not in plain:
            return False
        if mnem in _WRITES_FIRST or mnem == "lea":
            if first not in {"eax", "ebx", "ecx", "edx", "esi", "edi",
                             "ebp", "esp"}:
                return False
        if mnem in ("push", "pop"):
            if first in ("esp", "ebp") or not (
                    _REG.fullmatch(first) or mnem == "push" and _IMM.fullmatch(first)):
                return False
            stack += 4 if mnem == "push" else -4
        if mnem in ("mov", "lea") and (
                rest in ("esp", "ebp") or mnem == "lea"
                and re.search(r"\b(?:esp|ebp)\b", rest)):
            return False
        if first == "esp" and not (mnem in ("add", "sub")
                                   and _IMM.fullmatch(rest)):
            return False
        if first == "esp":
            amount = int(rest, 0)
            if amount < 0:
                return False
            stack += amount if mnem == "sub" else -amount
        if stack < 0:
            return False
        if mnem in _WRITES_FIRST and re.search(r"\b(?:esp|ebp)\b", first):
            if first != "esp":
                return False
    return bool(rows) and stack == 0


def _write_free_leaf(body: Body, source: Source) -> bool:
    """Закрытый список эффектов: leaf пишет только регистры/свой стек.

    Косвенное ребро допускается только для cmp/ja/jmp таблицы с полностью
    проверенными внутренними целями. Неизвестный эффект/вызов — не proof.
    """
    register = re.compile(r"(?:e?[abcd]x|[abcd][hl]|e?[sd]i|e?[bs]p)$")
    writes = {"mov", "movzx", "movsx", "lea", "add", "sub", "adc", "sbb",
              "and", "or", "xor", "not", "neg", "inc", "dec", "shl", "shr",
              "sar", "rol", "ror", "rcl", "rcr", "bsf", "bsr", "shld", "shrd"}
    rows = sorted(body.code.items())
    tables = {}
    for index, (_addr, (mnem, ops, _)) in enumerate(rows):
        first = ops.partition(",")[0].strip()
        if mnem in writes:
            if not register.fullmatch(first) or first == "esp":
                return False
        elif mnem in ("mul", "imul", "div", "idiv"):
            if "," in ops and not register.fullmatch(first):
                return False
        elif mnem in ("push", "pop"):
            if not register.fullmatch(first) or first == "esp":
                return False
        elif mnem in ("cmp", "test", "ret", "nop", "cdq"):
            pass
        elif mnem.startswith("j"):
            target = _target_of(ops)
            if target is not None:
                if target not in body.code:
                    return False
                continue
            table = (_TABLE.fullmatch(ops[len("DWORD PTR "):])
                     if ops.startswith("DWORD PTR ") else None)
            if mnem != "jmp" or table is None or index < 2:
                return False
            cmp = rows[index - 2][1]
            guard = rows[index - 1][1]
            match = re.fullmatch(table[1] + r",0x([0-9a-fA-F]+)", cmp[1])
            if (cmp[0] != "cmp" or match is None or guard[0] != "ja"
                    or _target_of(guard[1]) not in body.code):
                return False
            # Ни одно другое ребро не обходит cmp/ja и не входит в jmp.
            protected = {rows[index - 1][0], rows[index][0]}
            if any(m.startswith("j") and _target_of(o) in protected
                   for m, o, _ in body.code.values()):
                return False
            count = int(match[1], 16) + 1
            if count > _SWITCH_LIMIT:
                return False
            address = int(table[2], 16)
            targets = []
            for offset in range(count):
                word = source.read(address + 4 * offset, 4)
                if (word is None or len(word) != 4
                        or int.from_bytes(word, "little") not in body.code):
                    return False
                targets.append(int.from_bytes(word, "little"))
            tables[_addr] = targets
        else:
            return False
    if not rows:
        return False
    # push/pop пишут только ниже входного esp и возвращают тот же адрес
    # возврата на каждом пути; иначе ret сам становится неизвестным ребром.
    pending = [(body.entry, 0)]
    seen = set()
    while pending:
        address, stack = pending.pop()
        if (address, stack) in seen:
            continue
        if address not in body.code or len(seen) >= _PATH_LIMIT:
            return False
        seen.add((address, stack))
        mnem, ops, nxt = body.code[address]
        stack += 4 if mnem == "push" else -4 if mnem == "pop" else 0
        if stack < 0:
            return False
        if mnem == "ret":
            if stack != 0:
                return False
            continue
        if mnem.startswith("j"):
            targets = tables.get(address, [_target_of(ops)])
            pending.extend((target, stack) for target in targets)
            if mnem == "jmp":
                continue
        pending.append((nxt, stack))
    return True


def extent(source: Source, entry: int, seed: str = "ecx",
           allow_acyclic_backedge: bool = False) -> Extent:
    """Как далеко от базы пишет тело по адресу `entry`.

    `seed` говорит, что считать базой: `ecx` — объект у члена класса,
    `stack` — первый аргумент у свободной функции.
    """
    machine = _Machine(source, allow_acyclic_backedge)
    machine.run(entry, seed=seed)
    return machine.finish()


# Данные, которые библиотека mingw кладёт в `.text`: `libdinput8.a` держит
# там массивы `DIOBJECTDATAFORMAT` (`c_rgodfDIKeyboard`, `c_rgodfDIMouse2`,
# `c_rgodfDIJoy2`), на которые ссылаются `c_dfDI*` из `.rdata`. Своему exe
# они нужны вместо таблиц оригинала; objdump читает их байты как код, и
# `globals` видела в этом мусоре «запись» в `0x00890148` и `0x008b0148`.
_DATA_IN_TEXT = re.compile(r"_?c_rgodfDI\w+$")


def module_bodies_intel(asi: Path) -> dict[str, list[tuple[int, str, str]]]:
    """Имя функции в модуле -> инструкции с адресами, синтаксис как у оригинала."""
    text = subprocess.run(
        ["objdump", "-d", "-M", "intel", "--no-show-raw-insn", "-C", str(asi)],
        capture_output=True, text=True, check=True).stdout

    bodies: dict[str, list[tuple[int, str, str]]] = {}
    current: str | None = None
    for line in text.splitlines():
        head = _SYMBOL.match(line.strip())
        if head is not None:
            current = head.group(2)
            if _DATA_IN_TEXT.match(current):
                current = None
                continue
            bodies[current] = []
            continue
        insn = _INSN.match(line)
        if insn is not None and current is not None:
            bodies[current].append(
                (int(insn.group(1), 16), insn.group(2),
                 insn.group(3).split("#")[0].strip()))
    return bodies


def module_entry(bodies: dict[str, list[tuple[int, str, str]]],
                 name: str) -> int | None:
    """Адрес входа символа в модуле."""
    insns = bodies.get(name)
    return insns[0][0] if insns else None


def load_baseline(path: Path) -> set[int]:
    """Разобранный остаток: строка гасит один адрес подмены."""
    found: set[int] = set()
    if not path.exists():
        return found
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.split("#", 1)[0].strip()
        if line:
            found.add(int(line.split()[0], 16))
    return found

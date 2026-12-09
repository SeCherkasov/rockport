"""Сверка соглашений о вызове: сколько байт аргументов снимает оригинал и
сколько снимаем мы.

Ошибка этого рода не видна ни в логике, ни в игре сразу. Если подмена
объявлена cdecl там, где оригинал кончается на `ret 0x10`, каждый вызов из
не восстановленного кода оставляет на стеке шестнадцать лишних байт. Кадр
вызывающего съезжает, и падение приходит позже и в другом месте — обычно как
переход по бессмысленному адресу, когда съехавший кадр наконец возвращается.

Проверка механическая: у каждой функции-оригинала берётся операнд её `ret`,
у нашей — тот же операнд из собранного модуля. Они обязаны совпадать.
"""

from __future__ import annotations

import re
import subprocess
from pathlib import Path

from .disasm import GAME_HIGH, GAME_LOW, disassemble

# Демангленное имя из objdump: `bool nfs::attrib::TableInsert<16u>(...)`.
_SYMBOL = re.compile(r"^[0-9a-f]+ <(.+)>:$")
_RET = re.compile(r"\bret\s*(?:\$0x([0-9a-f]+))?$")


_ABS_TARGET = re.compile(r"^0x([0-9a-f]+)$")


def original_ret(binary, va: int, end: int, bounds=None,
                 depth: int = 3) -> set[int]:
    """Сколько байт аргументов снимает оригинал.

    У функции может не быть своего `ret`: она кончается переходом в другую, и
    операнд живёт там. Таких среди подмен две тысячи из двадцати четырёх, то
    есть каждая двенадцатая, и раньше все они просто выпадали из проверки.
    `bounds` — функция «адрес -> конец функции» из базы; с ней переход
    прослеживается на `depth` шагов вглубь. Пустое множество остаётся только
    там, где цель перехода неизвестна (косвенный переход, чужой адрес).
    """
    body = list(disassemble(binary, va, end))

    # Куда прыгают изнутри тела: только эти адреса воскрешают код после
    # безусловного перехода.
    targets: set[int] = set()
    for insn in body:
        if insn.mnem.startswith("j"):
            m = _ABS_TARGET.match(insn.ops.strip())
            if m is not None:
                targets.add(int(m.group(1), 16))

    out: set[int] = set()
    last = None
    reachable = True
    for insn in body:
        if insn.va in targets:
            reachable = True
        if reachable and insn.mnem == "ret":
            out.add(int(insn.ops, 16) if insn.ops else 0)
        if reachable:
            last = insn
        if insn.mnem == "ret" or (insn.mnem == "jmp" and reachable):
            reachable = False
    if out or depth <= 0 or bounds is None or last is None or last.mnem != "jmp":
        return out
    m = _ABS_TARGET.match(last.ops.strip())
    if m is None:
        return out
    target = int(m.group(1), 16)
    if va <= target < end:  # переход внутрь себя — не хвостовой
        return out
    target_end = bounds(target)
    if target_end is None:
        return out
    return original_ret(binary, target, target_end, bounds, depth - 1)


# Жадно и до конца строки: имя шаблона содержит `>` внутри себя, и
# `[^>]+` обрывало его на первом же — `CopyThreeIndirect<48u, 16u`
# вместо полного имени. Хвост не находился, и пять подмен уходили в
# «не проверено» с пометкой «соглашение задаёт цель перехода».
_TABLE_JMP = re.compile(r"^(?:DWORD PTR )?\[[a-z]{3}\*[0-9]\+0x[0-9a-f]+\]$")
_IMPORT_JMP = re.compile(r"^(?:DWORD PTR )?ds:0x[0-9a-f]+$")


def tail_reason(binary, va: int, end: int, bounds=None, depth: int = 3) -> str:
    """Почему у оригинала нет своего операнда `ret`.

    Пустое множество у `original_ret` — не одно явление, а три, и только одно
    из них долг. Переход в импорт и переход по таблице `switch` — законные:
    сверять там нечего или операнд лежит в ветвях таблицы, которых в базе нет
    отдельными телами. Всё остальное значит, что цепочку не проследили, и это
    надо разбирать, а не заносить в счётчик.
    """
    insns = list(disassemble(binary, va, end))
    if not insns:
        return "тело пусто"
    last = insns[-1]
    if last.mnem != "jmp":
        # Тело без `ret`, кончающееся на `call`, управление не возвращает: так
        # выглядит всякий бросок исключения (`_CxxThrowException` по
        # 0x007C56B0) и всякий вызов `abort`. Сравнивать там нечего по
        # построению — кадр вызывающего разбирает раскрутка, а не `ret`, — и
        # это не долг разбора, а отсутствие вопроса. То же правило записано у
        # `polarity` в nfsre/symeval.py. 10 сентября 2026 этим объяснились
        # все 57 строк класса, и все 57 -- `nfs::stl::ThrowLengthError`.
        if last.mnem == "call":
            return "управление не возвращается — тело кончается на `call`"
        return "нет ни `ret`, ни хвостового перехода"
    ops = (last.ops or "").strip()
    if _IMPORT_JMP.match(ops):
        return "хвостовой переход в импорт — у цели нет тела в образе"
    if _TABLE_JMP.match(ops):
        return "хвостовой переход по таблице `switch` — операнд лежит в ветвях"
    m = _ABS_TARGET.match(ops)
    if m is not None and bounds is not None and depth > 0:
        target = int(m.group(1), 16)
        if not (va <= target < end):
            target_end = bounds(target)
            if target_end is not None:
                return tail_reason(binary, target, target_end, bounds, depth - 1)
            return f"цель перехода 0x{target:08x} — не начало известного тела"
    return f"хвостовой переход `{ops}` не прослежен"


# Цель без смещения: `<имя>`, а не `<имя+0x50>`. Хвостовой переход всегда
# ведёт в НАЧАЛО чужого тела, тогда как `<имя+0x50>` -- это обычная ветвь
# внутри самой функции, которую GCC развернул в переход назад. Пока смещение
# сюда попадало, последний такой переход объявлялся хвостом, символа с именем
# `имя+0x50` в модуле нет, и подмена уходила в «у нашей подмены нет своего
# `ret`» -- то есть в жалобу, неотличимую от настоящей.
_JMP_SYMBOL = re.compile(r"\bjmp\s+[0-9a-f]+ <([^+>]+)>\s*$")
_JMP_REGISTER = re.compile(r"\bjmp\s+\*%(\w+)$")
_MOV_IMM = re.compile(r"\bmov\s+\$0x([0-9a-f]+),%(\w+)$")

# Прямой `jmp <адрес> <имя+0xСМЕЩ>` в копии exe (make view): цель переведена
# на адрес оригинала, и objdump подписывает её резервом плюс смещением. Сам
# адрес в операнде -- адрес оригинала, а подпись -- не имя тела: тела с именем
# `nfs_reserve_start` в модуле нет, и раньше такой хвост не узнавался вовсе.
# Окно то же, что у `consts`: образ игры до конца резерва, наш код выше.
_JMP_DIRECT = re.compile(r"\bjmp\s+([0-9a-f]+)\s*<[^+<>]+\+0x[0-9a-f]+>\s*$")


# Приёмник инструкции в синтаксисе AT&T -- последний операнд.
_WRITES = re.compile(r",%(\w+)$")
_POPS = re.compile(r"^pop\s+%(\w+)$")
_SCRATCH = ("eax", "ecx", "edx")


def _forget(immediates: dict[str, int], body: str) -> None:
    """Забыть числа в регистрах, которые эта инструкция переписывает."""
    if body.startswith("call"):
        # Ничьи регистры вызванный волен занять под своё.
        for name in _SCRATCH:
            immediates.pop(name, None)
        return
    written = _WRITES.search(body) or _POPS.match(body)
    if written is not None:
        immediates.pop(written.group(1), None)


def module_tails(asi: Path) -> dict[str, tuple[str, object]]:
    """Имя функции в модуле -> куда уходит её хвостовой переход.

    ("symbol", имя) — переход в другую нашу функцию; ("game", адрес) — в
    оригинал, что GCC пишет парой `mov $0xIMM,%eax; jmp *%eax`, а в копии exe
    (make view) — прямым `jmp <адрес> <nfs_reserve_start+0xСМЕЩ>`: адрес в
    операнде переведён копией на адрес оригинала.
    """
    text = subprocess.run(
        ["objdump", "-d", "--no-show-raw-insn", "-C", str(asi)],
        capture_output=True, text=True, check=True).stdout

    out: dict[str, tuple[str, object]] = {}
    current: str | None = None
    immediates: dict[str, int] = {}
    for line in text.splitlines():
        head = _SYMBOL.match(line)
        if head is not None:
            current = head.group(1)
            immediates = {}
            continue
        body = line.strip()
        if not body:
            current = None
            continue
        if current is None:
            continue
        imm = _MOV_IMM.search(body)
        if imm is not None:
            immediates[imm.group(2)] = int(imm.group(1), 16)
            continue
        # Известное число живёт в регистре только до следующей записи в него.
        # `mov $0x5b8390,%eax` выше по телу и `mov 0xc(%eax),%eax` перед самым
        # `jmp *%eax` -- это ДВА разных значения, и второе приходит из слота
        # vtable. Пока запись не гасила запомненное, хвостовым переходом
        # объявлялся адрес, к которому переход не имеет отношения, и операнд
        # `ret` брался у чужого тела: `ShowNameGroup_543180` числилась
        # снимающей 8 байт там, где не снимает ничего.
        _forget(immediates, body)
        named = _JMP_SYMBOL.search(body)
        if named is not None:
            out[current] = ("symbol", named.group(1))
            continue
        direct = _JMP_DIRECT.search(body)
        if direct is not None:
            target = int(direct.group(1), 16)
            if GAME_LOW <= target < GAME_HIGH:
                out[current] = ("game", target)
        register = _JMP_REGISTER.search(body)
        if register is not None and register.group(1) in immediates:
            out[current] = ("game", immediates[register.group(1)])
    return _undecorate_tails(out)


def _undecorate_tails(tails: dict[str, tuple[str, object]]
                      ) -> dict[str, tuple[str, object]]:
    """Та же развёртка `@_Z…@N`, что и у операндов ret."""
    plain = _undecorate({name: set() for name in tails})
    out: dict[str, tuple[str, object]] = {}
    for name in plain:
        if name in tails:
            out[name] = tails[name]
    for name, value in tails.items():
        out.setdefault(name, value)
    return out


def module_symbols(asi: Path) -> dict[str, set[int]]:
    """Имя функции в модуле -> множество операндов её `ret`."""
    text = subprocess.run(
        ["objdump", "-d", "--no-show-raw-insn", "-C", str(asi)],
        capture_output=True, text=True, check=True).stdout

    out: dict[str, set[int]] = {}
    current: str | None = None
    for line in text.splitlines():
        head = _SYMBOL.match(line)
        if head is not None:
            current = head.group(1)
            out[current] = set()
            continue
        if not line.strip():
            current = None
            continue
        if current is None:
            continue
        tail = _RET.search(line.strip())
        if tail is not None:
            out[current].add(int(tail.group(1), 16) if tail.group(1) else 0)
    return _undecorate(out)


def module_ud2_entries(asi: Path) -> list[tuple[int, str]]:
    """Адреса и имена символов модуля, чья первая инструкция -- `ud2`.

    Одной сигнатуры недостаточно, чтобы решить, является ли это тело
    зарегистрированной подменой: GCC может вынести явный trap в отдельный
    `.cold`-клон той же функции. Вызывающая проверка сопоставляет адреса с
    указателями конструктора `HookRegistration`; для `NFS_BIND_ENTRY` использует
    точный `nfs_code_<адрес>` linker alias.
    """
    text = subprocess.run(
        ["objdump", "-d", "--no-show-raw-insn", "-C", str(asi)],
        capture_output=True, text=True, check=True).stdout

    out: list[tuple[int, str]] = []
    current: tuple[int, str] | None = None
    for line in text.splitlines():
        head = _SYMBOL.match(line)
        if head is not None:
            current = (int(line.split(" ", 1)[0], 16), head.group(1))
            continue
        if current is None:
            continue
        body = line.strip()
        if not body:
            continue
        # Первая же инструкция тела: за ней смотреть нечего. С адресным
        # разбором linker alias сравнивается с действительной точкой входа.
        instruction = re.match(r"^[0-9a-f]+:\s*(\w+)(?:\s|$)", body)
        if instruction is not None and instruction.group(1) == "ud2":
            out.append((current[0], current[1]))
        current = None
    return out


_DECORATED = re.compile(r"^@(_Z.+)@\d+$")


def _undecorate(symbols: dict[str, set[int]]) -> dict[str, set[int]]:
    """Снять с имён fastcall-украшение `@имя@N` и доименовать их.

    objdump -C не деманглит такие имена: `@` по краям сбивает его с толку, и
    подмена с NFS_FASTCALL молча уезжает в «символа нет в модуле», а её `ret`
    никто не сверяет. Имена без украшения objdump уже вернул человеческими.
    """
    decorated = {name: m.group(1) for name in symbols
                 if (m := _DECORATED.match(name)) is not None}
    if not decorated:
        return symbols
    plain = subprocess.run(
        ["c++filt"], input="\n".join(decorated.values()),
        capture_output=True, text=True, check=True).stdout.splitlines()
    for name, readable in zip(decorated, plain):
        symbols[readable] = symbols.pop(name)
    return symbols


# Ведущее `::` у полного имени: `&::nfs::stl::RotateWords` в исходнике и
# `&nfs::stl::RotateWords` от деманглера — одно имя. Гасится везде, где `::`
# не следует за словом: в начале имени, после `&`, `*`, `<`, `,` и пробела.
_ROOT_SCOPE = re.compile(r"(?<![\w:]):{2}")


# Встроенный тип пишется в исходнике короче, чем его печатает деманглер:
# `unsigned` против `unsigned int`. Приводится к длинной записи, потому что
# длинная — это то, что придёт из модуля.
_SPELLING = {"unsigned": "unsigned int", "signed": "int", "signed int": "int",
             "unsigned long": "unsigned long", "long int": "long"}


def _plain(name: str) -> str:
    """Имя без ведущих `::` и с полной записью встроенного типа."""
    name = _ROOT_SCOPE.sub("", name)
    joined = " ".join(name.split())
    return _SPELLING.get(joined, _pointer_type(joined) or name)


# Указатель на встроенный тип деманглер тоже печатает по-своему: `const char*`
# приходит как `char const*`, `unsigned*` -- как `unsigned int*`. Шаблонный
# аргумент-тип такого вида уводил подмену в «символа нет в модуле»: так
# выпадали два реле 0x00862ADE и 0x00862B92 (audio/streamrelays.cpp).
_POINTER = re.compile(r"^(const\s+)?([\w ]+?)\s*((?:\*\s*(?:const\s*)?)+|&)$")


def _pointer_type(text: str) -> str | None:
    m = _POINTER.match(text)
    if m is None:
        return None
    base = _SPELLING.get(m.group(2), m.group(2))
    if m.group(1):
        base += " const"
    return base + "".join(m.group(3).split()).replace("const", " const")


def _same_arg(arg: str, want: str) -> bool:
    """Один шаблонный аргумент из модуля и из NFS_BIND_CODE — одно и то же?

    Демангляция снимает запись числа: `<0x10>` возвращается как `<16u>`,
    а аргумент-функция — с `&` впереди. Сравниваем по значению там, где обе
    стороны читаются как число, и по тексту в остальных случаях.
    """
    left = _numeric(arg)
    right = _numeric(want)
    if left == right:
        return True
    try:
        return int(left, 0) == int(right, 0)
    except ValueError:
        return False


def _numeric(text: str) -> str:
    """Привести шаблонный аргумент к виду, в котором его можно сравнивать.

    Демангляция печатает не только суффикс типа, но и приведение впереди:
    `LatchInto<0xc, 0x44, 1>` из исходника возвращается как
    `LatchInto<12u, 68u, (unsigned char)1>`. Без снятия этой скобки десять
    подмен-шаблонов молча уезжали в «символа нет в модуле» — и не сверялись
    ни `abi`, ни `regs`, ни `bounds`, ни одной проверкой вообще.
    """
    out = _plain(text.strip()).lstrip("&")
    out = re.sub(r"^\((?:unsigned|signed|const|long|short|char|int|bool"
                 r"|_Bool|\s)+\)\s*", "", out)
    out = out.strip().rstrip("uUlL")
    return {"true": "1", "false": "0"}.get(out, out)


_CLONE_TAIL = re.compile(r"\.(?:part|constprop|isra|cold|lto_priv)(?:\.\d+)*$")


def find_symbol(symbols: dict[str, set[int]], cpp_name: str) -> list[str]:
    """Наше имя из NFS_BIND_CODE -> имена в модуле.

    Шаблоны деманглятся с суффиксом типа у аргумента (`<16>` становится
    `<16u>`), поэтому сравнивать приходится по значению, а не по тексту.
    Аргумент-функция деманглится с `&` впереди, его тоже надо снять — иначе
    подмена молча уезжает в «символа нет в модуле» и её `ret` никто не сверит.

    Ведущее `::` деманглер не печатает. Сорок шесть подмен партии 54, у которых
    шаблонным аргументом стои́т указатель на нашу же функцию, записаны в
    исходнике от корня (`&::nfs::attrib::HandleAssign`) — и выпали разом и из
    `abi`, и из `regs`, где счётчик «пропущено» показал то же число.
    """
    # `NFS_BIND_CODE(0x…, (nfs::unknown::WalkTable<0x04u, 0x00u, 4u, 0u>));`:
    # скобки вокруг имени стоя́т затем, чтобы запятые шаблона не разошлись по
    # аргументам макроса. Именем они не являются, и четыре такие подмены
    # уезжали в «символа нет в модуле».
    cpp_name = cpp_name.strip()
    while cpp_name.startswith("(") and cpp_name.endswith(")"):
        cpp_name = cpp_name[1:-1].strip()
    cpp_name = _plain(cpp_name)
    found = _find_symbol(symbols, cpp_name)
    # `[clone .constprop.0]` и `[clone .part.0]` -- тела, которые GCC отрезал
    # для наших же вызывающих: подмену игры несёт всегда основной символ, а
    # клон достижим только изнутри модуля. Их 366, имя у них то же, и выбор
    # `symbols[0]` доставался тому, кто раньше лёг в словарь. Так
    # `MeasureRun_586130` сверялся своим `.constprop.0` -- телом, у которого
    # аргументы свёрнуты в константы и ветвей поэтому меньше.
    # Тот же клон, отрезанный без пометки `[clone .`: у fastcall-имени суффикс
    # ложится ЗА украшение (`…(unsigned char const*, void*, int)@12.part.0`), и
    # фильтр по пометке его не видел. Такой символ так же недостижим из игры --
    # подмену несёт основное тело, -- и `Prime_8283ff` числился именем,
    # разрешающимся в два тела.
    plain = [s for s in found
             if "[clone ." not in s and not _CLONE_TAIL.search(s)]
    return plain if plain else found


def find_all_symbols(symbols: dict[str, set[int]], cpp_name: str) -> list[str]:
    """То же имя, но вместе с клонами, которые GCC отрезал от тела.

    `find_symbol` клоны отбрасывает нарочно: подмену игры несёт основной
    символ, а клон из игры недостижим. Но `make calls` спрашивает, кого тело
    зовёт **по дороге**, и у частично вынесенного тела дорога идёт через
    `.part`: сам символ тогда состоит из пролога и перехода в клон, а все
    настоящие вызовы лежат там.
    """
    cpp_name = cpp_name.strip()
    while cpp_name.startswith("(") and cpp_name.endswith(")"):
        cpp_name = cpp_name[1:-1].strip()
    return _find_symbol(symbols, _plain(cpp_name))


def _find_symbol(symbols: dict[str, set[int]], cpp_name: str) -> list[str]:
    if "<" in cpp_name:
        base = cpp_name[:cpp_name.index("<")]
        want = _split_args(
            cpp_name[cpp_name.index("<") + 1:cpp_name.rindex(">")])
        found = []
        for symbol in symbols:
            head = symbol.find(base + "<")
            if head < 0:
                continue
            args = _template_args(symbol, head + len(base))
            if args is None or len(args) != len(want):
                continue
            if all(_same_arg(a, w) for a, w in zip(args, want)):
                found.append(symbol)
        return found
    return [s for s in symbols if (cpp_name + "(") in s]


def _split_args(text: str) -> list[str]:
    """Разбить список шаблонных аргументов по запятым верхнего уровня."""
    out: list[str] = []
    depth = 0
    start = 0
    for i, ch in enumerate(text):
        if ch in "<(":
            depth += 1
        elif ch in ">)":
            depth -= 1
        elif ch == "," and depth == 0:
            out.append(text[start:i])
            start = i + 1
    out.append(text[start:])
    return [a.strip() for a in out]


def _template_args(symbol: str, open_at: int) -> list[str] | None:
    """Аргументы шаблона из демангленного имени, начиная с `<` на open_at."""
    depth = 0
    for i in range(open_at, len(symbol)):
        if symbol[i] in "<(":
            depth += 1
        elif symbol[i] in ">)":
            depth -= 1
            if depth == 0:
                return _split_args(symbol[open_at + 1:i])
    return None

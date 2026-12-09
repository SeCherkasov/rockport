"""Отказ на нулевом аргументе: сторожит оригинал, сторожим ли мы.

Двадцать пятая проверка, заведённая 8 сентября 2026 после краха 7 сентября.

Оригинал часто открывается не работой, а отказом: `test esi,esi; je <эпилог>`,
и при нулевом аргументе не делает ничего. В дизассемблере эта пара выглядит
обвязкой — её легко счесть прологом и не перенести, — а в C++ её надо написать
рукой. Расходится при этом **только достижимость**, и потому не видит потери
ни одна из двадцати четырёх предыдущих проверок: операнд `ret` сходится
(`abi`), адреса сходятся (`consts`), регистры сходятся (`regs`, `livein`),
ответ сходится (`retval`, `width`), границы записи сходятся (`bounds`), а
`polarity` сравнивает выражение при том условии, до которого исполнение уже
дошло.

Поводом был крах в `PublishField_515c00` (`0x00515C00`). Оригинал сторожит на
`0x00515C05`; наше тело разыменовывало поле сразу. Вызывающий `0x007A93E0` —
экран имени машины — берёт поле как `mov ecx,[esi+0x64]` и кладёт не глядя:
у экрана без такого виджета слот пуст по построению, и отказ оригинала стои́т
ровно для этого. Тело простояло без сторожа с 19.72 % и упало только тогда,
когда путь впервые встретился, — это и есть неприятная черта класса: он не
даёт ни просадки, ни искажения, ни следа в логе до самого краха.

Устройство:

* **оригинал спрашивается по голове.** Сторож, стоящий в середине тела, — это
  обычная ветвь, а не отказ, и переносить его в начало нашего тела было бы
  ошибкой. Голова читается до первой записи в память, первого `call` и первой
  ветви, не являющейся самим сторожем;
* **отказом считается путь без побочных действий.** От цели перехода до `ret`
  разрешены только снятие кадра и назначение ответа (`pop`, `leave`,
  `add esp,imm`, `xor eax,eax`, `mov eax,imm`). Запись в память или вызов
  означают, что ветвь делает работу, и это не отказ, а ветвление;
* **наша сторона берётся из собранного модуля**, как у `polarity` и `width`:
  сверяется то, что исполняется, а не то, что написано. Вопрос к ней идёт по
  **потоку управления**: есть ли путь от входа до разыменования аргумента, на
  котором его ни разу не сравнили с нулём. Линейного прохода тут мало — GCC
  волен положить отказ ниже работы по адресу, оставив его выше по потоку;
* **обе стороны приводятся к одному аргументу.** Оригинал говорит про слот
  кадра или про `ecx`; у нас это тот же слот с поправкой на свой пролог. Без
  приведения thiscall с `this` в `ecx` и cdecl со слотом дали бы разные ответы
  об одном теле.

Чего проверка не видит:

* **сторож в вызывающем.** Оригинал волен отказывать не в теле, а у каждого
  места вызова; такой отказ мы теряем так же незаметно, но здесь он невидим;
* **сторож не на ноль.** `cmp eax,0xffffffff` и проверки диапазона к этому
  классу не сводятся: у них нет общей формы, и отказ от них неотличим от
  обычной ветви;
* **отказ, записанный значением.** Тело, которое при нуле не падает, а
  отвечает нулём, посчитав что-то по дороге, сюда не попадает — это вопрос
  `polarity`, а не этой проверки.
"""

from __future__ import annotations

import re
from pathlib import Path

# База операнда памяти: `DWORD PTR [esi+0x1c]`, `BYTE PTR [eax]`. Шкала
# исключена намеренно: `[eax*4+0x894a80]` — это индекс в таблицу, а не чтение
# по указателю, и аргумент там число. Обе первые находки проверки были такими.
_MEM = re.compile(r"\[([a-z]{3})(?:\+|\]|\+0x)")
_SCALED = re.compile(r"\[[a-z]{3}\*[1248]")
_SLOT = re.compile(r"\[(esp|ebp)([+-])0x([0-9a-f]+)\]")
_WORD = re.compile(r"^(?:[A-Z]+ PTR )?\[")

# Инструкции, которым позволено стоять на пути отказа: снять кадр и назначить
# ответ. Всё прочее -- работа, а значит это ветвь, а не отказ.
_QUIET = ("pop", "leave", "ret", "nop", "jmp")

_ZERO_TEST = ("test", "cmp", "or", "and")

# Имена `ecx` во всех ширинах: запись в любую из них губит `this`.
_ECX = ("ecx", "cx", "cl", "ch")


def _regs_of(ops: str) -> list[str]:
    return _MEM.findall(ops)


def _is_write(mnem: str, ops: str) -> bool:
    """Запись в память: приёмник -- операнд памяти."""
    if mnem in ("push", "pop", "lea", "nop", "cmp", "test"):
        return False
    first = ops.split(",")[0].strip()
    return bool(_WORD.match(first))


def _slot(ops: str, delta: int, framed: bool) -> int | None:
    """Слот входящего кадра -> номер аргумента, или None.

    `delta` -- сколько байт стека занято прологом к этому месту. У кадра на
    `ebp` смещение отсчитывается от него самого: аргумент нулевой лежит по
    `[ebp+8]`, потому что ниже адрес возврата и сохранённый `ebp`.
    """
    m = _SLOT.search(ops)
    if m is None:
        return None
    base, sign, value = m.group(1), m.group(2), int(m.group(3), 16)
    if sign == "-":
        return None
    if base == "ebp":
        if not framed or value < 8:
            return None
        return (value - 8) // 4
    off = value - delta - 4
    return off // 4 if off >= 0 and off % 4 == 0 else None


def _step_frame(mnem: str, ops: str, delta: int, framed: bool):
    """Проследить пролог: сколько занято стека и стои́т ли кадр на `ebp`."""
    if mnem == "push":
        return delta + 4, framed
    if mnem == "pop":
        return delta - 4, framed
    if mnem == "sub" and ops.startswith("esp,0x"):
        return delta + int(ops.split("0x")[1], 16), framed
    if mnem == "add" and ops.startswith("esp,0x"):
        return delta - int(ops.split("0x")[1], 16), framed
    if mnem == "mov" and ops == "ebp,esp":
        return delta, True
    return delta, framed


def _zero_tested(mnem: str, ops: str) -> str | None:
    """Регистр, сравниваемый с нулём этой инструкцией."""
    if mnem not in _ZERO_TEST or "," not in ops:
        return None
    left, right = (x.strip() for x in ops.split(",", 1))
    if _WORD.match(left) or _WORD.match(right):
        return None
    if mnem in ("test", "and") and left == right:
        return left
    if mnem == "or" and left == right:
        return left
    if mnem == "cmp" and right == "0x0":
        return left
    return None


def _takes_this(ins: list) -> bool:
    """Приходит ли объект в `ecx`, то есть thiscall ли это тело.

    Отвечает то же, что `make livein`: читается ли `ecx` до первой записи в
    него. Нужно это ради **нумерации аргументов**. У thiscall нулевой аргумент
    -- сам объект, а `[esp+0x4]` -- первый; у cdecl `[esp+0x4]` и есть нулевой.
    Без этой поправки `0x00404330` числился потерявшим отказ: оригинал сторожит
    там стековый байт (`test dl,dl` при `dl` из `[esp+0x4]`), а `_slot` называл
    этот слот нулевым аргументом, и проверка спрашивала нашу подмену про
    `this` -- то есть сравнивала два разных аргумента.

    `push ecx` за чтение не считается: у MSVC это ещё и способ занять четыре
    байта на стеке. Вызов обрывает вопрос -- вызванный волен занять `ecx` под
    своё, и всё, что читается после него, объектом уже не является.
    """
    for _va, mnem, ops in ins:
        if mnem == "push":
            continue
        parts = [x.strip() for x in ops.split(",")] if ops else []
        # `lea ecx,[ecx+0x0]` -- это выравнивающий `nop` MSVC, а не чтение.
        # Без этой поправки `0x005B1780` объявлялся thiscall своим паддингом
        # (`lea esp,[esp+0x0]; lea ecx,[ecx+0x0]` между головой и циклом), и
        # стековый сторож получал номер на единицу больше настоящего.
        if mnem == "lea" and len(parts) == 2 and parts[1] in (
                f"[{parts[0]}+0x0]", f"[{parts[0]}]"):
            continue
        if "ecx" in _MEM.findall(ops):
            return True
        if len(parts) == 2:
            dst, src = parts
            # `xor ecx,ecx` и `sub ecx,ecx` -- зануление, а не чтение.
            # Ограничивать это надо самим `ecx`: зануление любого другого
            # регистра о нём не говорит ничего, а обрыв на нём терял `ecx`,
            # прочитанный ниже (`0x007AEB90` открывается `xor eax,eax`).
            if mnem in ("xor", "sub") and dst == src:
                if dst in _ECX:
                    return False
                continue
            if src in _ECX:
                return True
            if mnem in ("test", "cmp") and dst in _ECX:
                return True
            if dst in _ECX:
                if mnem in ("mov", "movzx", "movsx", "lea"):
                    return False
                return True
        elif len(parts) == 1 and parts[0] in _ECX:
            if mnem == "pop":
                return False
            return True
        if mnem == "call":
            return False
    return False


def _refusal(ins: list, index: dict[int, int], start: int) -> bool:
    """Ведёт ли путь от `start` к `ret`, не сделав ничего."""
    at = index.get(start)
    if at is None:
        return False
    for _ in range(24):
        if at >= len(ins):
            return False
        _va, mnem, ops = ins[at]
        if mnem == "ret":
            return True
        if mnem == "jmp":
            try:
                target = int(ops, 16)
            except ValueError:
                return False
            at = index.get(target, len(ins))
            continue
        if mnem in ("xor", "sub") and ops in ("eax,eax", "al,al"):
            at += 1
            continue
        if mnem == "mov" and ops.startswith(("eax,0x", "al,0x")):
            # Ноль -- это `return nullptr`/`return false`, то есть отказ.
            # Любое другое число -- ответ по существу, и ветка тогда не отказ,
            # а случай. Без этого различия `CameraModeName_468510` и
            # `DriverTypeName_739e20` читались сторожем указателя, тогда как
            # ноль у них -- обычная ветка `switch` по номеру режима, а
            # «отказ» -- `mov eax,0x894ab4`, адрес имени этого режима. Обе
            # были первыми находками проверки, и обе ложными.
            if int(ops.split("0x")[1], 16) != 0:
                return False
            at += 1
            continue
        if mnem not in _QUIET:
            return False
        at += 1
    return False


def _dereferences(ins: list, arg: int) -> bool:
    """Разыменовывает ли тело этот аргумент хоть где-нибудь.

    Без этого вопроса `test eax,eax; jne` читается сторожем указателя и там,
    где это сравнение **значения**: `CameraModeName_468510` и
    `DriverTypeName_739e20` выбирают строку по номеру режима, ноль у них —
    обычная ветка `switch`, а «отказ» — `mov eax,0x894ab4; ret`. Обе были
    первыми находками проверки, и обе ложными. Указатель от числа отличает
    ровно одно: по указателю читают.
    """
    holds: set[str] = {"ecx"} if arg == 0 else set()
    delta = 0
    framed = False
    for _va, mnem, ops in ins:
        if holds and mnem != "lea" and not _SCALED.search(ops):
            if any(r in holds for r in _MEM.findall(ops)):
                return True
        if mnem == "mov" and "," in ops:
            dst, src = (x.strip() for x in ops.split(",", 1))
            if not _WORD.match(dst):
                if _WORD.match(src):
                    holds = (holds | {dst}) if _slot(src, delta, framed) == arg \
                        else (holds - {dst})
                elif src in holds:
                    holds = holds | {dst}
                else:
                    holds = holds - {dst}
        elif mnem in ("xor", "lea", "and", "or", "add", "sub", "movzx",
                      "movsx", "imul", "shl", "shr", "sar", "inc", "dec",
                      "pop", "call"):
            if mnem == "call":
                holds = holds - {"eax", "ecx", "edx"}
            else:
                dst = ops.split(",")[0].strip()
                if not _WORD.match(dst):
                    holds = holds - {dst}
        delta, framed = _step_frame(mnem, ops, delta, framed)
    return False


def theirs(ins: list) -> int | None:
    """Номер аргумента, который оригинал сторожит на ноль в своей голове.

    None -- сторожа нет, либо он не про аргумент, либо ветвь делает работу.
    """
    if not ins:
        return None
    index = {va: i for i, (va, _m, _o) in enumerate(ins)}
    holds: dict[str, int] = {}
    # thiscall: `this` приходит в `ecx` и до первой записи туда им и остаётся.
    live_ecx = True
    # Сдвиг стековых слотов: у thiscall нулевой аргумент лежит в `ecx`.
    shift = 1 if _takes_this(ins) else 0
    delta = 0
    framed = False

    for i, (_va, mnem, ops) in enumerate(ins[:12]):
        guard = _zero_tested(mnem, ops)
        if guard is not None and i + 1 < len(ins):
            nxt_va, nxt_mnem, nxt_ops = ins[i + 1]
            if nxt_mnem in ("je", "jz", "jne", "jnz"):
                if guard == "ecx" and live_ecx and "ecx" not in holds:
                    if not shift:
                        return None
                    arg = 0
                elif guard in holds:
                    arg = holds[guard]
                else:
                    return None
                try:
                    target = int(nxt_ops, 16)
                except ValueError:
                    return None
                fall = ins[i + 2][0] if i + 2 < len(ins) else None
                if nxt_mnem in ("je", "jz"):
                    return arg if _refusal(ins, index, target) else None
                if fall is None:
                    return None
                return arg if _refusal(ins, index, fall) else None
            return None

        if _is_write(mnem, ops) or mnem == "call":
            return None
        if mnem.startswith("j") and mnem != "jmp":
            return None

        if mnem == "mov" and "," in ops:
            dst, src = (x.strip() for x in ops.split(",", 1))
            if not _WORD.match(dst):
                arg = _slot(src, delta, framed) if _WORD.match(src) else None
                if arg is not None:
                    holds[dst] = arg + shift
                else:
                    holds.pop(dst, None)
                if dst == "ecx":
                    live_ecx = False
        elif mnem in ("xor", "lea", "and", "or", "add", "sub", "movzx",
                      "movsx", "imul", "shl", "shr", "sar", "inc", "dec"):
            dst = ops.split(",")[0].strip()
            if not _WORD.match(dst):
                holds.pop(dst, None)
                if dst == "ecx":
                    live_ecx = False
        delta, framed = _step_frame(mnem, ops, delta, framed)
    return None


def ours(ins: list, arg: int) -> str:
    """Как наше тело обходится с этим аргументом.

    `"guarded"` -- всякий путь до разыменования сравнивает его с нулём;
    `"bare"` -- есть путь, на котором не сравнивает;
    `"untouched"` -- тело его не разыменовывает вовсе;
    `"unparsed"` -- разобрать не удалось.
    """
    if not ins:
        return "unparsed"
    index = {va: i for i, (va, _m, _o) in enumerate(ins)}
    # Нумерация та же, что у оригинала: у thiscall нулевой аргумент в `ecx`,
    # а стековые сдвинуты на единицу.
    shift = 1 if _takes_this(ins) else 0
    seed = frozenset(["ecx"]) if (arg == 0 and shift) else frozenset()

    # Состояние пути: (позиция, набор регистров с аргументом, сторож пройден).
    stack = [(0, seed, False, 0, False)]
    seen: set[tuple[int, frozenset, bool]] = set()
    touched = False
    steps = 0

    while stack:
        at, holds, tested, delta, framed = stack.pop()
        while True:
            steps += 1
            if steps > 4000:
                return "unparsed"
            if at >= len(ins):
                break
            key = (at, holds, tested)
            if key in seen:
                break
            seen.add(key)
            _va, mnem, ops = ins[at]

            if holds and not tested and mnem != "lea" \
                    and not _SCALED.search(ops):
                for reg in _regs_of(ops):
                    if reg in holds:
                        return "bare"

            if holds:
                touched = touched or any(r in holds for r in _regs_of(ops))

            guard = _zero_tested(mnem, ops)
            if guard is not None and guard in holds:
                tested = True

            if mnem == "ret":
                break
            if mnem.startswith("j"):
                try:
                    target = int(ops, 16)
                except ValueError:
                    break
                to = index.get(target)
                if to is None:
                    break
                if mnem == "jmp":
                    at = to
                    continue
                stack.append((to, holds, tested, delta, framed))
                at += 1
                continue

            if mnem == "call":
                # Аргумент, ушедший в вызов, дальше нас не касается: за то,
                # что делает вызванный, отвечает его собственная подмена.
                holds = holds - {"eax", "ecx", "edx"}
                at += 1
                continue

            if mnem == "mov" and "," in ops:
                dst, src = (x.strip() for x in ops.split(",", 1))
                if not _WORD.match(dst):
                    if _WORD.match(src):
                        got = _slot(src, delta, framed)
                        holds = (holds | {dst}) if got is not None \
                            and got + shift == arg else (holds - {dst})
                    elif src in holds:
                        holds = holds | {dst}
                    else:
                        holds = holds - {dst}
            elif mnem in ("xor", "lea", "and", "or", "add", "sub", "movzx",
                          "movsx", "imul", "shl", "shr", "sar", "inc", "dec",
                          "pop"):
                dst = ops.split(",")[0].strip()
                if not _WORD.match(dst):
                    holds = holds - {dst}

            delta, framed = _step_frame(mnem, ops, delta, framed)
            at += 1

    return "untouched" if not touched else "guarded"


def load_baseline(path: Path) -> set[int]:
    """Разобранный остаток: по одному адресу на строку.

    Заведён пустым намеренно. Отказ на нулевом аргументе безобидным не бывает:
    он либо перенесён, либо потерян, и строка здесь вместо переноса вернёт тот
    же крах, что стоил заведения проверки.
    """
    if not path.exists():
        return set()
    out: set[int] = set()
    for line in path.read_text().splitlines():
        line = line.split("#", 1)[0].strip()
        if line:
            out.add(int(line.split()[0], 16))
    return out

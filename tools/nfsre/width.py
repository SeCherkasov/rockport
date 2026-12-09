"""Ширина ответа: сколько бит оригинал оставляет в `st(0)`, и сколько мы.

Двадцать третья проверка, заведённая 6 сентября 2026. Правило, которое она
задаёт вопросом, записано в docs/CHECKS.md с 4 сентября и до сих пор проверялось
глазами: **ширина ответа — часть соглашения, и типом её не назначить**.

Функция, чей оригинал кончается на `fdivp`, `fadd`, `fmul` и сразу `ret`,
оставляет в `st(0)` значение во всю ширину сопроцессора: округлять его нечем.
Объявив подмену `float`, мы просим GCC поставить перед возвратом
`fstp DWORD PTR [esp]; fld DWORD PTR [esp]`, и вызывающий получает число,
которого оригинал не производил. Разница — младшие биты, поэтому молчат все
двадцать две механические проверки разом: операнд `ret` сходится, адреса
сходятся, регистры сходятся, число аргументов сходится. Стенд `make diff`
это видит, но только у тех тел, для которых разбор написан, и только если
ответ снимается во всю ширину регистра (`CompareWide`).

Вопрос задаётся одинаково обеим сторонам, ровно как в `make bounds`: хвост
тела читается назад от `ret`, и первая инструкция, которая кладёт в `st(0)`
новое значение, отвечает про ширину.

* арифметика (`fadd`, `fmul`, `fdiv`, `fsqrt`, `fabs`, `fchs`, `fsin`, …) —
  ответ **широкий**: значение посчитано на регистровом стеке и в память не
  выгружалось;
* `fld DWORD PTR [память]` — ответ **узкий**: ровно четыре байта, сколько бы
  их ни считали до того;
* `fild` — широкий: целое, не помещающееся в мантиссу float, округлилось бы;
* `fstp st(N)`, `fxch`, `fstp DWORD PTR [память]` вершину не порождают, а
  переставляют или выгружают наружу; разбор идёт сквозь них дальше. Это не
  вольность: MSVC чистит регистровый стек именно так — `fsqrt; fstp st(3);
  fstp st(0); fstp st(0); ret` у `Length3` (`0x00402240`) оставляет в `st(0)`
  результат `fsqrt`, и перекладывания ширины не меняют.

Наша сторона читается из **собранного модуля**, а не из исходника: сверяется
то, что исполняется. Пара `fstp DWORD PTR X; fld DWORD PTR X` перед `ret` —
и есть то самое сужение, которое GCC ставит под объявленный `float`; по этой
паре наша сторона и объявляется узкой.

Лечится объявлением `long double`: по соглашению ответ лежит в `st(0)` при
обоих типах, так что двоичного различия правка не вносит — она лишь снимает
округление. Но она **расползается к вызывающим**: у нашего же кода, который
зовёт такую функцию по имени, значение станет широким там, где раньше было
узким. Поэтому у каждой находки печатается число вызовов по имени в дереве:
ноль значит, что правка локальна.

Обратная сторона — оригинал сужает, а мы нет — тоже расхождение и печатается
рядом.
"""

from __future__ import annotations

import re
import subprocess
from pathlib import Path

from .cppsrc import strip_comments
from .disasm import disassemble

_SYMBOL = re.compile(r"^[0-9a-f]+ <(.+)>:$")
_LINE = re.compile(r"^\s*([0-9a-f]+):\s+(\S+)\s*(.*)$")
_REPLACE = re.compile(
    r"NFS_BIND_CODE\s*\(\s*(0x[0-9a-fA-F]+)\s*,\s*(.*?)\s*\)\s*;", re.S)

# Инструкции, которые кладут в st(0) посчитанное значение.
_ARITH = (
    "fadd", "faddp", "fiadd",
    "fsub", "fsubp", "fsubr", "fsubrp", "fisub", "fisubr",
    "fmul", "fmulp", "fimul",
    "fdiv", "fdivp", "fdivr", "fdivrp", "fidiv", "fidivr",
    "fsqrt", "fprem", "fprem1", "frndint", "fscale",
    "fsin", "fcos", "fsincos", "fptan", "fpatan", "f2xm1", "fyl2x",
    "fyl2xp1", "fxtract", "fldpi", "fldl2e", "fldl2t", "fldlg2", "fldln2",
)

# Точные единицы: представимы в четырёх байтах без потери, ширины не задают.
EXACT = "точно"

# Прозрачные для ширины. `fchs` и `fabs` правят знак и модуль, мантиссы не
# трогают: узкое значение остаётся узким, широкое — широким. Считать их
# арифметикой стоило первой же ложной находки — `AbsoluteValue` (0x00401d10)
# грузит float из кадра и меняет ему знак, а ответ у неё ровно тот же float.
# `fstp st(N)`, `fxch` и выгрузка наружу вершину переставляют, а не порождают.
_MOVES = ("fchs", "fabs",
          "fstp", "fst", "fxch", "fnstsw", "fnstcw", "fldcw", "fwait",
          "fnclex", "ffree", "fincstp", "fdecstp", "fcomp", "fcompp",
          "fucomp", "fucompp", "fcom", "fucom", "fcomi", "fucomi",
          "fcomip", "fucomip", "fistp", "fist", "fisttp", "fnstenv",
          "fldenv", "fsave", "frstor")

WIDE = "широкий"
NARROW = "узкий"


_DUMP = re.compile(r"^ ([0-9a-f]+) ((?:[0-9a-f]{2} ?){1,16}) ")


def module_bodies(asi: Path) -> dict[str, list[tuple[int, str, str]]]:
    """Имя функции в модуле -> её инструкции как (адрес, мнемоника, операнды).

    Синтаксис Intel и демангленные имена — то же, чем пользуется
    `make polarity`, чтобы сопоставление с `NFS_BIND_CODE` шло по одним
    правилам.
    """
    text = subprocess.run(
        ["i686-w64-mingw32-objdump", "-d", "-C", "-M", "intel",
         "--no-show-raw-insn", str(asi)],
        capture_output=True, text=True, check=True).stdout
    out: dict[str, list[tuple[int, str, str]]] = {}
    cur: str | None = None
    for line in text.splitlines():
        head = _SYMBOL.match(line)
        if head is not None:
            cur = head.group(1)
            out[cur] = []
            continue
        if cur is None:
            continue
        m = _LINE.match(line)
        if m is None:
            if not line.strip():
                cur = None
            continue
        ops = m.group(3).split("#")[0].split("<")[0].strip()
        out[cur].append((int(m.group(1), 16), m.group(2), ops))
    # objdump -C не деманглит fastcall: `@` по краям сбивает его с толку, и
    # подмена с NFS_FASTCALL уезжает в «символа нет в модуле» -- то есть из
    # проверки, молча. Снимается тем же разбором, что у `abi`.
    return _undecorate(out)


_DECORATED = re.compile(r"^@(_Z.+)@\d+$")


def _undecorate(bodies: dict) -> dict:
    decorated = {name: m.group(1) for name in bodies
                 if (m := _DECORATED.match(name)) is not None}
    if not decorated:
        return bodies
    plain = subprocess.run(
        ["c++filt"], input="\n".join(decorated.values()),
        capture_output=True, text=True, check=True).stdout.splitlines()
    for name, readable in zip(decorated, plain):
        bodies[readable] = bodies.pop(name)
    return bodies


def module_reader(asi: Path):
    """Чтение слова из данных собранного модуля по адресу.

    Нужно ровно затем же, зачем оригиналу дан `binary.u32`: единицу, которую
    MSVC берёт из памяти, GCC тоже берёт из памяти, когда та лежит в игре
    (`Constant(0x008F8308)` -- это `flds 0x8f8308`). Без чтения обеих сторон
    поблажка `_exact_cell` работала бы только на одной, и `Phase_73c980`
    выглядела бы расхождением там, где обе стороны читают одну и ту же ячейку.

    Адреса модуля берутся из его собственных секций данных; адрес игры этим
    чтением не разрешается и уходит выше, к образу.
    """
    text = subprocess.run(
        ["i686-w64-mingw32-objdump", "-s", "-j", ".rdata", "-j", ".data",
         str(asi)], capture_output=True, text=True).stdout
    words: dict[int, int] = {}
    for line in text.splitlines():
        m = _DUMP.match(line)
        if m is None:
            continue
        base = int(m.group(1), 16)
        raw = m.group(2).replace(" ", "")
        for step in range(len(raw) // 8):
            piece = raw[step * 8:step * 8 + 8]
            words[base + step * 4] = int(
                piece[6:8] + piece[4:6] + piece[2:4] + piece[0:2], 16)
    return words.get


def replacements(paths: list[Path]) -> dict[int, str]:
    """Адрес -> полное имя нашей подмены."""
    out: dict[int, str] = {}
    for path in paths:
        text = strip_comments(path.read_text(errors="ignore"))
        for m in _REPLACE.finditer(text):
            out[int(m.group(1), 16)] = m.group(2).strip()
    return out


UNKNOWN = "неизвестно"

# Широк на одних выходах и узок на других: снимать сужение можно только
# поштучно, по выходам.
MIXED = "широкий не везде"

# Мнемоники, кладущие в вершину посчитанное значение во всю ширину.
_MAKES_WIDE = (
    "fadd", "fsub", "fsubr", "fmul", "fdiv", "fdivr",
    "fiadd", "fisub", "fisubr", "fimul", "fidiv", "fidivr",
    "fsqrt", "fprem", "fprem1", "frndint", "fscale",
    "fsin", "fcos", "f2xm1", "fxtract",
)

# Те же, что снимают операнд после счёта: приёмник — st(1), если не сказано
# иначе.
_WIDE_POP = ("faddp", "fsubp", "fsubrp", "fmulp", "fdivp", "fdivrp",
             "fyl2x", "fyl2xp1", "fpatan")

_CONST_WIDE = ("fldpi", "fldl2e", "fldl2t", "fldlg2", "fldln2")

_ST = re.compile(r"st\(([0-7])\)")
_HEX = re.compile(r"^(?:0x)?([0-9a-f]+)$")


class _Bail(Exception):
    """Разобрать этот путь не удалось: ответ по нему неизвестен."""


def _slot(ops: str, default: int = 0) -> int:
    m = _ST.search(ops)
    return int(m.group(1)) if m is not None else default


def _memory(ops: str) -> bool:
    return "PTR" in ops or "[" in ops


# Только настоящий абсолютный адрес: `ds:0x89096C` или `[0x89096C]`.
# Регистр внутри скобок -- это кадр или поле объекта, и `[ecx+0x1c3c]`
# абсолютным адресом 0x1c3c не является.
_ABSOLUTE = re.compile(
    r"^(?:[A-Z]+ PTR )?(?:ds:0x([0-9a-f]+)|\[0x([0-9a-f]+)\])$")

# Единицы, которые x87 умеет положить сам: `fldz` даёт +0.0, `fld1` даёт 1.0.
# `-0.0` сюда не входит намеренно -- отрицательный ноль от нашего `fldz`
# отличается битом знака, и это настоящее расхождение, а не запись константы.
_EXACT_SINGLE = (0x00000000, 0x3f800000)
_EXACT_DOUBLE = (0x0000000000000000, 0x3ff0000000000000)


_REG_IMM = re.compile(r"^(e[a-z]{2}),0x([0-9a-f]+)$")
_BASE_ONLY = re.compile(r"^([A-Z]+ PTR )\[(e[a-z]{2})\]$")
_REG = re.compile(r"^e[a-z]{2}$")

# Мнемоники, которые первый операнд только читают.
_READ_ONLY = ("cmp", "test", "push", "ret", "nop", "lea?never")


def _regs_after(regs: tuple[tuple[str, int], ...], mnem: str,
                ops: str) -> tuple[tuple[str, int], ...]:
    """Адреса, лежащие в целых регистрах, после одной инструкции.

    Нужно из-за `OpaqueAt`: наш код прячет адрес игры за пустым `asm`, чтобы
    GCC не свернул чтение константы, и в модуле стои́т `mov eax,0x890968;
    fld DWORD PTR [eax]` там, где оригинал пишет `fld DWORD PTR ds:0x890968`.
    Без разрешения регистра поблажка `_exact_cell` до нашей стороны не
    достаёт вовсе, и всякое тело, отвечающее такой константой на одном пути и
    арифметикой на другом, выглядит расхождением.

    Правило одностороннее: неизвестный регистр даёт `узкий`, то есть прежний
    ответ. Ошибиться можно только в сторону молчания.
    """
    if mnem.startswith(("f", "j")) or mnem in _READ_ONLY:
        return regs
    d = dict(regs)
    if mnem == "call":
        for name in ("eax", "ecx", "edx"):
            d.pop(name, None)
        return tuple(sorted(d.items()))
    if mnem in ("mul", "imul", "div", "idiv", "cdq", "cwd"):
        d.pop("eax", None)
        d.pop("edx", None)
        if mnem not in ("cdq", "cwd"):
            return tuple(sorted(d.items()))
    if mnem == "mov":
        m = _REG_IMM.match(ops)
        if m is not None and int(m.group(2), 16) >= 0x400000:
            d[m.group(1)] = int(m.group(2), 16)
            return tuple(sorted(d.items()))
    first = ops.split(",")[0].strip()
    if _REG.match(first):
        d.pop(first, None)
    if mnem == "xchg":
        second = ops.split(",")[-1].strip()
        if _REG.match(second):
            d.pop(second, None)
    return tuple(sorted(d.items()))


def _resolve(ops: str, regs: tuple[tuple[str, int], ...]) -> str:
    """`DWORD PTR [eax]` -> `DWORD PTR ds:0xАДРЕС`, когда адрес известен."""
    m = _BASE_ONLY.match(ops.strip())
    if m is None:
        return ops
    for name, value in regs:
        if name == m.group(2):
            return f"{m.group(1)}ds:0x{value:x}"
    return ops


def _exact_cell(ops: str, reader) -> bool:
    """Загрузка из ячейки, в которой лежит ровно 0.0 или 1.0.

    MSVC такую единицу всегда берёт из памяти (`fld DWORD PTR ds:0x89096C`),
    а GCC кладёт её сам -- `fld1` и `fldz`. Разбор считал первое узким, второе
    точным, и всякая функция, у которой одна ветвь отвечает константой, а
    другая арифметикой, выглядела расхождением «оригинал широкий не везде, мы
    широкий». Значение при этом одно и то же с точностью до бита, поэтому
    ячейка с ним читается так же, как читается `fld1`.

    Прочие константы этой поблажки не получают: их обе стороны берут из
    памяти, и обе стороны читаются узкими.
    """
    if reader is None:
        return False
    m = _ABSOLUTE.match(ops.strip())
    if m is None:
        return False
    address = int(m.group(1) or m.group(2), 16)
    if address < 0x1000:
        return False
    low = reader(address)
    if low is None:
        return False
    if "QWORD" in ops:
        high = reader(address + 4)
        if high is None:
            return False
        return ((high << 32) | low) in _EXACT_DOUBLE
    return low in _EXACT_SINGLE


def _push(stack: tuple[str, ...], value: str) -> tuple[str, ...]:
    if len(stack) >= 8:
        raise _Bail
    return (value,) + stack


def _pop(stack: tuple[str, ...]) -> tuple[str, ...]:
    if not stack:
        raise _Bail
    return stack[1:]


def _set(stack: tuple[str, ...], index: int, value: str) -> tuple[str, ...]:
    if index >= len(stack):
        raise _Bail
    return stack[:index] + (value,) + stack[index + 1:]


def _step(stack: tuple[str, ...], mnem: str, ops: str,
          reader=None) -> tuple[str, ...]:
    """Регистровый стек сопроцессора после одной инструкции.

    Хранится не значение, а его ширина: `узкий` у всего, что пришло из
    четырёх- или восьмибайтовой ячейки, `широкий` у всего посчитанного,
    `точно` у представимых без потери единиц и `неизвестно` у ответа чужого
    вызова.

    Вызов опустошает стек по построению: соглашение x87 требует, чтобы к
    `call` на нём не оставалось живых значений, а вернуть вызванный волен
    ровно одно. Поэтому после `call` стек — ровно одно неизвестное значение;
    если вызванный не вернул ничего, следующая же загрузка ляжет поверх, и
    ответ читается верно.
    """
    if mnem == "call":
        return (UNKNOWN,)
    if not mnem.startswith("f"):
        return stack

    if mnem in ("fld1", "fldz"):
        return _push(stack, EXACT)
    if mnem in _CONST_WIDE:
        return _push(stack, WIDE)
    if mnem.startswith(("fild", "fbld")):
        return _push(stack, WIDE)
    if mnem.startswith("fld") and mnem not in ("fldcw", "fldenv"):
        if _memory(ops):
            if "TBYTE" in ops:
                return _push(stack, WIDE)
            return _push(stack, EXACT if _exact_cell(ops, reader) else NARROW)
        index = _slot(ops)
        if index >= len(stack):
            raise _Bail
        return _push(stack, stack[index])

    if mnem in ("fstp", "fst"):
        if _memory(ops):
            return _pop(stack) if mnem == "fstp" else stack
        if not stack:
            raise _Bail
        moved = _set(stack, _slot(ops), stack[0])
        return _pop(moved) if mnem == "fstp" else moved
    if mnem.startswith(("fistp", "fbstp", "fisttp")):
        return _pop(stack)
    if mnem.startswith(("fist", "fbst")):
        return stack

    if mnem == "fxch":
        index = _slot(ops, 1)
        if index >= len(stack) or not stack:
            raise _Bail
        out = list(stack)
        out[0], out[index] = out[index], out[0]
        return tuple(out)

    if mnem in ("fchs", "fabs", "fnstsw", "fnstcw", "fldcw", "fwait",
                "fnclex", "ftst", "fcom", "fucom", "fcomi", "fucomi",
                "fnop", "ffree"):
        return stack
    if mnem in ("fcomp", "fucomp", "fcomip", "fucomip"):
        return _pop(stack)
    if mnem in ("fcompp", "fucompp"):
        return _pop(_pop(stack))
    if mnem in ("finit", "fninit"):
        return ()

    if mnem == "fsincos":
        if not stack:
            raise _Bail
        return _push(_set(stack, 0, WIDE), WIDE)
    if mnem == "fptan":
        if not stack:
            raise _Bail
        return _push(_set(stack, 0, WIDE), EXACT)

    if mnem in _WIDE_POP:
        index = _slot(ops, 1)
        if len(stack) < 2:
            raise _Bail
        return _pop(_set(stack, index, WIDE))
    if mnem in _MAKES_WIDE:
        if not stack:
            raise _Bail
        if _memory(ops) or "," not in ops:
            return _set(stack, 0, WIDE)
        target, _, _ = ops.partition(",")
        index = _slot(target)
        return _set(stack, index if "st(" in target else 0, WIDE)

    # Всё, чего разбор не знает, — повод замолчать, а не догадываться.
    raise _Bail


def _target(ops: str) -> int | None:
    head = ops.split(",")[0].strip().split()[0] if ops.strip() else ""
    m = _HEX.match(head.lower())
    return int(m.group(1), 16) if m is not None else None


# Точная константа, прочитанная не из образа, а из ячейки своего кадра, куда
# тело положило её раньше. MSVC так и отвечает нулём: `fld ds:0x890968;
# fst [esp+0x4]` в голове и `fld [esp+0x8]` после `push esi` у выхода
# (`Progress_47b030`, 0x0047B12A), тогда как GCC берёт тот же ноль прямо из
# `.rdata`. Без кадра первое читалось узким, второе точным, и тело выглядело
# расхождением «оригинал широкий не везде, мы широкий» при равных битах.
EXACT_FRAME = "точно из кадра"

# Кадр: сдвиг esp от входа (None -- неизвестен) и ячейки с точным значением.
_FRAME0: tuple = (0, ())
_ESP_SLOT = re.compile(r"(?:[A-Z]+ PTR )?\[esp(?:\+(0x[0-9a-f]+|\d+))?\]$")
_ESP_IMM = re.compile(r"^esp,(0x[0-9a-f]+|\d+)$")
_ESP_LEA = re.compile(r"^esp,\[esp([+-])(0x[0-9a-f]+|\d+)\]$")


def _esp_cell(frame: tuple, operand: str) -> int | None:
    """Ячейка кадра `[esp+N]` как смещение от входа, если сдвиг известен."""
    if frame[0] is None:
        return None
    m = _ESP_SLOT.match(operand.strip())
    if m is None:
        return None
    return frame[0] + (int(m.group(1), 0) if m.group(1) else 0)


def _frame_load(frame: tuple, mnem: str, ops: str) -> str | None:
    """Ярлык загрузки из ячейки кадра, где лежит точное значение."""
    if not mnem.startswith("fld") or "DWORD" not in ops and "QWORD" not in ops:
        return None
    cell = _esp_cell(frame, ops)
    if cell is None:
        return None
    return EXACT_FRAME if (cell, ops.split()[0]) in frame[1] else None


def _frame_after(frame: tuple, stack: tuple, mnem: str, ops: str) -> tuple:
    """Кадр после одной инструкции.

    Вызов сдвига не меняет -- это допущение, и проверяется оно у `ret`:
    stdcall-вызванный, снявший свои слова, оставляет сдвиг ненулевым, и ярлык
    кадра читается тогда узким, то есть прежним ответом. Всё, чего разбор
    не знает про esp, делает кадр неизвестным.
    """
    delta, cells = frame
    first = ops.split(",")[0].strip()
    if mnem in ("fst", "fstp") and ("DWORD" in ops or "QWORD" in ops):
        cell = _esp_cell(frame, ops)
        if cell is None:
            return frame
        size = ops.split()[0]
        kept = tuple(c for c in cells if c[0] != cell)
        if stack and stack[0] in (EXACT, EXACT_FRAME):
            kept = tuple(sorted(kept + ((cell, size),)))
        return (delta, kept)
    if delta is None:
        return frame
    if mnem == "call" and not cells:
        # Точного в кадре нет, но сдвиг терять нельзя: ячейку положат после
        # вызова. `Oversteer_68d540` зовёт два слота раньше, чем кладёт
        # `mov DWORD PTR [esp+0x8],0x0` (0x0068D55E), и без сдвига её `fld`
        # на выходе 0x0068D5D7 читался узким. Пути, которые допущение о
        # вызове уводит вниз на каждом витке цикла, режет предел состояний
        # в `_verdict`: там ответ даётся без кадра, прежним способом.
        return frame
    if delta < -0x800:
        return (None, ())
    if mnem == "push":
        delta -= 4
        return (delta, tuple(c for c in cells if c[0] != delta))
    if mnem == "pop":
        return (delta + 4, cells) if first != "esp" else (None, ())
    if mnem in ("sub", "add") and first == "esp":
        m = _ESP_IMM.match(ops.replace(" ", ""))
        if m is None:
            return (None, ())
        step = int(m.group(1), 0)
        return (delta - step if mnem == "sub" else delta + step, cells)
    if mnem == "lea" and first == "esp":
        m = _ESP_LEA.match(ops.replace(" ", ""))
        if m is None:
            return (None, ())
        step = int(m.group(2), 0)
        return (delta + step if m.group(1) == "+" else delta - step, cells)
    if first == "esp" and mnem not in _READ_ONLY:
        return (None, ())
    if mnem.startswith(("fist", "fbst", "fisttp", "fnst", "fst")):
        # Целое, слово состояния или десять байт поверх ячейки: точного
        # значения там больше нет.
        cell = _esp_cell(frame, ops)
        if cell is not None:
            return (delta, tuple(c for c in cells if c[0] != cell))
        return (delta, ()) if "[esp" in ops else frame
    if mnem.startswith(("f", "j", "call")) or mnem in _READ_ONLY:
        return frame
    cell = _esp_cell(frame, first)
    if cell is not None:
        kept = tuple(c for c in cells if c[0] != cell)
        # Целое слово, чьи биты -- ровно 0.0 или 1.0, тот же точный ноль,
        # что и `fst` над `fldz`: `Progress_47b3a0` (0x0047B3AC) кладёт
        # `mov DWORD PTR [esp+0x4],0x0` и на пути отказа читает его `fld`.
        source = ops.split(",", 1)[1].strip() if "," in ops else ""
        if (mnem == "mov" and first.startswith("DWORD PTR")
                and re.fullmatch(r"0x[0-9a-f]+|\d+", source)
                and int(source, 0) in _EXACT_SINGLE):
            kept = tuple(sorted(kept + ((cell, "DWORD"),)))
        return (delta, kept)
    if "[esp" in first:
        # Запись в кадр по индексу: какую ячейку она задела, не известно.
        return (delta, ())
    return frame


def verdict(stream: list[tuple[int, str, str]],
            switches: dict[int, list[int]] | None = None,
            reader=None) -> str | None:
    """Ширина ответа; кадр ведётся, пока путей от него не слишком много.

    Кадр только уточняет ответ, поэтому там, где с ним перебор путей
    упирается в предел, ответ даётся без него -- прежним способом. Охват
    проверки от кадра меньше стать не может.
    """
    answer = _verdict(stream, switches, reader, True)
    if answer is _OVERFLOW:
        answer = _verdict(stream, switches, reader, False)
    return None if answer is _OVERFLOW else answer


_OVERFLOW = object()


def _verdict(stream: list[tuple[int, str, str]],
             switches: dict[int, list[int]] | None,
             reader, frames: bool):
    """Ширина ответа тела: широк ли он хоть на одном пути до `ret`.

    Читать поток назад от `ret` нельзя, и это стоило третьего ложного
    прогона. `LargestOverhang2D` (0x0045faf0) выбирает наибольшую из четырёх
    разностей, и победившая либо остаётся на регистровом стеке во всю ширину,
    либо перечитывается из кадра узкой: у самого `ret` стои́т узкая ветвь, а
    широкая обходит её условным переходом. Поэтому путей здесь столько,
    сколько их в теле, и ответом считается ширина **любого** из них.
    """
    index = {va: i for i, (va, _, _) in enumerate(stream)}
    if not stream:
        return None
    seen: set[tuple] = set()
    work = [(0, (), (), _FRAME0 if frames else (None, ()))]
    answers: set[str] = set()
    while work:
        if len(seen) > 20000:
            return _OVERFLOW
        position, stack, regs, frame = work.pop()
        key = (position, stack, regs, frame)
        if key in seen:
            continue
        seen.add(key)
        if position >= len(stream):
            continue
        _, mnem, ops = stream[position]
        if mnem.startswith("ret"):
            answer = stack[0] if stack else ""
            if answer == EXACT_FRAME:
                # Сдвиг у вызовов принят нулевым; у `ret` он обязан вернуться
                # в ноль, иначе допущение было неверным и ячейка — не та.
                answer = EXACT if frame[0] == 0 else NARROW
            answers.add(answer)
            continue
        if mnem.startswith("j"):
            table = (switches or {}).get(stream[position][0])
            if table is not None:
                for place in table:
                    if place in index:
                        work.append((index[place], stack, regs, frame))
                continue
            place = _target(ops)
            if place is None or place not in index:
                # Хвостовой переход наружу: ответ там чужой.
                answers.add(UNKNOWN)
                if mnem == "jmp":
                    continue
            else:
                work.append((index[place], stack, regs, frame))
            if mnem == "jmp":
                continue
            work.append((position + 1, stack, regs, frame))
            continue
        if mnem in ("hlt", "ud2", "int3"):
            continue
        if mnem.startswith("fcmov"):
            # `fcmovCC st,st(i)` -- ветвь, которую GCC свернул в пересылку.
            # MSVC её не пишет вовсе, поэтому гасила она только нашу сторону,
            # и гасила молча: неизвестная мнемоника роняла разбор всего тела
            # в `_Bail`, то есть в «нечего сказать». Так пропала
            # `FrameBudget_65c770` (0x0065c770) -- наш ответ был узким там,
            # где оригинал кончает `fadd DWORD PTR [esp+0x4]; ret`, а трое из
            # семнадцати её вызывающих вычитают из ответа не округляя.
            #
            # Обе возможности достижимы, и ширина у них разная, поэтому путь
            # раздваивается, а не гасится: перебор путей это умеет.
            other = _slot(ops.split(",")[-1])
            if not stack or other >= len(stack):
                return None
            work.append((position + 1, stack, regs, frame))
            work.append((position + 1, (stack[other],) + tuple(stack[1:]), regs,
                         frame))
            continue
        try:
            loaded = _frame_load(frame, mnem, ops)
            after = _frame_after(frame, stack, mnem, ops)
            stack = _step(stack, mnem, _resolve(ops, regs), reader)
        except _Bail:
            return None
        if loaded is not None:
            stack = (loaded,) + stack[1:]
        work.append((position + 1, stack, _regs_after(regs, mnem, ops),
                     after))
    if UNKNOWN in answers:
        return None
    if WIDE in answers:
        # Широк хоть один выход. Смешанное тело -- то, где широки не все, --
        # правится не снятием сужения у возврата: у каждого выхода своя
        # ширина, и снять его надо ровно там, где оригинал не округляет.
        return WIDE if NARROW not in answers else MIXED
    if NARROW in answers:
        return NARROW
    return None


def ours(stream: list[tuple[int, str, str]], reader=None) -> str | None:
    """Ширина ответа нашей подмены, по её собранному телу.

    Отдельного признака сужения здесь нет и не нужно: пара
    `fstp DWORD PTR X; fld DWORD PTR X`, которую GCC ставит под объявленный
    `float`, читается той же моделью — выгрузка снимает широкое значение,
    загрузка кладёт узкое.
    """
    return verdict(stream, None, reader)


_SWITCH = re.compile(r"DWORD PTR \[e[a-z]{2}\*4\+0x([0-9a-f]+)\]")


def _switches(binary, stream: list[tuple[int, str, str]],
              address: int, end: int) -> dict[int, list[int]]:
    """Таблицы переходов `switch`, прочитанные из образа.

    Форма у MSVC одна: `cmp eax,N; ja default; jmp DWORD PTR [eax*4+таблица]`.
    Без разбора такой переход — это «ответ неизвестен» на всё тело, и
    `ResponseTerm_417ee0` (0x00417ee0) уходила в молчание вся: шесть её
    ветвей кончаются `fmul`, седьмая — загрузкой из `.rdata`. Слова таблицы
    берутся, пока они остаются внутри тела.
    """
    out: dict[int, list[int]] = {}
    for va, mnem, ops in stream:
        if not mnem.startswith("jmp"):
            continue
        m = _SWITCH.search(ops)
        if m is None:
            continue
        base = int(m.group(1), 16)
        places: list[int] = []
        for step in range(256):
            word = binary.u32(base + step * 4)
            if word is None or not (address <= word < end):
                break
            places.append(word)
        if places:
            out[va] = places
    return out


def theirs(binary, address: int, end: int) -> str | None:
    """Ширина ответа оригинала."""
    try:
        stream = [(i.va, i.mnem, i.ops or "")
                  for i in disassemble(binary, address, end)]
    except Exception:
        return None
    return verdict(stream, _switches(binary, stream, address, end),
                   binary.u32)


def count_calls(texts: list[str], name: str) -> int:
    """Сколько раз наше дерево зовёт эту функцию по короткому имени.

    Правка `float` -> `long double` расползается к вызывающим: у них значение
    станет широким там, где было узким. Ноль здесь значит, что правка
    ограничена одним телом. Тексты приходят уже без комментариев и читаются
    один раз на весь прогон.
    """
    short = name.split("<")[0].rsplit("::", 1)[-1]
    if not short:
        return 0
    pattern = re.compile(r"(?<![\w:])" + re.escape(short) + r"\s*\(")
    count = sum(len(pattern.findall(text)) for text in texts)
    # Вызов по имени, `Named<Fn>(&::nfs::ns::Имя)(…)`: подпись `Fn` у места
    # вызова обязана совпасть с типом тела, и правка ответа тела доходит до
    # него ошибкой сборки, а не молча. Считается наравне с прямым вызовом.
    named = re.compile(r"\bNamed\s*<[^<>]*>\s*\(\s*&\s*(?:::)?(?:\w+::)*"
                       + re.escape(short) + r"\s*(?:<[^()]*>\s*)?\)")
    count += sum(len(named.findall(text)) for text in texts)
    # Собственное определение в счёт не идёт.
    return max(0, count - 1)


def load_baseline(path: Path) -> set[int]:
    """Разобранный остаток: по одному адресу на строку."""
    if not path.exists():
        return set()
    out: set[int] = set()
    for line in path.read_text().splitlines():
        line = line.split("#", 1)[0].strip()
        if line:
            out.add(int(line.split()[0], 16))
    return out

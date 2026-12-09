"""Полярность ветвей: тот же ответ у оригинала и у нашей подмены?

Все прежние проверки смотрят на границу. `abi` -- сколько байт снимает `ret`,
`regs` и `livein` -- какие регистры живут через вызов, `consts` -- те же ли
адреса, `decls` -- то же ли соглашение у объявления и у тела. Ни одна из них
не заходит внутрь: перевёрнутый тернарник, спутанное поле, не тот знак --
всё это для них выглядит безупречно, потому что снаружи функция та же самая.

Здесь обе стороны сводятся к одному выражению от входных регистров и памяти
и сравниваются как текст. Переставленные ветви дают то же выражение с
переставленными ветвями -- это видно сразу и без запуска игры.

Что сверяется: значение в eax, вершина стека сопроцессора и каждая запись в
память вне собственного кадра. Вызов -- непрозрачное значение от своего
адреса и первого аргумента на стеке; что считает вызванная функция, разбор
не знает и знать не должен, он сверяет порядок и полярность ветвей.

Чего проверка НЕ видит, и об этом надо помнить:

  * несравнимость вещественных. MSVC ветвился по `fnstsw`, GCC берёт
    `fucomi`, и на NaN они расходятся всегда; исход «несравнимы» из ответов
    выброшен намеренно, иначе настоящая инверсия утонет в этом шуме;
  * аргументы вызова, кроме первого на стеке. Сколько их на самом деле,
    без разбора вызванной функции не узнать: выше по стеку вперемешку лежат
    аргументы, сохранённые регистры и локальные слоты;
  * функции, которых разбор не осилил. Их число печатается, и это долг, а
    не примечание: зелёная проверка при N>0 значит «в разобранной части
    чисто».
"""

from __future__ import annotations

import re
import struct
import subprocess
from pathlib import Path

from . import abi as abimod
from . import exprnorm, symeval
from .cppsrc import strip_comments
from . import regs
from .disasm import GAME_HIGH, GAME_LOW, disassemble
from .symeval import Unsupported, answer_slots, show

_SYMBOL = re.compile(r"^[0-9a-f]+ <(.+)>:$")
_LINE = re.compile(r"^\s*([0-9a-f]+):\s+(\S+)\s*(.*)$")
_NAMED = re.compile(r"<(.+?)(?:\+0x[0-9a-f]+)?>\s*$")
_HEXTARGET = re.compile(r"(?:0x)?([0-9a-f]+)$")

# Тернарник с числом хотя бы в одной ветви. Всё, что похоже на выбор из двух
# значений, но записано `if`ом, сюда не попадает -- и это ограничение отбора,
# а не разбора: тому всё равно, чем ветвление записано в исходнике.
_TERNARY = re.compile(r"\?[^?:;]*?[-+]?(?:0x[0-9a-fA-F]+|\d)")
# Второй отбор, заведённый после чёрной земли 31 августа. Тернарник с
# числом ловит только одну запись ветвления из двух. Measure_729060 держала
# перевёрнутое сравнение в обычном `if` с двумя `return`, и ни в одной из её
# ветвей не было числа вовсе -- ответ там выражение от полей объекта. Под
# --all она попадалась, под обычным прогоном нет, и нашлась бисектом за
# тринадцать шагов. Разбору всё равно, чем ветвление записано в исходнике.
_IF = re.compile(r"\bif\s*\(")
_RETURN_VALUE = re.compile(r"\breturn\s+[^;]")
_REPLACE = re.compile(
    r"NFS_BIND_CODE\s*\(\s*(0x[0-9a-fA-F]+)\s*,\s*(.*?)\s*\)\s*;", re.S)
_NAME = re.compile(r"([A-Za-z_]\w*)\s*\(")


def module_bodies(asi: Path) -> dict[str, list]:
    """Имя функции в модуле -> её инструкции в синтаксисе Intel."""
    text = subprocess.run(
        ["i686-w64-mingw32-objdump", "-d", "-C", "-M", "intel",
         "--no-show-raw-insn", str(asi)],
        capture_output=True, text=True, check=True).stdout
    out: dict[str, list] = {}
    cur = None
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
        mnem = m.group(2)
        raw = m.group(3).split("#")[0].strip()
        ops = raw.split("<")[0].strip()
        # objdump печатает цель перехода голым шестнадцатеричным числом
        if mnem.startswith("j") and re.fullmatch(r"[0-9a-f]+", ops):
            ops = "0x" + ops
        # Адрес внутри модуля ничего не значит: свести наш вызов с вызовом
        # оригинала можно только по имени, которое objdump печатает рядом.
        if mnem == "call":
            # Прямой вызов в копии exe (make view): цель переведена на адрес
            # оригинала, и objdump подписывает её резервом
            # (`call 7c5df0 <nfs_reserve_start+0x3c4df0>`). Имени с резервом
            # в callmap нет, а операнд -- и есть адрес оригинала: сводится
            # числом, тем же способом, что вызов оригинала. Вызов в наше
            # тело стоит адресом модуля, выше окна, и сводится по имени.
            window = _HEXTARGET.match(ops)
            if window is not None \
                    and GAME_LOW <= int(window.group(1), 16) < GAME_HIGH:
                ops = "0x" + window.group(1)
            else:
                name = _NAMED.search(raw)
                ops = "sym:" + name.group(1) if name else ops
        out[cur].append((int(m.group(1), 16), mnem, ops))
    return out


def trim(insns: list) -> list:
    """Отрезать хвост после последнего `ret` или `jmp`.

    Хвостовой переход -- такой же конец функции, как `ret`, и отрезать надо
    по нему тоже: за ним у GCC лежит паддинг, а условный переход в этот
    паддинг разбор объявит переходом наружу и потеряет всю функцию.
    """
    last = 0
    for k, (_, mnem, _) in enumerate(insns):
        if mnem in ("ret", "jmp"):
            last = k
    return insns[:last + 1]


def rodata_reader(binary):
    """Читатель вещественных констант из неизменяемых секций образа."""
    def read(va, size):
        for s in binary.sections:
            if s.writable or not (s.va <= va < s.va + s.vsize):
                continue
            raw = binary.read(va, size)
            if raw is None or len(raw) != size:
                return None
            return struct.unpack("<f" if size == 4 else "<d", raw)[0]
        return None
    return read


_HEAD_SKIP = ("namespace", "struct", "class", "#", "extern", "union", "enum")


def _bodies(lines: list[str]) -> list[tuple[int, int]]:
    """Границы определений верхнего уровня, по балансу скобок.

    Открывающая скобка ищется не в первой строке, а в первых нескольких:
    подпись, не влезшая в строку, всё равно остаётся определением. Пока это
    читалось только по строке, кончающейся на `{`, всякая функция с переносом
    в списке параметров выпадала из отбора молча -- так Measure_729060 не
    попадала даже под --all, а её перевёрнутая ветвь стоила тринадцати шагов
    бисекта 31 августа. Строка с `;` до открывающей скобки -- объявление,
    а не тело, и в ответ не идёт.
    """
    out, i = [], 0
    while i < len(lines):
        line = lines[i]
        if (line and not line[0].isspace() and "(" in line
                and not line.lstrip().startswith(_HEAD_SKIP)):
            head = i
            while head < len(lines) and head - i < 8:
                text = lines[head].rstrip()
                if ";" in text.split("{")[0]:
                    head = -1
                    break
                if text.endswith("{"):
                    break
                head += 1
            else:
                head = -1
            if head < 0 or head >= len(lines):
                i += 1
                continue
            depth, j = 0, i
            while j < len(lines):
                depth += lines[j].count("{") - lines[j].count("}")
                if depth == 0 and j >= head:
                    break
                j += 1
            out.append((i, j))
            i = j + 1
        else:
            i += 1
    return out


def _worth_asking(body: list[str]) -> bool:
    """Стоит ли сверять полярность этого тела при обычном прогоне.

    Два признака, и оба про одно: ответ функции выбирается ветвлением.
    Первый -- тернарник с числом. Второй -- обычный `if` при двух и более
    содержательных `return`; без него из отбора выпадает всё, у чего обе ветви
    считают, а не отдают литерал.
    """
    blob = "\n".join(body)
    if any(_TERNARY.search(line) for line in body):
        return True
    return bool(_IF.search(blob)) and len(_RETURN_VALUE.findall(blob)) >= 2


def candidates(root: Path, everything: bool = False) -> list[dict]:
    """Функции, чью полярность стоит сверить, с адресами их подмен."""
    rows = []
    for path in sorted((root / "src").rglob("*.cpp")):
        text = strip_comments(path.read_text())
        lines = text.split("\n")
        short: dict[str, list] = {}
        for va, name in _REPLACE.findall(text):
            name = " ".join(name.split()).lstrip(":")
            base = name.split("<")[0].split("::")[-1]
            short.setdefault(base, []).append((int(va, 16), name))
        for a, b in _bodies(lines):
            body = lines[a:b + 1]
            if not everything and not _worth_asking(body):
                continue
            cands = _NAME.findall(lines[a])
            fname = cands[-1] if cands else "?"
            addrs = short.get(fname, [])
            if not addrs:
                continue
            rows.append({"file": str(path.relative_to(root)), "line": a + 1,
                         "name": fname, "addrs": addrs})
    return rows



def _as_wide(state: dict, width):
    """Сузить ответ в eax до ширины, которую обещает тип подмены."""
    if not width or "eax" not in state:
        return state
    state = dict(state)
    state["eax"] = (("byte", state["eax"], "al") if width == 1
                    else ("word", state["eax"]))
    return state


def slots(state: dict) -> dict:
    """Ответ в виде «слот -> канонический текст».

    eax у функции, которая вершину сопроцессора вернула, -- мусор: там
    осталось слово состояния. Это область `retval`, а не этой проверки.
    """
    out = {}
    for key, value in state.items():
        out[key] = exprnorm.canonical(value)
    if "st0" in out:
        out.pop("eax", None)
    return out


def frontier(path: Path) -> int | None:
    """Рубеж: сколько тел с расхождением записано как уже разобранный долг.

    Устроен так же, как у `make calls`, и по той же причине. Долг здесь
    законен: из 563 расхождений на 11 сентября 2026 крупные классы разобраны
    целиком и настоящих находок в них нет, а в остатке различных форм почти
    столько же, сколько пар — рычага, снимающего класс разом, там не осталось.
    Красная на таком остатке проверка красна всегда, то есть нечитаема, и
    прирост в ней неотличим от долга.

    Сторожит она поэтому **прирост**: тело, которое считалось сошедшимся и
    разошлось, — это перевёрнутая ветвь или дыра разбора, то есть ровно то,
    ради чего проверка заведена. Разбирать прирост можно тем же пересечением,
    что и у `calls`: полный список расхождений против адресов новых подмен
    круга. Совпало — старого не задето ни одного.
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


def load_baseline(path: Path) -> dict[int, str]:
    """Адрес -> почему расхождение по нему разобрано и признано мнимым."""
    out: dict[int, str] = {}
    if not path.is_file():
        return out
    for line in path.read_text().splitlines():
        line = line.split("#")[0].strip()
        if not line or line.startswith("рубеж"):
            continue
        head, _, why = line.partition(" ")
        out[int(head, 16)] = why.strip()
    return out


def _why(ex) -> str:
    """Причина отказа: у RecursionError своего текста нет."""
    return "выражение слишком глубоко" if isinstance(ex, RecursionError) else str(ex)


_NARROW_HEAD = re.compile(
    r"^\s*(?:static\s+)?(?:bool|unsigned char|signed char|char|"
    r"unsigned short|short)\s+(?:NFS_\w+\s+)?(?:\w+::)*(\w+)\s*\(",
    re.M)


def narrow_returns(root: Path) -> dict[str, int]:
    """Имя подмены -> ширина её ответа в байтах, если она меньше четырёх.

    У функции, возвращающей `bool`, ответ занимает `al`, а старшие биты eax
    -- то, что осталось от вычисления. MSVC оставлял там сдвинутое слово
    целиком, GCC собирал чистый ноль-или-один, и одиннадцать `ReadFlag`
    расходились именно на этом мусоре. Сравнивать надо ровно столько, сколько
    обещает тип.
    """
    out: dict[str, int] = {}
    for path in sorted(root.glob("src/**/*.cpp")):
        text = strip_comments(path.read_text(encoding="utf-8", errors="replace"))
        for line in text.splitlines():
            hit = _NARROW_HEAD.match(line)
            if hit is None:
                continue
            wide = "short" in line.split("(")[0]
            out[hit.group(1)] = 2 if wide else 1
    return out


_CALL_IN_ANSWER = re.compile(r"вызов0x([0-9a-f]+)")


def _answers_eax(returns_eax, cache, va: int) -> bool:
    """Задаёт ли функция по этому адресу значение для своих вызывающих."""
    if va not in cache:
        cache[va] = returns_eax(va)
    return cache[va]


def _eax_is_undefined(text: str, returns_eax, cache) -> bool:
    """Отдаёт ли оригинал наружу значение вызова, который eax не задаёт.

    `Rotate_456960` в общем случае просто зовёт `0x453690` и возвращает то,
    что осталось в eax, — а `0x453690` перед своим `ret` eax не пишет вовсе.
    Ответа у такой функции нет: в eax лежит остаток её внутренностей.
    Сравнивать его с нашим значит требовать совпадения с мусором, и
    шестнадцать `Rotate_*` расходились именно так. Условие -- то же второе
    условие, что и у `make retval`: спрашивать надо не только вызывающего,
    но и сам оригинал.
    """
    for hit in _CALL_IN_ANSWER.finditer(text):
        if not _answers_eax(returns_eax, cache, int(hit.group(1), 16)):
            return True
    return False


def compare(binary, ends, mods, rows, callmap, progress=None,
            returns_eax=None, narrow=None, voids=None):
    """Сверка. Возвращает (сошлось, расхождения, неразобранное).

    `progress` — куда сообщать о ходе. Режим `--all` идёт часами и до этого
    не печатал ни строки до самого конца: шесть часов прогона выглядели
    неотличимо от зацикливания, и единственным способом узнать, жив ли он,
    был счётчик процессорного времени. Проверка, за которой нельзя следить,
    не запускается вовсе — а значит, и не проверяет.
    """
    symeval.set_rodata(rodata_reader(binary))
    symeval.set_callmap(callmap)
    keys = {name: set() for name in mods}
    same, diff, skip = [], [], []
    eaxcache: dict[int, bool] = {}
    narrow = narrow or {}
    voids = voids or {}
    undefined = 0
    total = sum(len(r["addrs"]) for r in rows)
    seen = 0
    for r in rows:
        for va, full in r["addrs"]:
            seen += 1
            if progress is not None and seen % 100 == 0:
                progress(seen, total, len(same), len(diff), len(skip))
            end = ends.get(va)
            if end is None:
                skip.append((va, full, r, "нет тела в базе"))
                continue
            orig = [(i.va, i.mnem, i.ops or "")
                    for i in disassemble(binary, va, end)]
            names = abimod.find_symbol(keys, full)
            if len(names) != 1:
                skip.append((va, full, r, f"в модуле имён: {len(names)}"))
                continue
            # RecursionError здесь — не сбой инструмента, а тот же ответ
            # «не осилил»: `copy.deepcopy` уходит в рекурсию на разросшемся
            # дереве выражения. После починки отбора тел 31 августа в набор
            # вошли тела, на которых это случается, и проверка перестала
            # доходить до конца вовсе — падала, не напечатав ни строки.
            width = narrow.get(full.split("::")[-1].split("<")[0])
            try:
                a = slots(_as_wide(answer_slots(orig), width))
            except (Unsupported, RecursionError) as ex:
                skip.append((va, full, r, f"оригинал: {_why(ex)}"))
                continue
            try:
                c = slots(_as_wide(answer_slots(trim(mods[names[0]])), width))
            except (Unsupported, RecursionError) as ex:
                skip.append((va, full, r, f"наша: {_why(ex)}"))
                continue
            for side in (a, c):
                if "eax" in side and ("fsw" in side["eax"]
                                      or side["eax"] == "V:eax"):
                    a.pop("eax", None)
                    c.pop("eax", None)
            short = full.split("::")[-1].split("<")[0]
            kinds = (voids.get(full) or voids.get(short) or set())
            if kinds == {"void"}:
                # Наша подмена ничего не возвращает: сравнивать её eax не с
                # чем. Что оригинал при этом отдаёт наружу, а мы теряем, --
                # вопрос `make retval`, и он задаётся там, у вызывающих.
                a.pop("eax", None)
                c.pop("eax", None)
            if "eax" in a and returns_eax is not None \
                    and _eax_is_undefined(a["eax"], returns_eax, eaxcache):
                a.pop("eax", None)
                c.pop("eax", None)
                undefined += 1
            (same if a == c else diff).append((va, full, r, a, c))
    return same, diff, skip, undefined

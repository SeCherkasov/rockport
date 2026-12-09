"""Имена из Brawltendo/Most-Wanted-Vehicles-Decomp — чужой декомпиляции
ТОГО ЖЕ бинарника.

Она устроена иначе, чем `dbalatoni13/nfsmw`: там чужая архитектура и общее
только дерево исходников, здесь наш собственный PC-релиз, собранный тем же
MSVC 7.1, и адреса совпадают. Казалось бы, мост должен быть тривиален — а он
почти не работает: строковый мост `refnames` даёт ровно одно совпадение на
весь проект, потому что литералов в физическом коде девяносто пять штук, и
`EPlayerShift` среди них единственный, чей владелец однозначен с обеих сторон.

Зато физический код полон ЧИСЕЛ, и они дают три признака.

Первый — массив вещественных литералов. `GripVsSpeed[10]` лежит в `.rdata`
байт в байт, и найти его — значит получить доказанный адрес глобали. Десять
значений подряд подделать нечем.

Второй — блок глобальных переменных. MSVC кладёт инициализированные глобали
единицы трансляции подряд и в порядке объявления, поэтому пять подряд
объявленных `float` дают отпечаток: `EBrakeYawControlMin, ...OnSpeed,
...OffSpeed, EBrake180Yaw, EBrake180Speed` = 0.5, 1.0, 20.0, 0.3, 80.0 нашлись
ровно в одном месте на всю игру.

Третий — набор констант тела, взвешенный по редкости значения. Он слабее
двух первых и сам по себе ничего не доказывает: 0.0 и 1.0 есть у половины
игры, а инлайн переносит константы в вызывающего (так `ComputeMaxSlip`
предложилась на своего же вызывающего). Поэтому вес печатается, а решает
совпадение с первыми двумя признаками и операнд `ret`.

Ни один ответ отсюда не идёт в data/symbols.txt сам. Чужая декомпиляция —
такое же восстановление по байтам, с такими же промахами: её заголовок
объявляет `ComputeLateralGripScale` нестатическим членом, и это оказалось
правдой только после того, как у вызывающего нашлось `mov ecx,esi` перед
`call`. Проверка по нашему дизассемблеру обязательна, и то, чем проверено
каждое принятое имя, записано в примечании строки symbols.txt.

Путь к клону — в NFSMW_VEHREF.
"""

from __future__ import annotations

import collections
import math
import os
import re
import struct
from pathlib import Path

from . import refnames

_ENV = "NFSMW_VEHREF"
_SUFFIXES = (".cpp", ".c", ".h", ".hpp")

# STLport лежит внутри их дерева как чужая библиотека: её константы не имеют
# отношения ни к одной функции этой игры.
_SKIP = ("STLport", "/Libs/STL/")

_ARRAY = re.compile(r"^\s*(?:static\s+)?(?:float|Performance)\s+([A-Za-z_]\w*)"
                    r"\s*\[[^\]]*\]\s*=\s*\{([^}]*)\}")
_SCALAR = re.compile(r"^\s*(?:static\s+)?float\s+([A-Za-z_]\w*)\s*=\s*"
                     r"(-?[\d.]+(?:[eE][-+]?\d+)?)f?\s*;")
_TABLE = re.compile(r"^\s*(?:static\s+)?Table\s+([A-Za-z_]\w*)\s*\(([^)]*)\)\s*;")
_NUM = re.compile(r"-?\d+\.?\d*(?:[eE][-+]?\d+)?")
_NUMF = re.compile(r"(?<![\w.])(-?\d+\.\d*(?:[eE][-+]?\d+)?"
                   r"|-?\d*\.\d+(?:[eE][-+]?\d+)?|-?\d+\.?[eE][-+]?\d+)f?")
_DEF = re.compile(r"^\s*(?:[A-Za-z_][\w:<>,\*&\s]*?\s)?"
                  r"([A-Za-z_]\w*(?:::[A-Za-z_~]\w*)?)\s*\([^;]*\)\s*(?:const\s*)?$")
_ENUM = re.compile(r"\s*enum\s+(?:class\s+)?([A-Za-z_]\w*)")

# Минимальная длина отпечатка. Три подряд идущих значения уже редки, два —
# нет: пара {0.0, 1.0} встречается в игре тысячами.
_MIN_RUN = 3

# Объект Table держит указатель на свой массив пятым словом, поэтому сам он
# начинается на шестнадцать байт раньше. Раскладка снята с бинарника и сходится
# с их конструктором: Table(10, 0.f, 1.f, 9.f, GripVsSpeed) лежит как
# {0x0A, 0.0, 1.0, 9.0, адрес}.
_TABLE_HEAD = 16


def root() -> Path:
    where = os.environ.get(_ENV)
    if not where:
        raise SystemExit(
            f"{_ENV} не задан. Это путь к клону чужой декомпиляции того же\n"
            "бинарника:\n"
            "  git clone https://github.com/Brawltendo/Most-Wanted-Vehicles-Decomp\n"
            f"  export {_ENV}=/путь/к/клону"
        )
    path = Path(where)
    if not path.is_dir():
        raise SystemExit(f"{_ENV}={where}: каталога нет")
    return path


def _files(tree: Path):
    for path in sorted(tree.rglob("*")):
        if path.suffix in _SUFFIXES and not any(s in path.as_posix() for s in _SKIP):
            yield path


class Image:
    """speed.exe с переводом адресов в обе стороны."""

    def __init__(self, exe: Path):
        import pefile
        self.data = Path(exe).read_bytes()
        pe = pefile.PE(str(exe), fast_load=True)
        self.base = pe.OPTIONAL_HEADER.ImageBase
        self.limit = self.base + pe.OPTIONAL_HEADER.SizeOfImage
        self.sections = [
            (s.Name.rstrip(b"\0").decode("latin-1"), s.PointerToRawData,
             s.SizeOfRawData, s.VirtualAddress + self.base, s.Misc_VirtualSize)
            for s in pe.sections
        ]

    def to_va(self, off: int) -> int | None:
        for _n, raw, size, va, _vs in self.sections:
            if raw <= off < raw + size:
                return va + (off - raw)
        return None

    def to_off(self, va: int) -> int | None:
        for _n, raw, size, start, vsize in self.sections:
            if start <= va < start + max(size, vsize):
                off = raw + (va - start)
                return off if off < len(self.data) else None
        return None

    def sole(self, blob: bytes) -> int | None:
        """Адрес, если байты встречаются в образе ровно один раз."""
        first = self.data.find(blob)
        if first < 0 or self.data.find(blob, first + 1) >= 0:
            return None
        return self.to_va(first)


def globals_of(tree: Path, image: Image) -> dict[str, int]:
    """Глобали их дерева, чей адрес доказан байтами: массивы, блоки, Table."""
    found: dict[str, int] = {}
    for path in _files(tree):
        run: list[tuple[str, float]] = []
        for line in path.read_text(errors="replace").split("\n") + [""]:
            match = _SCALAR.match(line)
            if match:
                run.append((match.group(1), float(match.group(2))))
                continue
            if len(run) >= _MIN_RUN:
                blob = b"".join(struct.pack("<f", v) for _n, v in run)
                at = image.sole(blob)
                if at is not None:
                    for i, (name, _v) in enumerate(run):
                        found[name] = at + 4 * i
            run = []

            match = _ARRAY.match(line)
            if match:
                values, ok = [], True
                for token in _NUM.findall(match.group(2)):
                    try:
                        values.append(float(token))
                    except ValueError:
                        ok = False
                if ok and len(values) >= _MIN_RUN:
                    at = image.sole(b"".join(struct.pack("<f", v) for v in values))
                    if at is not None:
                        found[match.group(1)] = at

    # Объекты Table — вторым проходом: их адрес считается от адреса массива,
    # который должен быть уже известен.
    for path in _files(tree):
        for line in path.read_text(errors="replace").split("\n"):
            match = _TABLE.match(line)
            if match is None:
                continue
            args = [a.strip() for a in match.group(2).split(",")]
            array = args[-1] if args else ""
            if array not in found:
                continue
            pattern = struct.pack("<I", found[array])
            i = image.data.find(pattern)
            while i >= 0:
                va = image.to_va(i)
                # Сам массив лежит в .rdata, а объект — в .data, за ним.
                if va is not None and va > found[array]:
                    found[match.group(1)] = va - _TABLE_HEAD
                    break
                i = image.data.find(pattern, i + 1)
    return found


def bodies(tree: Path) -> dict[str, str]:
    """Полное имя функции -> текст её тела."""
    out: dict[str, str] = {}
    for path in tree.rglob("*.cpp"):
        if any(s in path.as_posix() for s in _SKIP):
            continue
        here, depth, opened, buf = None, 0, False, []
        for line in path.read_text(errors="replace").split("\n"):
            if not opened and depth == 0:
                match = _DEF.match(line.rstrip().rstrip("{").rstrip())
                if (match is not None and "(" in line
                        and not line.lstrip().startswith(("//", "*", "#"))):
                    here, buf = match.group(1), []
            if here:
                buf.append(line)
            step = line.count("{") - line.count("}")
            if step > 0:
                opened = True
            depth += step
            # Тело открывается на следующей строке после подписи, поэтому пока
            # `opened` не встал, нулевая глубина ещё ничего не закрывает.
            if opened and depth <= 0:
                if here:
                    out[here] = "\n".join(buf)
                depth, opened, here = 0, False, None
    return out


def signatures(tree: Path) -> tuple[dict[str, str], set[str]]:
    """Список параметров по имени и набор их перечислений.

    Перечисление занимает на стеке слово, но калькулятор из `refnames` знает
    только встроенные типы и без этого объявляет подпись неизмеримой —
    `FindShiftPotential(GearID, float)` пропадала целиком.
    """
    sigs: dict[str, str] = {}
    enums: set[str] = set()
    pattern = re.compile(r"^\s*(?:[A-Za-z_][\w:<>,\*&\s]*?\s)?"
                         r"([A-Za-z_]\w*(?:::[A-Za-z_~]\w*)?)\s*\(([^;]*)\)\s*"
                         r"(?:const\s*)?$")
    for path in _files(tree):
        for line in path.read_text(errors="replace").split("\n"):
            found = _ENUM.match(line)
            if found:
                enums.add(found.group(1))
            head = line.rstrip().rstrip("{").rstrip().rstrip(";")
            match = pattern.match(head)
            if (match is not None and "(" in head
                    and not head.lstrip().startswith(("//", "*", "#"))):
                sigs.setdefault(match.group(1), match.group(2))
    return sigs, enums


def _floats_of(image: Image, va: int, end: int) -> set[float]:
    """Значения, на которые ссылается тело: слово в .rdata или сам float.

    Дизассемблировать две тысячи тел дорого, а нужен только набор значений,
    поэтому берутся сырые байты. Лишнее гасится весом по редкости.
    """
    off = image.to_off(va)
    if off is None:
        return set()
    body = image.data[off:off + (end - va)]
    out: set[float] = set()
    for k in range(len(body) - 3):
        word = struct.unpack_from("<I", body, k)[0]
        if 0x00890000 <= word < 0x008EA000:
            at = image.to_off(word)
            if at is None or at + 4 > len(image.data):
                continue
            value = struct.unpack_from("<f", image.data, at)[0]
        else:
            value = struct.unpack("<f", struct.pack("<I", word))[0]
            if abs(value) <= 1e-4:
                continue
        if math.isfinite(value) and (value == 0.0 or 1e-6 < abs(value) < 1e9):
            out.add(round(value, 6))
    return out


def their_constants(tree: Path) -> dict[str, set[float]]:
    """Вещественные литералы в теле каждой их функции."""
    out: dict[str, set[float]] = {}
    for name, text in bodies(tree).items():
        values: set[float] = set()
        for token in _NUMF.findall(text):
            try:
                value = float(token)
            except ValueError:
                continue
            if math.isfinite(value) and (value == 0.0 or 1e-6 < abs(value) < 1e9):
                values.add(round(value, 6))
        if len(values) >= 2:
            out[name] = values
    return out


def rets(image: Image, va: int, end: int) -> set[int]:
    """Операнды `ret` в теле. Байт 0xC2 внутри другой инструкции даёт мусор,
    поэтому дальше сравнивается вхождение, а не равенство множеств."""
    off = image.to_off(va)
    if off is None:
        return set()
    body = image.data[off:off + (end - va)]
    out: set[int] = set()
    i = 0
    while i < len(body):
        if body[i] == 0xC3:
            out.add(0)
            i += 1
        elif body[i] == 0xC2 and i + 2 < len(body):
            out.add(struct.unpack_from("<H", body, i + 1)[0])
            i += 3
        else:
            i += 1
    return out


def propose(con, exe: Path, lo: int = 0x00600000, hi: int = 0x00760000):
    """Кандидаты: имя их функции против адреса нашей."""
    tree = root()
    image = Image(exe)
    addr_of = globals_of(tree, image)
    theirs = their_constants(tree)
    texts = bodies(tree)
    sigs, enums = signatures(tree)
    refnames._WORD = frozenset(refnames._WORD | enums)

    rows = con.execute(
        "SELECT va, end, name FROM func WHERE va>=? AND va<? ORDER BY va",
        (lo, hi)).fetchall()
    ours: dict[int, tuple[str | None, int, set[float]]] = {}
    for va, end, name in rows:
        if end - va > 8000:
            continue
        values = _floats_of(image, va, end)
        if 2 <= len(values) <= 400:
            ours[va] = (name, end, values)

    freq: collections.Counter = collections.Counter()
    for _n, _e, values in ours.values():
        freq.update(values)
    total = max(len(ours), 1)

    pairs = []
    for their, values in theirs.items():
        for va, (name, end, mine) in ours.items():
            shared = values & mine
            if len(shared) < 2:
                continue
            weight = sum(math.log(total / (1 + freq.get(v, 0))) for v in shared)
            pairs.append((weight, their, va, name, end, sorted(shared)))
    pairs.sort(reverse=True)

    seen_t: set[str] = set()
    seen_o: set[int] = set()
    out = []
    for weight, their, va, name, end, shared in pairs:
        if their in seen_t or va in seen_o:
            continue
        seen_t.add(their)
        seen_o.add(va)

        body = texts.get(their, "")
        wanted = [g for g in addr_of if re.search(rf"\b{g}\b", body)]
        off = image.to_off(va)
        blob = image.data[off:off + (end - va)] if off is not None else b""
        proven = [g for g in wanted
                  if struct.pack("<I", addr_of[g]) in blob]
        missing = [g for g in wanted if g not in proven]

        short = their.split("::")[-1]
        args = sigs.get(their) or sigs.get(short)
        want = refnames.stack_bytes(args) if args is not None else None
        seen_rets = rets(image, va, end)
        # Свободная функция у MSVC — cdecl: аргументы снимает вызывающий, и
        # ждать надо `ret 0`, сколько бы их ни было. Член класса снимает их
        # сам, а `this` идёт в ecx и в сумму не входит. Без этого различия
        # `Engine_SmoothRPM` — шесть аргументов и честный `ret 0` — выглядела
        # расхождением на двадцать четыре байта.
        if want is None:
            verdict = "подпись неизмерима"
        else:
            want = want if "::" in their else 0
            verdict = (f"ret {want}" if want in seen_rets
                       else f"РАСХОЖДЕНИЕ: ждём ret {want}")

        out.append({
            "weight": weight, "their": their, "va": va, "ours": name,
            "shared": shared, "proven": proven, "missing": missing,
            "verdict": verdict,
        })
    return out, len(addr_of), len(theirs)

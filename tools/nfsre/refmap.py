"""Карта PC-бинарника из чужой декомпиляции: имена, границы, единицы трансляции.

В `dbalatoni13/nfsmw` лежит `config/SPEED_EXE_1_3/` — разметка **нашего**
бинарника: `image_base 0x00400000`, `.text` до `0x00890000`, `.data` с
`0x008EA000`. В ней 46 147 границ функций, 11 357 не автоматических имён и 59
единиц трансляции EA с адресными диапазонами.

Откуда у них имена: перенесены отладочными символами других платформ — DWARF
из GameCube ELF (мангля CodeWarrior) и PDB от ProStreet (мангля MSVC). То есть
это **их гипотеза** о соответствии PC-адресам, а не факт для нашего бинарника,
и принимать её на слово нельзя ровно так же, как любое утверждение референса.

Что здесь есть сверх мостов `refnames`/`vehnames`: мангля несёт подпись. Из
неё восстанавливается соглашение о вызовах и число стековых слов, а это
сверяется операндом `ret` оригинала — той же проверкой, что у `refnames`.
Имя, у которого подпись не сошлась, в словарь не идёт.

Путь к карте — в NFSMW_PCMAP; по умолчанию берётся
`$NFSMW_REF/config/SPEED_EXE_1_3`.
"""

from __future__ import annotations

import json
import os
import re
from pathlib import Path

# Автоматические имена IDA: адрес, записанный словами, именем не является.
_AUTO = re.compile(r"^(sub|nullsub|loc|j_sub|unknown_libname|SEH_|__SEH|__real@|__xmm@)")

# --- размеры типов MSVC x86 -------------------------------------------------
# Одиночные коды базовых типов. Значение — размер на стеке; None значит
# «размер есть, но нам неизвестен», и такая подпись объявляется неизмеримой.
_MSVC_BASIC = {
    "X": 0,      # void
    "D": 4, "C": 4, "E": 4,        # char, signed char, unsigned char
    "F": 4, "G": 4,                # short, unsigned short
    "H": 4, "I": 4,                # int, unsigned int
    "J": 4, "K": 4,                # long, unsigned long
    "M": 4,                        # float
    "N": 8,                        # double
    "O": 8,                        # long double (MSVC x86 хранит как double)
}
# Двухбуквенные, начинающиеся с подчёркивания.
_MSVC_UNDER = {"_N": 4, "_J": 8, "_K": 8, "_W": 4, "_D": 4, "_E": 4, "_F": 4, "_G": 4}
# Указатели и ссылки: одно слово независимо от того, на что смотрят.
_MSVC_PTR = set("PQRS")   # указатель с разными cv
_MSVC_REF = set("AB")     # ссылка с разными cv
# Именованные типы по значению: размер знает только объявление.
_MSVC_NAMED = set("TUV")  # union, struct, class
_MSVC_CONVENTION = {"A": "cdecl", "B": "cdecl", "C": "pascal", "E": "thiscall",
                    "G": "stdcall", "I": "fastcall"}
# Вид члена: доступ и статичность. Статический член и свободная функция живут
# по одному правилу — cdecl и `ret 0`, — потому что `this` им не передают.
_MSVC_STATIC = set("CDKLST")
_MSVC_METHOD = set("ABEFIJMNQRUV")


class Unreadable(Exception):
    """Мангля не разобрана. Отказ, а не догадка: охват тут дешевле строгости."""


def _msvc_name(mangled: str) -> tuple[str, str]:
    """Имя и остаток мангли после `@@`.

    `?Name@Scope@@…` -> `Scope::Name`. Специальные имена (`??0` конструктор,
    `??1` деструктор) разбираются только теми, что встречаются у нас.
    """
    special = {"?0": "{ctor}", "?1": "{dtor}", "?_G": "{dtor_vec}",
               "?_E": "{dtor_arr}", "?4": "operator=", "?8": "operator==",
               "?9": "operator!=", "?A": "operator[]", "?E": "operator+",
               "?G": "operator-", "?D": "operator*", "?K": "operator/"}
    body = mangled[1:]
    head = None
    for code, text in special.items():
        if body.startswith(code):
            head, body = text, body[len(code):]
            break
    at = body.find("@@")
    if at < 0:
        raise Unreadable("нет @@")
    parts = [p for p in body[:at].split("@") if p]
    if head is None:
        if not parts:
            raise Unreadable("пустое имя")
        head, parts = parts[0], parts[1:]
    scopes = list(reversed(parts))
    if head == "{ctor}":
        head = scopes[-1] if scopes else "?"
    elif head == "{dtor}":
        head = "~" + (scopes[-1] if scopes else "?")
    elif head in ("{dtor_vec}", "{dtor_arr}"):
        raise Unreadable("служебный деструктор")
    return "::".join(scopes + [head]), body[at + 2:]


def _msvc_qualified(text: str, pos: int) -> tuple[int, list[str]]:
    """Квалифицированное имя MSVC начиная с `pos`; ответ — позиция за ним.

    Компонент — либо `<имя>@`, либо одна цифра: обратная ссылка на ранее
    встреченную область видимости, и она идёт **без** `@`. Список кончается
    одиночным `@`, поэтому искать `@@` нельзя: `UVector3@1@` закрыт одним.
    """
    parts: list[str] = []
    while pos < len(text):
        if text[pos] == "@":
            return pos + 1, parts
        if text[pos].isdigit():
            parts.append(text[pos])
            pos += 1
            continue
        end = text.find("@", pos)
        if end < 0:
            raise Unreadable("имя не закрыто")
        parts.append(text[pos:end])
        pos = end + 1
    raise Unreadable("имя не закрыто")


def _msvc_type(text: str, pos: int, back: list[int]) -> tuple[int, int | None]:
    """Один тип начиная с `pos`. Ответ — новая позиция и размер на стеке.

    Размер None значит «тип понят, но размер неизвестен»: класс по значению
    делает подпись неизмеримой, и пара пропускается, а не отвергается.
    """
    if pos >= len(text):
        raise Unreadable("тип обрезан")
    c = text[pos]
    if c.isdigit():                      # обратная ссылка на прежний аргумент
        i = int(c)
        if i >= len(back):
            raise Unreadable("ссылка на ненайденный аргумент")
        return pos + 1, back[i]
    if c == "_":
        code = text[pos:pos + 2]
        if code not in _MSVC_UNDER:
            raise Unreadable(f"неизвестный тип {code}")
        return pos + 2, _MSVC_UNDER[code]
    if c in _MSVC_BASIC:
        return pos + 1, _MSVC_BASIC[c]
    if c in _MSVC_PTR or c in _MSVC_REF:
        # За указателем и ссылкой идёт то, на что они смотрят; читать его
        # незачем — слово оно занимает одно, — но пройти нужно, иначе
        # следующий аргумент прочтётся с середины.
        nxt, _ = _msvc_pointee(text, pos + 1, back)
        return nxt, 4
    if c == "W":                         # перечисление: W<вид><имя>
        nxt, _ = _msvc_qualified(text, pos + 2)
        return nxt, 4
    if c in _MSVC_NAMED:
        nxt, _ = _msvc_qualified(text, pos + 1)
        return nxt, None                # по значению: размер неизвестен
    if c == "?":                         # ?A… — тип по значению у возврата
        nxt, _ = _msvc_type(text, pos + 2, back)
        return nxt, None
    raise Unreadable(f"неизвестный тип {c!r}")


def _msvc_pointee(text: str, pos: int, back: list[int]) -> tuple[int, None]:
    """Пройти то, на что смотрит указатель или ссылка."""
    if pos >= len(text):
        raise Unreadable("указатель обрезан")
    c = text[pos]
    if c in "6789":                      # указатель на функцию
        raise Unreadable("указатель на функцию")
    if c in "ABCDEFGHIJKLMNOPQRSTUVWXYZ_" or c.isdigit():
        if c in "ABCD" and pos + 1 < len(text):
            # cv-модификатор указателя, за ним сам тип
            nxt, _ = _msvc_type(text, pos + 1, back)
            return nxt, None
        nxt, _ = _msvc_type(text, pos, back)
        return nxt, None
    raise Unreadable("указатель не разобран")


def _msvc(mangled: str) -> tuple[str, str, int | None]:
    """Разобрать мангли MSVC.

    Ответ — читаемое имя, вид (`метод`/`свободная`) и число стековых байт,
    которое ждёт от вызванного соглашение. None значит «неизмеримо».
    """
    name, tail = _msvc_name(mangled)
    if not tail:
        raise Unreadable("нет подписи")
    kind_code, tail = tail[0], tail[1:]
    if kind_code == "Y":
        kind, is_method = "свободная", False
    elif kind_code in _MSVC_STATIC:
        kind, is_method = "статический член", False
    elif kind_code in _MSVC_METHOD:
        kind, is_method = "член", True
    elif kind_code == "3":
        raise Unreadable("это данные, а не функция")
    else:
        raise Unreadable(f"неизвестный вид {kind_code!r}")
    if is_method:
        if not tail:
            raise Unreadable("нет cv")
        tail = tail[1:]                  # cv-модификатор самого метода
    if not tail:
        raise Unreadable("нет соглашения")
    conv = _MSVC_CONVENTION.get(tail[0])
    if conv is None:
        raise Unreadable(f"неизвестное соглашение {tail[0]!r}")
    tail = tail[1:]
    back: list[int] = []
    hidden = 0
    if tail.startswith("@"):
        tail = tail[1:]                  # у конструктора типа возврата нет
    else:
        pos, size = _msvc_type(tail, 0, back)
        if tail.startswith("?"):
            hidden = 4                   # возврат по значению: скрытый приёмник
        tail = tail[pos:]
    total = 0
    while tail and tail[0] != "Z":
        if tail[0] == "@":
            tail = tail[1:]
            break
        pos, size = _msvc_type(tail, 0, back)
        if size is None:
            return name, kind, None
        back.append(size)
        total += size
        tail = tail[pos:]
    if conv == "cdecl":
        want = 0                         # cdecl не снимает ничего
    elif conv in ("thiscall", "stdcall", "pascal"):
        want = total + hidden
    else:
        return name, kind, None          # fastcall: раздача по регистрам
    return name, kind, want


# --- мангля CodeWarrior (GameCube) -----------------------------------------
_CW_BASIC = {"v": 0, "c": 4, "s": 4, "i": 4, "l": 4, "f": 4, "d": 8,
             "b": 4, "w": 4, "x": 8, "e": 0}


def _cw_class(text: str, pos: int) -> tuple[int, str]:
    """Имя класса: `<длина><имя>` либо `Q<число><длина><имя>…` для вложенных."""
    if pos < len(text) and text[pos] == "Q":
        count = int(text[pos + 1])
        pos += 2
        names = []
        for _ in range(count):
            pos, one = _cw_class(text, pos)
            names.append(one)
        return pos, "::".join(names)
    m = re.match(r"(\d+)", text[pos:])
    if not m:
        raise Unreadable("нет длины имени класса")
    n = int(m.group(1))
    start = pos + len(m.group(1))
    if start + n > len(text):
        raise Unreadable("имя класса обрезано")
    return start + n, text[start:start + n]


def _cw_type(text: str, pos: int) -> tuple[int, int | None]:
    if pos >= len(text):
        raise Unreadable("тип обрезан")
    c = text[pos]
    if c in "PR":                        # указатель, ссылка
        nxt, _ = _cw_type(text, pos + 1)
        return nxt, 4
    if c in "CU":                        # const, unsigned — модификаторы
        return _cw_type(text, pos + 1)
    if c == "A":                         # массив A<n>_<тип>
        end = text.find("_", pos)
        if end < 0:
            raise Unreadable("массив не закрыт")
        nxt, _ = _cw_type(text, end + 1)
        return nxt, 4
    if c in _CW_BASIC:
        return pos + 1, _CW_BASIC[c]
    if c.isdigit() or c == "Q":
        nxt, _ = _cw_class(text, pos)
        return nxt, None                 # класс по значению
    raise Unreadable(f"неизвестный тип {c!r}")


def _cw(mangled: str) -> tuple[str, str, int | None]:
    at = mangled.find("__")
    if at <= 0:
        raise Unreadable("нет __")
    head, tail = mangled[:at], mangled[at + 2:]
    if not tail:
        raise Unreadable("нет подписи")
    if head.startswith("_$_"):
        raise Unreadable("служебный деструктор")
    is_method = False
    scope = ""
    if tail[0] == "F":
        tail = tail[1:]
    else:
        if tail[0] == "C":               # const-метод
            tail = tail[1:]
        pos, scope = _cw_class(tail, 0)
        tail, is_method = tail[pos:], True
        if tail.startswith("F"):
            tail = tail[1:]
    name = f"{scope}::{head}" if scope else head
    kind = "член" if is_method else "свободная"
    total, pos = 0, 0
    while pos < len(tail):
        pos, size = _cw_type(tail, pos)
        if size is None:
            return name, kind, None
        total += size
    want = total if is_method else 0     # свободные у EA идут cdecl
    return name, kind, want


def signature(name: str) -> tuple[str, str, int | None]:
    """Читаемое имя, вид и ожидаемый операнд `ret` по манглю.

    Бросает `Unreadable` там, где разбор не уверен: имя без подписи мосту
    бесполезно, а догадка о подписи хуже отсутствия имени.
    """
    if _AUTO.match(name):
        raise Unreadable("автоматическое имя")
    if name.startswith("j_"):
        raise Unreadable("переходник")
    if name.startswith("?"):
        return _msvc(name)
    if "__" in name[1:] and not name.startswith("__"):
        return _cw(name)
    raise Unreadable("подписи в имени нет")


def map_root() -> Path:
    """Каталог карты: NFSMW_PCMAP либо конфигурация PC внутри NFSMW_REF."""
    direct = os.environ.get("NFSMW_PCMAP")
    if direct:
        return Path(direct)
    ref = os.environ.get("NFSMW_REF")
    if ref:
        return Path(ref) / "config" / "SPEED_EXE_1_3"
    # Карта — не исходник и не ресурс EA: два файла JSON на 26 МБ, которым
    # место рядом со сборочной базой, а не в истории. `build/` не коммитится.
    local = Path(__file__).resolve().parents[2] / "build" / "refmap"
    if (local / "symbols.json").is_file():
        return local
    raise SystemExit(
        "NFSMW_PCMAP не задан. Это каталог с symbols.json и splits.json из\n"
        "  https://github.com/dbalatoni13/nfsmw  (config/SPEED_EXE_1_3)\n"
        "  export NFSMW_PCMAP=/путь/к/nfsmw/config/SPEED_EXE_1_3\nЛибо положи оба файла в build/refmap/ — оттуда они берутся сами."
    )


class Map:
    """Разобранная карта: тела по адресу и единицы трансляции по диапазону."""

    def __init__(self, root: str | Path):
        self.root = Path(root)
        syms = self.root / "symbols.json"
        if not syms.is_file():
            raise SystemExit(f"{syms}: нет файла symbols.json")
        data = json.loads(syms.read_text())
        meta = data.get("meta", {})
        base = meta.get("image_base")
        if base != 0x00400000:
            raise SystemExit(
                f"карта собрана с ImageBase {base:#x}, а поддерживается только "
                f"{0x00400000:#x}: адреса оттуда нашему бинарнику не подходят"
            )
        self.bodies: dict[int, dict] = {}
        for f in data.get("functions", []):
            self.bodies[f["start"]] = f
        self.units: list[tuple[int, int, str]] = []
        splits = self.root / "splits.json"
        if splits.is_file():
            for obj, d in json.loads(splits.read_text()).items():
                unit = Path(obj).name
                for a, b in d.get("function_ranges", []):
                    self.units.append((a, b, unit))
            self.units.sort()

    def unit(self, va: int) -> str | None:
        for a, b, name in self.units:
            if a <= va < b:
                return name
        return None


# --- подсказки для чтения ---------------------------------------------------
# `data/ref_names.txt` — не источник имён, а словарь для чтения. Имя оттуда
# печатается рядом с нашим `sub_XXXXXXXX` и помечается `ref`: оно сошлось по
# границам и операнду `ret`, но тело за него никто не читал, и спутать его с
# проверенным именем из `data/symbols.txt` нельзя ни в одном выводе.
_HINTS: dict[int, tuple[str, str | None]] | None = None


def hints() -> dict[int, tuple[str, str | None]]:
    """Адрес -> (имя-подсказка, единица трансляции EA). Пусто, если файла нет."""
    global _HINTS
    if _HINTS is not None:
        return _HINTS
    path = Path(__file__).resolve().parents[2] / "data" / "ref_names.txt"
    out: dict[int, tuple[str, str | None]] = {}
    if path.is_file():
        for line in path.read_text(encoding="utf-8").splitlines():
            head, _, tail = line.partition("#")
            head = head.strip()
            if not head.startswith("0x"):
                continue
            parts = head.split()
            if len(parts) < 3:
                continue
            unit = None
            for piece in tail.split(","):
                piece = piece.strip()
                if piece.endswith(".obj"):
                    unit = piece
            out[int(parts[0], 16)] = (parts[2], unit)
    _HINTS = out
    return out


def hint(va: int) -> str | None:
    """Имя-подсказка для адреса либо None."""
    found = hints().get(va)
    return found[0] if found else None

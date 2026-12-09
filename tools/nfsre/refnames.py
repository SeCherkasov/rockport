"""Имена из чужой декомпиляции: мост по строковым литералам.

dbalatoni13/nfsmw восстанавливает NFS: Most Wanted для GameCube, Xbox 360 и
PS2. Архитектуры чужие, адреса не совпадут ни одним байтом, но исходное дерево
у нас общее: наш speed.exe собран из `f:\\mw\\speed\\...`, их сборки — из
`d:/mw/speed/...`. Значит совпадают имена — классов, методов, глобалей.

Мост держится на строковом литерале. Если строка встречается ровно в одной
функции референса и ровно в одной нашей, то это одна и та же функция, и её имя
известно. Проверено по дизассемблеру: `bPListInit` сошлась до порядка
аргументов `bNewSlotPool`, `AICopManager::PursuitIsEvaded` — до смещения поля
`mPursuitsInARow` в `[edi+0x50]`.

Дальше мост каскадный. У названной функции известно, кого зовёт оригинал; если
и в референсе, и у нас остаётся ровно один неназванный вызываемый, то это он и
есть. Правило намеренно скупое: пара «один к одному» или ничего.

Чего мост не достаёт — безымянных листьев. У функции без строк, без глобалей и
без места в vtable зацепиться не за что, и таких в дереве большинство.
Это долг, а не примечание: счётчик печатается каждый раз.

Путь к клону референса — в NFSMW_REF.
"""

from __future__ import annotations

import bisect
import collections
import os
import re
from pathlib import Path

# Имя функции — последний токен перед открывающей скобкой; всё, что левее, —
# тип возвращаемого значения. Регулярка с одной группой на имя отрезала от
# `NFSMixMapState::NFSMixMapState()` класс и выдавала голое `NFSMixMapState`,
# неотличимое от имени типа.
# Отступ разрешён: метод внутри тела класса записан с ним, и привязка к
# самому началу строки прятала весь мелкий код EA — а он там почти весь.
_HEAD = re.compile(r"^\s*([A-Za-z_][\w:<>,\*&\s~]*?)\s*\(")
_NAME = re.compile(r"[A-Za-z_~][\w~]*(?:::[A-Za-z_~][\w~]*)*$")
_LIT = re.compile(r'"((?:[^"\\\n]|\\.)*)"')
_CALL = re.compile(r"\b([A-Za-z_][\w]*(?:::[A-Za-z_~][\w~]*)*)\s*\(")

# Слова, которые иначе пройдут за имя функции: ключевые слова языка, приведения
# типа и операторы, записанные как вызов.
_KEYWORDS = frozenset("""
if else for while switch case return sizeof new delete throw catch try do goto
static const inline virtual explicit template typename struct class union enum
static_cast reinterpret_cast const_cast dynamic_cast decltype alignof noexcept
operator public private protected friend namespace using extern register
""".split())

# Размер аргумента на стеке x86. Класс по значению сюда не попадает: его размер
# без разбора объявления не узнать, и такая подпись объявляется неизмеримой.
_WORD = frozenset("""
int unsigned signed char short long bool float enum void wchar_t size_t
uint8_t uint16_t uint32_t int8_t int16_t int32_t uint unsigned_int
""".split())
_WIDE = frozenset("double int64_t uint64_t __int64".split())

# `class X : public Y {`, `struct X {`, `namespace N {` — область, а не
# определение функции. Без этого метод внутри тела класса выходил безымянным
# по владельцу.
# `static` в теле класса. Ищется только в начале строки объявления: слово
# может встретиться и в типе возврата чужой строки, но не первым.
_STATIC = re.compile(r"^\s*static\b")

_SCOPE = re.compile(
    r"^\s*(class|struct|namespace)\s+([A-Za-z_]\w*)"
    r"(?:\s*:[^{;]*)?\s*\{")

_MIN_LITERAL = 6


def _definition(line: str, scope: str | None = None,
                previous: str = ""):
    """Имя и список параметров, если строка — определение функции.

    Возвращает (полное имя, текст параметров) либо None.

    Элемент списка инициализации выглядит точь-в-точь как определение:
    `mVehicleSpecs(nullptr) {` — имя, скобки, тело. Так в имена EA попали
    `mTimeInAir`, `mSabotage` и `mVehicleSpecs`, поля класса физики. Отличает
    их отсутствие типа перед именем: у определения либо есть тип (а значит
    пробел до имени), либо имя несёт класс через `::`, либо оно совпадает с
    именем окружающего класса — тогда это конструктор или деструктор.
    Дополнительно отбрасывается продолжение списка: предыдущая строка такого
    кончается запятой или двоеточием.
    """
    m = _HEAD.match(line)
    if m is None:
        return None
    head = m.group(1)
    name_match = _NAME.search(head)
    if name_match is None:
        return None
    name = name_match.group(0)
    tail = name.rsplit("::", 1)[-1]
    if tail in _KEYWORDS or name in _KEYWORDS:
        return None

    typed = head[:name_match.start()].strip() != ""
    qualified = "::" in name
    special = scope is not None and tail in (scope, "~" + scope)
    if not (typed or qualified or special):
        return None
    if previous.rstrip().endswith((",", ":")):
        return None

    depth = 0
    args = []
    for ch in line[m.end() - 1:]:
        if ch == "(":
            depth += 1
            if depth == 1:
                continue
        elif ch == ")":
            depth -= 1
            if depth == 0:
                break
        if depth >= 1:
            args.append(ch)
    return name, "".join(args)


def _split_args(text: str) -> list[str]:
    """Параметры по запятым верхнего уровня: шаблон несёт запятые внутри себя."""
    out, depth, cur = [], 0, []
    for ch in text:
        if ch in "(<[":
            depth += 1
        elif ch in ")>]":
            depth -= 1
        if ch == "," and depth == 0:
            out.append("".join(cur))
            cur = []
        else:
            cur.append(ch)
    if "".join(cur).strip():
        out.append("".join(cur))
    return [a.strip() for a in out if a.strip()]


def stack_bytes(args_text: str) -> int | None:
    """Сколько байт аргументов лежит на стеке у MSVC x86.

    `this` не считается: он идёт в ecx. Класс по значению делает подпись
    неизмеримой — возвращается None, и проверка такую пару пропускает, а не
    отвергает.
    """
    args = _split_args(args_text)
    if not args or (len(args) == 1 and args[0].replace(" ", "") == "void"):
        return 0
    total = 0
    for arg in args:
        if "..." in arg:
            return None
        arg = arg.split("=", 1)[0]
        if "*" in arg or "&" in arg or "[" in arg:
            total += 4
            continue
        words = set(re.findall(r"[A-Za-z_]\w*", arg))
        if words & _WIDE:
            total += 8
        elif words & _WORD:
            total += 4
        else:
            return None
    return total


class Reference:
    """Дерево чужой декомпиляции, разобранное на литералы и вызовы."""

    def __init__(self, root: str | Path):
        self.root = Path(root)
        if not (self.root / "src").is_dir():
            raise FileNotFoundError(
                f"{self.root}: нет подкаталога src. Ожидается клон "
                f"https://github.com/dbalatoni13/nfsmw"
            )
        # строка -> {(файл, функция)}
        self.by_literal: dict[str, set[tuple[str, str]]] = collections.defaultdict(set)
        # (файл, функция) -> имена, которые она зовёт
        self.calls: dict[tuple[str, str], set[str]] = {}
        # (файл, функция) -> текст списка параметров
        self.args: dict[tuple[str, str], str] = {}
        self.functions: set[str] = set()
        # имя -> файл, где оно определено; каскаду нужен файл
        # вызываемого, а не вызывающего
        self.home: dict[str, str] = {}
        # Полные имена, объявленные `static` внутри тела класса. У статического
        # члена нет `this`, поэтому MSVC зовёт его cdecl, а не thiscall, и
        # проверка подписью обязана ждать `ret 0`, а не сумму аргументов.
        # Иначе всякий callback класса выглядит расхождением: их объявляют
        # статическими именно затем, чтобы адрес можно было отдать наружу.
        self.statics: set[str] = set()
        self._scan()

    # Заголовки берутся наравне с .cpp: у EA почти весь мелкий код живёт в
    # телах классов, а не в единицах трансляции. Класс сообщения — заголовок
    # целиком: строка в `_GetKind`, конструктор, геттеры, смещения полей в
    # комментариях. Пока разбор смотрел только на верхний уровень .cpp, всё
    # это было ему не видно.
    _SUFFIXES = (".cpp", ".c", ".h", ".hpp")

    def _scan(self) -> None:
        for path in sorted(self.root.glob("src/**/*")):
            if path.suffix not in self._SUFFIXES:
                continue
            rel = str(path.relative_to(self.root))
            try:
                text = path.read_text(encoding="utf-8", errors="replace")
            except OSError:
                continue
            self._scan_text(rel, text.split("\n"))

    def _scan_text(self, rel: str, lines: list[str]) -> None:
        """Пройти файл, ведя стек областей видимости.

        Глубина считается по скобкам, поэтому имя метода, объявленного внутри
        `class X { ... }`, выходит полным — `X::Method`, — а не голым. Без
        этого класс сообщения давал `_GetKind` без владельца, и такое имя
        принадлежало бы сразу сотне классов.
        """
        scopes: list[tuple[str, int]] = []   # (имя, глубина, на которой открыт)
        here: tuple[str, str] | None = None
        here_depth = -1
        depth = 0
        previous = ""
        for line in lines:
            stripped = line.lstrip()
            if here is None and not stripped.startswith(("//", "#", "*", "}")):
                scope = _SCOPE.match(line)
                if scope is not None and "{" in line:
                    scopes.append((scope.group(2), depth))
                else:
                    found = _definition(
                        line, scopes[-1][0] if scopes else None, previous)
                    # `static` почти всегда стоит на объявлении в теле класса,
                    # а тела там нет — определение уезжает в `.cpp` и слова
                    # `static` уже не несёт. Поэтому оно ловится здесь, до
                    # проверки на `{`, иначе всякий статический callback
                    # выглядел бы расхождением подписи.
                    if (found is not None and scopes
                            and _STATIC.match(line)):
                        name = found[0]
                        if "::" not in name:
                            name = "::".join(
                                s for s, _ in scopes) + "::" + name
                        self.statics.add(name)
                    if found is not None and "{" in line:
                        name, args = found
                        if "::" not in name and scopes:
                            name = "::".join(s for s, _ in scopes) + "::" + name
                        here = (rel, name)
                        here_depth = depth
                        self.functions.add(name)
                        self.home.setdefault(name, rel)
                        self.calls.setdefault(here, set())
                        self.args.setdefault(here, args)
            if here is not None:
                for lit in _LIT.findall(line):
                    if len(lit) >= _MIN_LITERAL:
                        self.by_literal[lit].add(here)
                for name in _CALL.findall(line):
                    tail = name.rsplit("::", 1)[-1]
                    if name not in _KEYWORDS and tail not in _KEYWORDS:
                        self.calls[here].add(name)
            depth += line.count("{") - line.count("}")
            if here is not None and depth <= here_depth:
                here = None
                here_depth = -1
            while scopes and depth <= scopes[-1][1]:
                scopes.pop()
            if depth < 0:
                depth = 0
            if stripped and not stripped.startswith("//"):
                previous = line

    def sole_owner(self, literal: str) -> tuple[str, str] | None:
        """Функция референса, если литерал встречается ровно в ней."""
        owners = self.by_literal.get(literal)
        return next(iter(owners)) if owners and len(owners) == 1 else None


def subsystem(path: str) -> str:
    """Подсистема EA по пути исходника: Src/World/... -> World.

    Порядок проверок не косметика. `Indep/bWare/Src/bList.cpp` содержит и
    `bWare`, и `Src`, и если спросить про `Src` первым, подсистемой окажется
    `bList.cpp` — имя файла вместо имени библиотеки.
    """
    parts = path.split("/")
    if "Tools" in parts:
        i = parts.index("Tools")
        return parts[i + 1] if i + 1 < len(parts) else "Tools"
    for known in ("bWare", "Libs"):
        if known in parts:
            return known
    if "Src" in parts:
        i = parts.index("Src")
        if i + 1 < len(parts):
            return parts[i + 1]
    return parts[-2] if len(parts) >= 2 else "?"


class Ours:
    """Наша сторона: кто владеет адресом, кто на что ссылается."""

    def __init__(self, con):
        rows = con.execute("SELECT va, end FROM func ORDER BY va").fetchall()
        self.starts = [r[0] for r in rows]
        self.ends = {r[0]: r[1] for r in rows}
        self.literal_users: dict[str, set[int]] = collections.defaultdict(set)
        for text, iva in con.execute(
            "SELECT s.text, x.src FROM str s JOIN xref x "
            "ON x.dst = s.va AND x.kind = 'string'"
        ):
            if text and len(text) >= _MIN_LITERAL:
                owner = self.owner(iva)
                if owner is not None:
                    self.literal_users[text].add(owner)
        self.callees: dict[int, set[int]] = collections.defaultdict(set)
        for src, dst in con.execute("SELECT src, dst FROM xref WHERE kind = 'call'"):
            owner = self.owner(src)
            if owner is not None and owner != dst:
                self.callees[owner].add(dst)

    def owner(self, va: int) -> int | None:
        i = bisect.bisect_right(self.starts, va) - 1
        if i < 0:
            return None
        start = self.starts[i]
        return start if va < self.ends[start] else None


def by_literals(ref: Reference, ours: Ours) -> dict[int, tuple[str, str, float]]:
    """Первая ступень: имя по строке, которая у обеих сторон единственная.

    Строку, на которую ссылается десяток наших функций, никто не отбрасывает —
    она просто весит меньше. Побеждает кандидат с весом не ниже единицы, вдвое
    обошедший второго: одна строка, принадлежащая одной функции с каждой
    стороны, даёт ровно единицу.
    """
    votes: dict[int, collections.Counter] = collections.defaultdict(collections.Counter)
    for literal, users in ours.literal_users.items():
        owner = ref.sole_owner(literal)
        if owner is None:
            continue
        weight = 1.0 / len(users)
        for va in users:
            votes[va][owner] += weight
    out: dict[int, tuple[str, str, float]] = {}
    for va, counter in votes.items():
        (path, name), score = counter.most_common(1)[0]
        runner_up = counter.most_common(2)[1][1] if len(counter) > 1 else 0.0
        if score >= 1.0 and score >= 2 * runner_up:
            out[va] = (path, name, score)
    return out


def by_callees(ref: Reference, ours: Ours, known: dict[int, tuple[str, str, float]],
               taken: set[str]) -> dict[int, tuple[str, str, float]]:
    """Каскад по вызываемым. Только подсказка — принимать его нельзя.

    Замысел был такой: у названной функции сравнить два множества — наши
    прямые вызовы без имени и имена референса, ещё никому не отданные, — и
    связать пару, если с каждой стороны остался ровно один.

    Правило оказалось несостоятельным, и это проверено. `bMemoryCreatePersistentPool`
    зовёт `bGetFreeMemoryPoolNum`, `bMalloc` и `bInitMemoryPool`, а каскад
    выдал ей `bNewSlotPool` — имя, которого в её теле нет вовсе. Причина в том,
    что состав вызовов у двух сторон разный: MSVC развернул часть по месту,
    часть вызовов референса на PC вообще отдельной функцией не является, а
    наши вызовы включают помощников компилятора. Совпадение счётчиков «один и
    один» тогда связывает произвольную пару.

    Настоящий `bNewSlotPool` — 0x00465d80: `bPListInit` зовёт его четырьмя
    аргументами, `0xc`, число узлов, "bPNode SlotPool" и ноль, ровно как в
    исходнике референса.

    Функция оставлена, потому что как подсказка человеку она годится, но её
    ответ уходит только в список «на проверку» и никогда в data/symbols.txt.
    """
    out: dict[int, tuple[str, str, float]] = {}
    for va, (path, name, _score) in known.items():
        wanted = ref.calls.get((path, name))
        if not wanted:
            continue
        fresh = sorted(t for t in ours.callees.get(va, ())
                       if t not in known and t not in out)
        candidates = sorted(n for n in wanted
                            if n in ref.functions and n not in taken and n != name)
        if len(fresh) == 1 and len(candidates) == 1:
            out[fresh[0]] = (ref.home.get(candidates[0], path), candidates[0], 0.0)
    return out


def reference_root() -> Path:
    root = os.environ.get("NFSMW_REF")
    if not root:
        raise SystemExit(
            "NFSMW_REF не задан. Это путь к клону чужой декомпиляции:\n"
            "  git clone --depth 1 https://github.com/dbalatoni13/nfsmw\n"
            "  export NFSMW_REF=/путь/к/nfsmw"
        )
    return Path(root)


def check_signature(ref: Reference, path: str, name: str,
                    rets: set[int]) -> tuple[bool, str]:
    """Сверить подпись референса с тем, что снимает со стека наша функция.

    Единственная механическая проверка, которая у моста есть. Референс знает
    список параметров, оригинал знает операнд `ret`. У MSVC x86 член класса
    несёт `this` в ecx и снимает аргументы сам, свободная функция — cdecl и не
    снимает ничего.

    `static` в теле класса читается и учитывается: у такого члена нет `this`,
    и правило для него — свободной функции. Остаётся то, чего по одному
    определению в `.cpp` не видно: свободная функция может быть `__stdcall`, а
    объявление статического — лежать не там, где разбор его нашёл. Поэтому ответ — «сошлось» или
    «на проверку», и второе печатается отдельным списком.
    """
    args = ref.args.get((path, name))
    if args is None:
        return False, "подписи нет"
    want = stack_bytes(args)
    if want is None:
        return False, "подпись неизмерима"
    if not rets:
        return False, "своего ret нет"
    if "::" in name and name not in ref.statics:
        if want in rets:
            return True, f"ret {want}"
        return False, f"член ждёт ret {want}, у нас {sorted(rets)}"
    if name in ref.statics:
        if 0 in rets:
            return True, "ret 0, статический член"
        return False, f"статический член ждёт ret 0, у нас {sorted(rets)}"
    if 0 in rets:
        return True, "ret 0"
    return False, f"cdecl ждёт ret 0, у нас {sorted(rets)}"


def deduplicate(named: dict[int, tuple[str, str, float]]
                ) -> dict[int, tuple[str, str, float]]:
    """Одно имя на несколько адресов: MSVC 7.1 не свёл одинаковые тела.

    Так уже сделано для `HashString_Dup1` в data/symbols.txt. Первым остаётся
    младший адрес — он же и попадёт в diff первым.
    """
    seen: dict[str, int] = {}
    out: dict[int, tuple[str, str, float]] = {}
    for va in sorted(named):
        path, name, score = named[va]
        n = seen.get(name, 0)
        seen[name] = n + 1
        out[va] = (path, name if n == 0 else f"{name}_Dup{n}", score)
    return out

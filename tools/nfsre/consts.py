"""Сверка адресных констант: на какие адреса игры ссылается оригинал и на
какие ссылаемся мы.

Эта проверка появилась после краха 28 августа. В `src/game/array/grow.cpp`
адрес глобального контейнера стоял на четыре байта ниже настоящего — во всех
семнадцати структурах `Reg_*` разом. Смещённая база разводит поля объекта на
одно: `data` читается оттуда, где лежит `vtable`, и запись уходит в `.rdata`.
Ни компилятор, ни `make abi` такого не видят: соглашения о вызове целы, типы
целы, падает игра и не сразу.

Проверка механическая и односторонняя: каждый адрес игры, на который ссылается
наш код, обязан встречаться и у оригинала — у самого или у того, что он зовёт.
Обратное не требуется: не восстановленное мы зовём по адресу, а восстановленное
по имени, и половина адресов оригинала у нас законно отсутствует.

Три вещи дают законный остаток, и он вынесен в `data/consts-baseline.txt`:

  * GCC встраивает наши подмены друг в друга, и константы вызванного всплывают
    в теле вызывающего — по три уровня вызовов проверка их и добирает, но
    инлайн через невосстановленную функцию так не поймать;
  * поле объекта, до которого оригинал добирается внутри вызванного, у нас
    складывается в литерал «база плюс смещение»;
  * сознательные замены — `1.0` из пула игры вместо `fld1`, печать и `int3`
    вместо `throw`.
"""

from __future__ import annotations

import re
import subprocess
from pathlib import Path

from .abi import _undecorate
from .disasm import disassemble

# "0045ba40 <nfs::stl::Erase<...>>:" в выводе objdump по нашему модулю.
_SYMBOL = re.compile(r"^([0-9a-f]+) <(.+)>:$")

# "call 701e1bb0 <nfs::math::ApplyTransformToPointBody(...)>" — вызов внутрь
# самого модуля, по которому сверка проходит на один шаг вглубь.
_CALL = re.compile(r"\bcall\s+[0-9a-f]+ <(.+)>")

# Прямой `call`/`jmp`/ветвь с голым адресом в операнде. В копии exe (make
# view) цель переведена на адрес оригинала и подписана резервом
# (`7c5df0 <nfs_reserve_start+0x3c4df0>`); в старой форме тот же вызов был
# парой `mov $0xАДРЕС,%eax; call *%eax`, и адрес держал литерал.
_DIRECT = re.compile(r"\b(?:call|j[a-z]+)\s+(?:0x)?([0-9a-f]{5,8})\b")

# Любой шестнадцатеричный литерал, который может оказаться адресом игры.
_HEX = re.compile(r"0x([0-9a-f]{6,8})\b")

# Границы образа: ImageBase и конец последней секции speed.exe.
LOW = 0x00400000
HIGH = 0x00A79000


def _addresses(text: str) -> set[int]:
    return {value for group in _HEX.findall(text or "")
            if LOW <= (value := int(group, 16)) < HIGH}


# "mov    $0x800013,%ebx" — литерал, положенный в регистр целиком.
_LOADS = re.compile(r"\bmov\s+\$0x([0-9a-f]{6,8}),%(e[a-z]{2})\b")

# "bt     %eax,%ebx" — проверка бита: второй операнд здесь маска, а не адрес.
# Операнд берётся последним в строке, а не «до первой запятой»: индексная
# адресация источника (`(%edx,%ebp,4)`) сама полна запятых.
_BITTEST = re.compile(r"\bbt[srca]?\s+\S.*,%(e[a-z]{2})\s*$")

# Приёмник любой другой инструкции — тем же способом. `cmp` и `test` приёмника
# не пишут, поэтому ход через них не обрывается.
_DESTINATION = re.compile(r":\s+(\w+)\s+\S.*,%(e[a-z]{2})\s*$")
_KEEPS = ("cmp", "test")

# "and    $0x707f00,%ecx" и "cmp    $0x400100,%ecx" — маска и выделенные ею
# биты. Только непосредственный операнд и только регистр-приёмник.
_AND_IMM = re.compile(r"\band\s+\$0x([0-9a-f]{6,8}),%(e[a-z]{2})\s*$")
_CMP_IMM = re.compile(r"\bcmp\s+\$0x([0-9a-f]{6,8}),%(e[a-z]{2})\s*$")

# Сколько инструкций ждём от загрузки до проверки бита.
_MASK_WINDOW = 8


def _mask_literals(lines: list[str]) -> set[int]:
    """Литералы, которые в этом теле служат маской, а не адресом.

    GCC сворачивает цепочку сравнений «символ из набора» в одну проверку бита:
    `mov $0x800013,%ebx; bt %eax,%ebx` — это девятый, десятый, тринадцатый и
    тридцать второй символы, то есть пробельные, а вовсе не адрес в `.text`.
    Числа такой маски попадают в диапазон образа сплошь и рядом, и `consts`
    считала их ссылками: 0x00800013 у `ScanDecimal_7e4e00` был именно этим.

    Спрашивается не форма числа — по ней маска от адреса неотличима, — а то,
    как литерал используется: регистр, в который он лёг, идёт вторым операндом
    `bt`. Ход вперёд обрывается на перезаписи регистра, чтобы не приписать
    маску чужой загрузке.

    Обрыв этот и есть всё правило. Читать приёмник «до первой запятой» нельзя:
    индексная адресация источника полна запятых, и у `StepLane_778360` разбор
    так проглядел `mov (%edx,%ebp,4),%edx` — настоящую базу 0x008B5AC0,
    прочитанную из таблицы, чьё **значение** и уходит в `bt`. Операнд берётся
    последним в строке, а `cmp` и `test`, приёмника не пишущие, ход не
    обрывают.
    """
    masks: set[int] = set()
    for index, line in enumerate(lines):
        # `and $0x707f00,%ecx` и следом `cmp $0x400100,%ecx`: литерал `and`
        # маска всегда -- указатель с адресом образа не пересекают, -- а
        # `cmp` того же регистра без перезаписи между ними сравнивает уже
        # выделенные маской биты. GCC так сворачивает `switch` по набору
        # значений (`Apply_7af330`) и пару проверок полей слова
        # (`MarkFollowing_82e850`).
        masked = _AND_IMM.search(line)
        if masked is not None:
            value, register = int(masked.group(1), 16), masked.group(2)
            if LOW <= value < HIGH:
                masks.add(value)
            for step in lines[index + 1:index + 1 + _MASK_WINDOW]:
                compared = _CMP_IMM.search(step)
                if compared is not None and compared.group(2) == register:
                    masks.add(int(compared.group(1), 16))
                    continue
                written = _DESTINATION.search(step)
                if (written is not None and written.group(2) == register
                        and written.group(1) not in _KEEPS):
                    break
            continue
        load = _LOADS.search(line)
        if load is None:
            continue
        value, register = int(load.group(1), 16), load.group(2)
        if not LOW <= value < HIGH:
            continue
        for step in lines[index + 1:index + 1 + _MASK_WINDOW]:
            test = _BITTEST.search(step)
            if test is not None and test.group(1) == register:
                masks.add(value)
                break
            written = _DESTINATION.search(step)
            if (written is not None and written.group(2) == register
                    and written.group(1) not in _KEEPS):
                break
    return masks


def module_addresses(asi: Path) -> dict[str, set[int]]:
    """Имя функции в модуле -> адреса игры, на которые она ссылается."""
    text = subprocess.run(
        ["objdump", "-d", "--no-show-raw-insn", "-C", str(asi)],
        capture_output=True, text=True, check=True).stdout

    out: dict[str, set[int]] = {}
    calls: dict[str, set[str]] = {}
    bodies: dict[str, list[str]] = {}
    current: str | None = None
    for line in text.splitlines():
        head = _SYMBOL.match(line.strip())
        if head is not None:
            current = head.group(2)
            out.setdefault(current, set())
            calls.setdefault(current, set())
            bodies.setdefault(current, [])
            continue
        if not line.strip():
            current = None
            continue
        if current is not None:
            # Подпись цели `<nfs_reserve_start+0x3c4df0>` — не литерал нашего
            # кода: это смещение от начала резерва, а не адрес игры, и раньше
            # оно попадало в сверку как посторонний адрес. Литерал живёт до
            # подписи; сам адрес прямого перехода стоит операндом и берётся
            # ниже, отдельным правилом.
            plain = line.split("<", 1)[0]
            out[current] |= _addresses(plain)
            bodies[current].append(line)
            direct = _DIRECT.search(plain)
            if direct is not None:
                address = int(direct.group(1), 16)
                if LOW <= address < HIGH:
                    out[current].add(address)
            inner = _CALL.search(line)
            if inner is not None:
                calls[current].add(inner.group(1))

    # Маска, свёрнутая GCC из набора символов, адресом не является.
    for name, lines in bodies.items():
        out[name] -= _mask_literals(lines)

    # Переходник, сохраняющий регистр (см. `src/core/preserve.h`), стоит под
    # именем подмены, а всё тело — под именем с суффиксом `Body`, которого в
    # `NFS_BIND_CODE` нет; без этого шага тела выпали бы из сверки целиком.
    #
    # Сливается ровно пара «переходник, его тело», опознанная по имени, а не
    # любой вызов внутрь модуля: проверка односторонняя, и лишний адрес у нас
    # — это сразу расхождение. Слияние по всем вызовам сваливает на функцию
    # адреса всего, что она зовёт, и поднимает сотни ложных.
    for name, targets in calls.items():
        base = name.split("(", 1)[0]
        for target in targets:
            if target.split("(", 1)[0] == base + "Body":
                out[name] |= out.get(target, set())

    return _undecorate(out)


def original_addresses(binary, con, start: int, depth: int = 3) -> set[int]:
    """Адреса игры, на которые ссылается оригинал и всё, что он зовёт.

    Вглубь идём на три вызова: этого хватает, чтобы покрыть инлайн, который
    GCC делает по нашим же подменам, и не хватает, чтобы протащить сюда
    полобраза. Пустой ответ означает, что границы оригинала неизвестны, —
    сверять тогда не с чем.
    """
    found: set[int] = set()
    seen: set[int] = set()
    frontier = {start}

    for _ in range(depth):
        callees: set[int] = set()
        for va in frontier:
            if va in seen:
                continue
            seen.add(va)
            row = con.execute("SELECT end FROM func WHERE va=?",
                              (va,)).fetchone()
            if row is None:
                continue
            for insn in disassemble(binary, va, row["end"]):
                found |= _addresses(insn.ops)
                if insn.mnem in ("call", "jmp") and re.fullmatch(
                        r"0x[0-9a-f]+", insn.ops or ""):
                    target = int(insn.ops, 16)
                    found.add(target)
                    callees.add(target)
        frontier = callees - seen
        if not frontier:
            break
    return found


def load_baseline(path: Path) -> set[tuple[int, int]]:
    """Известный остаток: пары «адрес оригинала, лишний адрес»."""
    out: set[tuple[int, int]] = set()
    if not path.exists():
        return out
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        first, second = line.split()[:2]
        out.add((int(first, 16), int(second, 16)))
    return out

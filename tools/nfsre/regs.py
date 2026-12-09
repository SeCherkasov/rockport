"""Сверка затираемых регистров: чего оригинал не трогает, того не трогаем и мы.

Четвёртая механическая проверка, заведённая после чёрного экрана 27 августа.

Соглашение x86 говорит, что eax, ecx и edx ничьи: вызванный волен их испортить,
вызывающий не вправе на них рассчитывать. MSVC 7.1 знал лучше соглашения. Там,
где скомпилированная им функция по случаю ни разу не писала edx, он позволял её
вызывающим протаскивать через вызов живое значение — `this`, базу, счётчик
цикла. Наш код, собранный GCC и ничего об этом не знающий, берёт edx под третий
временный регистр, и значение вызывающего пропадает.

Дальше не падение и не неверное число. Дальше указатель, тихо ставший другим, и
порча приходит туда, куда по нему в следующий раз запишут. Первый найденный —
0x005b0080, точка через матрицу — дописывал в список отрисовки по адресу на
стеке, оставлял список пустым и давал игру со звуком, с управлением и с чёрным
экраном. Он стоил дня бисекта.

Ни `make abi`, ни `make consts` этого не видят: операнд `ret` сходится и адреса
сходятся. Видно это только так — сравнением наборов регистров.

Проверка идёт в два шага. Сначала для каждой подмены считается, какие из трёх
регистров пишет оригинал и какие пишем мы; интересен только наш излишек. Одного
излишка мало для тревоги: у большинства подмен он есть и никому не мешает.
Поэтому вторым шагом для каждого излишка спрашивается, читает ли этот регистр
хоть один вызывающий оригинала после возврата, — и вот это уже дефект.

Второй шаг идёт по потоку управления вызывающего и обрывается на `call`: после
чужого вызова eax, ecx и edx принадлежат вызванному, и то, что читают дальше,
пришло не от нас. Косвенный вызов сам читает регистр с адресом и потому
считается зависимостью. Записи без операндов — `cdq`, `cwde` — учитываются
отдельно: их не видно в тексте операндов, и без них 0x0045f3c0 попадал в список
ложно.

Идти линейно, окном в тридцать инструкций, тут нельзя, и это стоило краха при
загрузке 2 сентября. Оригинал 0x00492130 берёт вместимость таблицы как
`div DWORD PTR [ecx+0x4]` и ecx не пишет; его вызывающий 0x00492440 держит в нём
пул через весь вызов и читает `[ecx+0x4]` только на 0x004924B5 — за условным
`je` и за безусловным `jmp`, на восемьдесят байт дальше. Линейный проход
останавливался на `jmp` за двадцать четыре инструкции до чтения и печатал
пустой ответ, неотличимый от зелёного. Теперь обход рабочим списком: у условного
перехода берутся оба берега, у безусловного — цель, регистр гаснет на чистой
записи, путь обрывается на `call` и `ret`. Переход за пределы тела не идёт
никуда: там уже не тот кадр. Цена перехода на поток — две новые находки на
34 812 подмен, обе настоящие (0x0056E640 и 0x00606490).

Законный остаток — в `data/regs-baseline.txt`, строка гасит ровно одну пару
«адрес подмены, регистр».
"""

from __future__ import annotations

import re
import subprocess
from pathlib import Path

# Полные имена трёх ничьих регистров и все их части.
VOL = ("eax", "ecx", "edx")

PART = {"eax": ("eax", "ax", "al", "ah"),
        "ecx": ("ecx", "cx", "cl", "ch"),
        "edx": ("edx", "dx", "dl", "dh")}

WHOLE = {part: whole for whole, parts in PART.items() for part in parts}

# Мнемоники, пишущие свой первый (в Intel) или последний (в AT&T) операнд.
WRITE1 = {"mov", "movzx", "movsx", "movsxd", "lea", "add", "sub", "adc", "sbb",
          "and", "or", "xor", "not", "neg", "inc", "dec", "shl", "shr", "sar",
          "rol", "ror", "rcl", "rcr", "bswap", "bts", "btr", "btc", "pop",
          "xadd", "bsf", "bsr", "shld", "shrd", "imul"}

# Мнемоники, не пишущие регистров вовсе.
NOWRITE = {"cmp", "test", "push", "jmp", "ret", "nop", "hlt", "int3", "leave",
           "cmpxchg8b"}

# Запись, не зависящая от прежнего значения: после неё регистр наш, а не их.
PURE = {"mov", "lea", "pop", "movzx", "movsx", "fnstsw", "fnstcw", "lahf"}

_ATT = re.compile(r"^\s*([0-9a-f]+):\s+(\S+)\s*(.*)$")
_SYMBOL = re.compile(r"^([0-9a-f]+) <(.+)>:$")
_CALLEE = re.compile(r"^[0-9a-f]+ <(.+)>$")


def _reg(token: str) -> str | None:
    return WHOLE.get(token.strip().lstrip("%"))


def original_written(insns, lo: int, hi: int) -> set[str]:
    """Что из трёх пишет оригинал. Intel: приёмник — первый операнд.

    Переход за пределы собственного тела — хвостовой вызов: что там пишут,
    отсюда не видно, поэтому считаются испорченными все три.

    Вызов самой себя — не то же самое. Рекурсивная функция портит ровно то,
    что портит она сама, и считать её вызов пишущим все три значит объявить
    её пишущей все три навсегда: ответ входит в собственную посылку. Так
    `0x00514CC0` — обход дерева, который edx НЕ пишет, — три недели выглядел
    пишущим edx, и наша подмена под этим прикрытием брала edx под флаги.
    Вызывающий с 0x0052F350 держит в нём узел через вызов и делает
    `mov edx,[edx+4]` следующей же инструкцией; чёрный список падал на входе.
    Считается это неподвижной точкой: сначала свои вызовы не дают ничего,
    потом дают то, что вышло на прошлом шаге, — и так до совпадения.
    """
    out: set[str] = set()
    previous: set[str] | None = None
    while out != previous:
        previous = set(out)
        out = _written_once(insns, lo, hi, previous)
    return out


def _written_once(insns, lo: int, hi: int, recursive: set[str]) -> set[str]:
    """Один проход. `recursive` — что даёт вызов самой себя на этом шаге."""
    out: set[str] = set()
    for insn in insns:
        mnem, ops = insn.mnem, (insn.ops or "")
        if mnem == "jmp":
            target = (int(ops, 16)
                      if re.fullmatch(r"0x[0-9a-f]+", ops.strip()) else None)
            if target is None or not (lo <= target < hi):
                out |= set(VOL)
            continue
        if mnem.startswith(("j", "f", "set")) or mnem in NOWRITE:
            if mnem.startswith("set"):
                reg = _reg(ops)
                if reg:
                    out.add(reg)
            continue
        if mnem == "call":
            target = (int(ops, 16)
                      if re.fullmatch(r"0x[0-9a-f]+", ops.strip()) else None)
            out |= recursive if target == lo else set(VOL)
            continue
        if mnem in ("cdq", "cwd"):
            out.add("edx")
            continue
        if mnem in ("cbw", "cwde", "cdqe"):
            out.add("eax")
            continue
        if mnem in ("mul", "div", "idiv"):
            out |= {"eax", "edx"}
            continue
        if mnem.startswith("cmov"):
            reg = _reg(ops.split(",")[0])
            if reg:
                out.add(reg)
            continue
        if mnem == "xchg":
            for part in ops.split(","):
                reg = _reg(part)
                if reg:
                    out.add(reg)
            continue
        if mnem.startswith("rep") or mnem in ("movs", "stos", "lods", "scas",
                                              "cmps"):
            out.add("ecx")
            continue
        if mnem in WRITE1:
            if mnem == "imul" and "," not in ops:
                out |= {"eax", "edx"}
                continue
            reg = _reg(ops.split(",")[0])
            if reg:
                out.add(reg)
    return out


def module_bodies(asi: Path) -> dict[str, list[tuple[str, str]]]:
    """Имя функции в модуле -> её инструкции как пары «мнемоника, операнды»."""
    text = subprocess.run(
        ["objdump", "-d", "--no-show-raw-insn", "-C", str(asi)],
        capture_output=True, text=True, check=True).stdout

    bodies: dict[str, list[tuple[str, str]]] = {}
    current: str | None = None
    for line in text.splitlines():
        head = _SYMBOL.match(line.strip())
        if head is not None:
            current = head.group(2)
            bodies[current] = []
            continue
        insn = _ATT.match(line)
        if insn is not None and current is not None:
            bodies[current].append(
                (insn.group(2), insn.group(3).split("#")[0].strip()))
    return bodies


def _restored(pairs) -> set[str]:
    """Регистры, которые функция сохраняет push-ем и возвращает pop-ом.

    Ровно то, что делает переходник из `src/core/preserve.h`: без этого шага
    уже починенное продолжало бы висеть в списке.
    """
    push: dict[str, int] = {}
    pop: dict[str, int] = {}
    for mnem, ops in pairs:
        reg = _reg(ops.split(",")[-1])
        if reg is None:
            continue
        if mnem == "push":
            push[reg] = push.get(reg, 0) + 1
        elif mnem == "pop":
            pop[reg] = pop.get(reg, 0) + 1
    return {reg for reg, count in push.items() if pop.get(reg, 0) == count}


def ours_written(name: str, bodies, depth: int = 0, seen=None) -> set[str]:
    """Что из трёх пишем мы. AT&T: приёмник — последний операнд.

    В собственные вызовы заходим на три уровня: GCC охотно выносит куски наших
    же подмен в отдельные функции, и переходник тоже вызов. Чужой вызов и
    слишком глубокий свой считаются пишущими все три.
    """
    if seen is None:
        seen = set()
    if name in seen or depth > 3:
        return set(VOL)
    seen.add(name)

    out: set[str] = set()
    for mnem, ops in bodies.get(name, ()):
        if mnem.startswith(("j", "f")) or mnem in NOWRITE:
            continue
        if mnem.startswith("set"):
            reg = _reg(ops)
            if reg:
                out.add(reg)
            continue
        if mnem == "call":
            target = _CALLEE.match(ops)
            if target is not None and target.group(1) in bodies:
                out |= ours_written(target.group(1), bodies, depth + 1, seen)
            else:
                out |= set(VOL)
            continue
        if mnem in ("cltd", "cwtd"):
            out.add("edx")
            continue
        if mnem in ("cwtl", "cltq"):
            out.add("eax")
            continue
        if mnem in ("mul", "div", "idiv", "mull", "divl", "idivl"):
            out |= {"eax", "edx"}
            continue
        if mnem.startswith("cmov") or mnem == "xchg":
            for part in ops.split(","):
                reg = _reg(part)
                if reg:
                    out.add(reg)
            continue
        if mnem.startswith("rep"):
            out.add("ecx")
            continue
        base = mnem if mnem in WRITE1 else re.sub(r"[bwlq]$", "", mnem)
        if base in WRITE1:
            reg = _reg(ops.split(",")[-1])
            if reg:
                out.add(reg)
    return out - _restored(bodies.get(name, ()))


def _mentions(ops: str, reg: str) -> bool:
    return any(re.search(rf"\b{part}\b", ops or "") for part in PART[reg])


def _pure_write(insn, reg: str) -> bool:
    ops = insn.ops or ""
    if insn.mnem in ("fnstsw", "fnstcw", "lahf"):
        return ops.strip() in PART[reg]
    first = ops.split(",")[0].strip()
    if first not in PART[reg]:
        return False
    if insn.mnem.startswith("set"):
        return True
    if insn.mnem == "xor":
        rest = ops.split(",")[1].strip() if "," in ops else ""
        return rest in PART[reg]
    if insn.mnem not in PURE:
        return False
    # Приёмник тот же, но регистр стои́т и в источнике: `mov edx,[ebx+edx*1]`
    # читает edx прежде, чем его записать, и перезаписью считаться не может.
    # Того же вида `lea edx,[edx+eax]` и `movzx eax,al`. Пропуск стоил краха
    # 4 сентября 2026: вызывающий `LookupTriple_820d85` несёт массив
    # обработчиков в edx через вызов и читает его назад ровно такой формой,
    # а разбор объявлял регистр перезаписанным и обход прекращал.
    rest = ops.split(",", 1)[1] if "," in ops else ""
    return not _mentions(rest, reg)


_NOP_LEA = re.compile(r"^(e[a-z]{2}),\[\1(?:\+e?iz\*1)?(?:\+0x0)?\]$")


def _alignment_nop(insn) -> bool:
    """`lea ecx,[ecx+0x0]` — набивка MSVC до границы, а не обращение к ecx.

    Регистр она не пишет (источник тот же, и `_pure_write` перезаписью её не
    считает по праву) и не читает: адрес никуда не идёт. Обход обязан пройти её
    насквозь. Без этого всякая такая набивка на пути объявляла свой регистр
    прочитанным — так `PublishLargestWeight_727ab0` 9 сентября 2026 выглядела
    находкой, тогда как её вызывающий сразу за `call` делает `cmp ebp,eax`, а
    `lea ecx,[ecx+0x0]` стои́т в его теле выше вызова. Ту же дыру `make guards`
    закрыл у себя днём раньше.
    """
    if insn.mnem != "lea":
        return False
    return bool(_NOP_LEA.match((insn.ops or "").replace(" ", "")))


_ABS = re.compile(r"^0x([0-9a-fA-F]+)$")


def _absolute(ops: str) -> int | None:
    """Адрес прямого вызова. У косвенного операнд — не число."""
    m = _ABS.match(ops.strip())
    return int(m.group(1), 16) if m else None


def caller_depends(binary, con, va: int, regs, disassemble,
                   cache: dict, steps: int = 400, livein_of=None):
    """Читает ли хоть один вызывающий эти регистры после возврата из `va`.

    Ответ — список «функция, место вызова, место чтения, регистр, инструкция».
    Пустой список означает, что излишек никому не мешает.

    Обход идёт по потоку управления вызывающего, а не подряд: чтение бывает за
    ветвью, и линейный проход его не видел. `steps` ограничивает число шагов на
    один вызов — тела с сотнями ветвей иначе разбираются заметно дольше.
    """
    found = []
    for row in con.execute(
            "SELECT src FROM xref WHERE dst=? AND kind='call'", (va,)):
        src = row["src"]
        frame = con.execute(
            "SELECT va,end FROM func WHERE va<=? AND end>?",
            (src, src)).fetchone()
        if frame is None:
            continue
        fva = frame["va"]
        if fva not in cache:
            cache[fva] = list(disassemble(binary, frame["va"], frame["end"]))
        insns = cache[fva]
        at = {insn.va: i for i, insn in enumerate(insns)}

        index = at.get(src)
        if index is None:
            continue

        seen: set[tuple[int, frozenset]] = set()
        work = [(index + 1, frozenset(regs))]
        budget = steps
        while work and budget > 0:
            position, carried = work.pop()
            if not carried or position >= len(insns):
                continue
            if (position, carried) in seen:
                continue
            seen.add((position, carried))
            budget -= 1

            insn = insns[position]
            live = set(carried)

            if _alignment_nop(insn):
                work.append((position + 1, frozenset(live)))
                continue

            # Записи без операндов: в тексте их не видно, а регистр они меняют.
            if insn.mnem in ("cdq", "cwd"):
                live.discard("edx")
                work.append((position + 1, frozenset(live)))
                continue
            if insn.mnem in ("cbw", "cwde", "cdqe"):
                live.discard("eax")
                work.append((position + 1, frozenset(live)))
                continue
            # А эти edx:eax читают, а не только пишут.
            if insn.mnem in ("mul", "div", "idiv"):
                for reg in sorted(live & {"eax", "edx"}):
                    found.append((fva, src, insn.va, reg,
                                  f"{insn.mnem} {insn.ops}".strip()))
                live -= {"eax", "edx"}
                work.append((position + 1, frozenset(live)))
                continue
            if insn.mnem == "call":
                # Косвенный вызов читает регистр, в котором лежит адрес,— это
                # настоящая зависимость.
                for reg in sorted(live):
                    if _mentions(insn.ops, reg):
                        found.append((fva, src, insn.va, reg,
                                      f"{insn.mnem} {insn.ops}".strip()))
                        live.discard(reg)
                # Прямой вызов читает то, что читает вызванный, не записав.
                # Это не «вызов всё затирает»: живое значение вызывающий несёт
                # через нас именно затем, чтобы отдать его следующему вызову.
                # 0x004F1FF2 зовёт нашу подмену и сразу за ней 0x004E3520, не
                # перезагружая ecx: `this` для второго вызова несёт первый.
                target = _absolute(insn.ops)
                if livein_of is not None and target is not None:
                    for reg in sorted(live & set(livein_of(target))):
                        found.append((fva, src, insn.va, reg,
                                      f"{insn.mnem} {insn.ops}".strip()
                                      + " — читает вызванный"))
                continue
            if insn.mnem == "ret":
                continue

            for reg in sorted(live):
                if not _mentions(insn.ops, reg):
                    continue
                if not _pure_write(insn, reg):
                    found.append((fva, src, insn.va, reg,
                                  f"{insn.mnem} {insn.ops}".strip()))
                live.discard(reg)
            carried = frozenset(live)

            if insn.mnem.startswith("j"):
                target = _absolute(insn.ops)
                # Цель внутри тела — продолжение пути; наружу мы не идём: там
                # другой кадр, и что читают в нём, к нашему возврату отношения
                # не имеет.
                if target is not None and target in at:
                    work.append((at[target], carried))
                if insn.mnem == "jmp":
                    continue
            work.append((position + 1, carried))
    return found


def load_baseline(path: Path) -> set[tuple[int, str]]:
    """Известный остаток: пары «адрес подмены, регистр»."""
    out: set[tuple[int, str]] = set()
    if not path.exists():
        return out
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        first, second = line.split()[:2]
        out.add((int(first, 16), second))
    return out

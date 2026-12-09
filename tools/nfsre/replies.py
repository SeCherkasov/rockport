"""Ответ вызванной: оригинал его читает, а мы — нет.

Тридцатая проверка, заведённая 26 сентября 2026 после тринадцати заездов
деления по музыке на титульном экране. `0x0082E510` обслуживает голоса банка
и зовёт `0x0082FD50`, которая отдаёт в eax, сколько данных уже лежит в буфере
голоса. Оригинал сравнивает этот ответ с порогом `flags & 0x7FFF` и по нему
перезапускает поток (`cmp eax,ecx` на 0x0082E6B0 — eax ещё тот, что вернула
`0x0082FD50`). У нас вызов был объявлен `void`, а сравнивался ответ слота
`+0x1C`, полученный строкой выше: поток музыки не перезапускался ни разу.

Молчали все двадцать девять прежних. `retval` спрашивает про ответ нашей
**подмены**, а не про объявление у места вызова; `calls` видит, что вызов на
месте; соглашение, арность, регистры и границы записи сходятся. Разошлось
только одно: чей ответ читается после `call`.

Отсюда вопрос. У каждой подмены и каждого адреса игры `T`, который зовут обе
стороны, спрашивается, читает ли вызывающий eax сразу за `call T`, не записав
его прежде. У оригинала — разбором живости `livein` (тот же, что у `retval`);
у нас — по собранному модулю, по потоку управления. Находка двух родов:

* **ответ потерян**: оригинал читает ответ `T` хоть на одном вызове, `T` пишет
  eax, а мы зовём `T` и ни на одном вызове ответа не читаем;
* **ответа нет**: мы читаем eax за `call T`, а `T` его не пишет вовсе —
  наш код берёт то, что осталось от вызванной.

Сравнивается по адресу, а не по месту: GCC переставляет и склеивает вызовы, и
пары «место у нас — место у оригинала» нет. Поэтому находка первого рода
строгая только в одну сторону: если хоть один наш вызов `T` ответ читает, тело
молчит, даже если один из вызовов оригинала потерян. Такие тела считаются
отдельно — «читаем реже».

Консервативные решения нашей стороны, каждое в сторону «читает» (то есть к
пропуску, а не к ложной находке):

* `ret` читает eax — ответ уходит нашему вызывающему, как у сквозной обёртки;
* переход за пределы тела читает eax — это хвостовой вызов;
* запись в часть регистра (`al`, `ax`) — «возможно»: верхняя половина
  уцелела, но и прочитанной её не назовёшь;
* следующий `call` без записи eax перед ним — чтение: так передаётся
  регистровый аргумент (`NFS_REGPARM3`, переходники `preserve.h`);
* обход, упёршийся в предел шагов, — чтение.
"""

from __future__ import annotations

import re
from pathlib import Path

from . import calls as callsmod

_EAX = re.compile(r"\b(?:eax|ax|al|ah)\b")

# Запись всего eax, при которой старое значение не читается.
_PURE = ("mov", "movzx", "movsx", "lea", "pop")

# Чтение eax, которого нет среди операндов.
_IMPLICIT = ("cdq", "cwde", "cbw", "cwd", "cmpxchg", "out", "xlat", "lahf",
             "sahf")

_STEPS = 400


def _operands(ops: str) -> list[str]:
    depth, cur, out = 0, "", []
    for ch in ops:
        if ch in "[(":
            depth += 1
        elif ch in "])":
            depth -= 1
        if ch == "," and depth == 0:
            out.append(cur.strip())
            cur = ""
            continue
        cur += ch
    if cur.strip():
        out.append(cur.strip())
    return out


def effect(mnem: str, ops: str) -> str:
    """«read», «kill», «partial» или «pass» — что инструкция делает с eax.

    Синтаксис Intel: приёмник первым.
    """
    parts = _operands(ops)
    base = mnem.split()[-1] if mnem.startswith("rep") else mnem
    # `xchg ax,ax` — двухбайтовая набивка GCC перед меткой цикла, не чтение.
    if base == "xchg" and len(parts) == 2 and parts[0] == parts[1]:
        return "pass"
    if base in _IMPLICIT or base.startswith(("stos", "scas")):
        return "read"
    if base in ("mul", "div", "idiv") or (base == "imul" and len(parts) == 1):
        return "read"
    if base == "fnstsw":
        return "kill"
    if base in ("xor", "sub", "sbb") and len(parts) == 2 \
            and parts[0] == parts[1] == "eax":
        return "kill"
    if not _EAX.search(ops):
        return "pass"
    # `imul eax,esi,0x16` пишет eax целиком из других операндов: у
    # трёхоперандной формы приёмник не читается, как у `mov`.
    if parts and parts[0] == "eax" and (
            base in _PURE or (base == "imul" and len(parts) == 3)):
        if not any(_EAX.search(p) for p in parts[1:]):
            return "kill"
    # Запись в часть eax (`seta al`, `mov al,1`) старшую половину не читает:
    # это ни чтение, ни убийство, а «возможно» — половина ответа уцелела.
    if parts and parts[0] in ("al", "ah", "ax") and (
            base in _PURE or base.startswith("set")) and \
            not any(_EAX.search(p) for p in parts[1:]):
        return "partial"
    return "read"


def _branch(ops: str) -> int | None:
    m = re.match(r"^(?:0x)?([0-9a-f]+)$", ops.strip())
    return int(m.group(1), 16) if m else None


def reads_after(insns: list[tuple[int, str, str]], index: int,
                spans: list[tuple[int, int]],
                at: "dict[int, int] | None" = None,
                dropped: int = 0) -> str:
    """Читает ли наше тело eax за инструкцией `index`, не записав его.

    Ответ тройной: «read» — операндом, на каком-то пути; «maybe» — только
    консервативно (`ret`, следующий `call`, переход наружу, предел шагов);
    «none» — ни на одном пути. Первому роду находок хватает «maybe», второму
    нужен «read»: иначе всякий `call sqrt; fstp; ret` выглядит чтением eax,
    которого вызванная не пишет.
    """
    if at is None:
        at = {va: i for i, (va, _m, _o) in enumerate(insns)}
    maybe = False

    def inside(target: int) -> bool:
        return any(lo <= target <= hi for lo, hi in spans)

    # Вызванная сняла `dropped` байт сама (`ret N`), и GCC возвращает вершину
    # к своему учёту немедленно: `sub esp,N` либо, короче, `push eax` по
    # разу на слово. Такой `push` кладёт мусор, а не ответ: 0x0056DBA0
    # (`ret 0x8`) у Notify_7c1770 кончалась `push eax; push eax; jmp`, и
    # проверка звала это чтением ответа, которого вызванная не пишет.
    first = index + 1
    words = dropped // 4
    while words and first < len(insns) and insns[first][1] == "push" \
            and (insns[first][2] or "").strip() in _WHOLE:
        first += 1
        words -= 1
    if words:
        first = index + 1
    work = [first]
    seen: set[int] = set()
    steps = 0
    while work:
        i = work.pop()
        if i in seen:
            continue
        seen.add(i)
        steps += 1
        if steps > _STEPS or i >= len(insns):
            maybe = True
            continue
        _va, mnem, ops = insns[i]
        if mnem.startswith("ret") or mnem == "call":
            maybe = True
            continue
        what = effect(mnem, ops)
        if what == "read":
            return "read"
        if what == "partial":
            # Дальше eax собирается заново (`seta al; movzx eax,al`):
            # путь кончается «возможно».
            maybe = True
            continue
        if what == "kill":
            continue
        if mnem == "jmp" or mnem.startswith("j") or mnem.startswith("loop"):
            target = _branch(ops)
            if target is None or not inside(target) or target not in at:
                maybe = True
            else:
                work.append(at[target])
            if mnem != "jmp":
                work.append(i + 1)
            continue
        if mnem in ("hlt", "ud2", "int3"):
            continue
        work.append(i + 1)
    return "maybe" if maybe else "none"


_REG_IMM = re.compile(r"^(e[a-z]{2}),(0x[0-9a-f]+)$")


def _linear_constant(insns, index: int, reg: str) -> int | None:
    """`mov reg,imm` выше по тому же линейному куску, без записи reg между.

    Запасной путь для кода, до которого разбор достижимости не дошёл: GCC
    кладёт ветви `switch` за таблицу переходов, и `callsmod._reaching` там
    молчит. У 0x007B63A0 так пропадали двенадцать вызовов 0x00747AC0 из
    четырнадцати — и с ними все, чей ответ мы читаем.
    """
    for back in range(index - 1, max(-1, index - 24), -1):
        _va, mnem, ops = insns[back]
        if mnem.startswith("j") or mnem.startswith("ret") or mnem == "call":
            return None
        text = ops.replace(" ", "")
        m = _REG_IMM.match(text)
        if mnem == "mov" and m and m.group(1) == reg:
            return int(m.group(2), 16)
        parts = _operands(ops)
        if parts and parts[0] == reg:
            return None
        if mnem in ("xchg", "pop") and reg in text:
            return None
    return None


def our_sites(insns: list[tuple[int, str, str]], starts: dict[int, str],
              covers: dict[str, list[int]], debt: "list | None" = None):
    """Наши вызовы адресов игры: (индекс инструкции, возможные адреса).

    Вызов через регистр, значение которого не нашлось ни разбором, ни
    линейным путём, идёт в `debt` — это долг разбора, а не «вызова нет».
    """
    reach = callsmod._reaching(insns)
    out: list[tuple[int, list[int]]] = []
    for index, (_va, mnem, ops) in enumerate(insns):
        if mnem != "call":
            continue
        target = _branch(ops)
        if target is not None:
            if callsmod.IMAGE_LOW <= target < callsmod.IMAGE_HIGH:
                out.append((index, [target]))
            elif target in starts and starts[target] in covers:
                out.append((index, list(covers[starts[target]])))
            continue
        state = reach[index]
        reg = ops.strip()
        if state is None or reg not in state:
            if reg in ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp"):
                value = _linear_constant(insns, index, reg)
                if value is not None and \
                        callsmod.IMAGE_LOW <= value < callsmod.IMAGE_HIGH:
                    out.append((index, [value]))
                elif value is None and state is None and debt is not None:
                    debt.append(index)
            continue
        values = [v for v in state[reg]
                  if callsmod.IMAGE_LOW <= v < callsmod.IMAGE_HIGH]
        if values and len(values) == len(state[reg]):
            out.append((index, sorted(values)))
    return out


def load_baseline(path: Path) -> set[tuple[int, int]]:
    """Строки «0xПОДМЕНА 0xВЫЗВАННАЯ» — разобранные пары."""
    out: set[tuple[int, int]] = set()
    if not path.exists():
        return out
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.split("#")[0].strip()
        if not line:
            continue
        a, b = line.split()[:2]
        out.add((int(a, 16), int(b, 16)))
    return out


# Вызванная, возвращающая свой вход. Конструктор отдаёт `this`, вставка в
# дерево — скрытый указатель результата, копия блока — приёмник. Оригинал
# читает такой ответ вместо того, чтобы держать указатель в сохраняемом
# регистре, а наш код держит его сам: значение одно и то же, находки нет.

_REGS = ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp")
_UNKNOWN = frozenset({"?"})
_NOWRITE = ("cmp", "test", "push", "ret", "call", "nop", "leave")
_SUB = {"al": "eax", "ah": "eax", "ax": "eax", "bl": "ebx", "bh": "ebx",
        "bx": "ebx", "cl": "ecx", "ch": "ecx", "cx": "ecx", "dl": "edx",
        "dh": "edx", "dx": "edx", "si": "esi", "di": "edi", "bp": "ebp"}


def _stack_slot(ops: str, state) -> int | None:
    """Смещение от входного esp для `[esp+N]` или `[ebp+N]`."""
    m = re.search(r"\[(esp|ebp)(?:\+(0x[0-9a-f]+|\d+))?\]", ops)
    if not m:
        return None
    off = int(m.group(2), 0) if m.group(2) else 0
    if m.group(1) == "esp":
        return None if state["esp"] is None else state["esp"] + off
    base = state["ebp"]
    if len(base) == 1:
        token = next(iter(base))
        if isinstance(token, tuple) and token[0] == "esp":
            return token[1] + off
    return None


def _source(ops: str, state):
    if ops in _REGS:
        return state[ops]
    slot = _stack_slot(ops, state)
    if slot is None:
        return _UNKNOWN
    if slot >= 4:
        return frozenset({f"arg{slot}"})
    return state["slots"].get(slot, _UNKNOWN)


def _pops(target: int, cache: dict, pops_of) -> int | None:
    if target not in cache:
        cache[target] = pops_of(target)
    return cache[target]


def echoes_input(insns, lo: int, hi: int, pops_of) -> str | None:
    """Вход, который тело отдаёт в eax на каждом `ret`, или None.

    `insns` — Insn оригинала; `pops_of(адрес)` — сколько байт стека снимает
    вызванная (`ret N`), None — неизвестно. Ответ — «ecx» или «argN» (слово
    на входном esp+N).
    """
    index = {insn.va: k for k, insn in enumerate(insns)}
    entry = {r: _UNKNOWN for r in _REGS}
    entry["ecx"] = frozenset({"ecx"})
    entry["esp"] = 0
    entry["slots"] = {}
    states: dict[int, dict] = {}
    work = [(0, entry)]
    answers: set = set()
    cache: dict = {}
    budget = 20000

    def merge(k: int, st: dict) -> None:
        old = states.get(k)
        if old is None:
            states[k] = st
            work.append((k, st))
            return
        new = {r: old[r] | st[r] for r in _REGS}
        new["esp"] = old["esp"] if old["esp"] == st["esp"] else None
        new["slots"] = {s: old["slots"][s] | st["slots"][s]
                        for s in old["slots"] if s in st["slots"]}
        if new == old:
            return
        states[k] = new
        work.append((k, new))

    while work:
        budget -= 1
        if budget < 0:
            return None
        k, st = work.pop()
        if k in states and states[k] is not st:
            continue
        if k >= len(insns):
            return None
        insn = insns[k]
        mnem, ops = insn.mnem, (insn.ops or "").strip()
        parts = _operands(ops)
        st = dict(st)
        st["slots"] = dict(st["slots"])
        nxt = k + 1
        if mnem.startswith("ret"):
            answers |= st["eax"]
            continue
        if mnem in ("int3", "hlt", "ud2"):
            continue
        if mnem.startswith("j") or mnem.startswith("loop"):
            target = _branch(ops)
            if target is None or not (lo <= target < hi) \
                    or target not in index:
                return None
            merge(index[target], st)
            if mnem != "jmp":
                merge(nxt, st)
            continue
        if mnem == "push":
            if st["esp"] is not None:
                st["esp"] -= 4
                st["slots"][st["esp"]] = (_source(ops, st)
                                          if ops in _REGS else _UNKNOWN)
        elif mnem == "pop":
            reg = ops
            value = (st["slots"].get(st["esp"], _UNKNOWN)
                     if st["esp"] is not None else _UNKNOWN)
            if reg in _REGS:
                st[reg] = value
            if st["esp"] is not None:
                st["esp"] += 4
        elif mnem == "call":
            for r in ("eax", "ecx", "edx"):
                st[r] = _UNKNOWN
            target = _branch(ops)
            popped = _pops(target, cache, pops_of) if target else None
            if popped is None:
                st["esp"] = None
            elif st["esp"] is not None:
                st["esp"] += popped
        elif mnem == "leave":
            st["esp"] = None
            st["ebp"] = _UNKNOWN
        elif mnem in ("sub", "add") and parts and parts[0] == "esp":
            try:
                n = int(parts[1], 0)
            except (ValueError, IndexError):
                n = None
            if st["esp"] is not None and n is not None:
                st["esp"] += -n if mnem == "sub" else n
            else:
                st["esp"] = None
        elif mnem == "mov" and len(parts) == 2 and parts[0] in _REGS:
            if parts[1] == "esp":
                st[parts[0]] = (frozenset({("esp", st["esp"])})
                                if st["esp"] is not None else _UNKNOWN)
            else:
                st[parts[0]] = _source(parts[1], st)
        elif mnem == "mov" and len(parts) == 2 and parts[0] == "esp":
            src = st.get(parts[1]) if parts[1] in _REGS else None
            token = next(iter(src)) if src and len(src) == 1 else None
            st["esp"] = (token[1] if isinstance(token, tuple) else None)
        elif mnem == "xchg" and len(parts) == 2:
            a, b = parts
            va = st[a] if a in _REGS else _UNKNOWN
            vb = st[b] if b in _REGS else _UNKNOWN
            if a in _REGS:
                st[a] = vb
            if b in _REGS:
                st[b] = va
        elif mnem not in _NOWRITE and not mnem.startswith(("f", "set")):
            if parts and parts[0] in _REGS:
                st[parts[0]] = _UNKNOWN
            elif parts and parts[0] == "esp":
                st["esp"] = None
            if mnem in ("cdq", "mul", "div", "idiv") or (
                    mnem == "imul" and len(parts) == 1):
                st["eax"] = st["edx"] = _UNKNOWN
            text = f"{mnem} {ops}"
            string = re.search(r"\b(stos|movs|lods|cmps|scas)", text)
            if string:
                # Строковая пишет только свои: stos — edi, movs — esi и edi,
                # lods — esi и eax; счётчик — только под `rep`.
                kind = string.group(1)
                if kind != "lods":
                    st["edi"] = _UNKNOWN
                if kind in ("movs", "lods", "cmps"):
                    st["esi"] = _UNKNOWN
                if kind == "lods":
                    st["eax"] = _UNKNOWN
                if mnem.startswith("rep"):
                    st["ecx"] = _UNKNOWN
        elif mnem.startswith("set") and parts:
            reg = {"al": "eax", "bl": "ebx", "cl": "ecx", "dl": "edx"}.get(
                parts[0])
            if reg:
                st[reg] = _UNKNOWN
        elif mnem == "fnstsw":
            st["eax"] = _UNKNOWN
        # запись в часть регистра
        if parts and parts[0] in _SUB and mnem not in _NOWRITE:
            st[_SUB[parts[0]]] = _UNKNOWN
        merge(nxt, st)
    if len(answers) == 1:
        token = next(iter(answers))
        if isinstance(token, str) and token != "?":
            return token
    return None


# Ответ, прочитанный оригиналом, ещё не использован. `mov ecx,eax` перед
# вызовом, который ecx не читает (0x007358EC: `0x0079A150` первой же
# инструкцией кладёт в ecx свою глобаль), разбор живости зовёт чтением eax —
# и прав: для него всякое упоминание регистра есть чтение. Здесь ответ
# прослеживается: чистая пересылка в регистр несёт его дальше, а
# использованием считается всё остальное — запись в память, сравнение,
# арифметика, аргумент вызванной, которая этот регистр читает, переход
# наружу. `ret` использованием не считается, как и в разборе живости: ответ
# вызывающему спрашивает `retval`.

_CARRY = ("mov", "movzx", "movsx")
_WHOLE = ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp")
_FRAME = re.compile(r"^(?:[A-Z]+ PTR )?\[ebp-(0x[0-9a-f]+)\]$")
_IMM = re.compile(r"^(?:0x[0-9a-f]+|\d+)$")


def _slot(operand: str) -> str | None:
    m = _FRAME.match(operand)
    return f"[ebp-{m.group(1)}]" if m else None


_EXPOSED: dict = {}


def _exposed_depth(analysis, inside: int, end: int) -> int:
    """Самый глубокий слот `[ebp-N]`, чей адрес тело берёт через `lea`."""
    key = (id(analysis), inside)
    if key in _EXPOSED:
        return _EXPOSED[key]
    order = getattr(analysis, "_replies_order", None)
    if order is None:
        order = sorted(analysis.insns)
        analysis._replies_order = order
    import bisect
    lo = bisect.bisect_left(order, inside)
    hi = bisect.bisect_left(order, end)
    depth = 0
    for addr in order[lo:hi]:
        insn = analysis.insns[addr]
        if insn.mnem == "lea":
            m = re.search(r"\[ebp-(0x[0-9a-f]+)\]", insn.ops or "")
            if m:
                depth = max(depth, int(m.group(1), 16))
    _EXPOSED[key] = depth
    return depth


def answer_used(analysis, va: int) -> bool:
    """Использует ли оригинал eax, взятый на адресе `va` (сразу за `call`).

    Кроме регистров ответ несут слоты кадра `[ebp-N]`: обфускация защиты
    (`0x005AC310` у тринадцати `protect::Apply`) кладёт его в локальную и
    затирает на пути, который выбирает константный флаг — `mov eax,1; test
    eax,eax; je` не переходит никогда. Поэтому известны и константы
    регистров, и флаг нуля после `xor r,r`, `test`/`cmp` над константой.
    """
    from . import livein as liveinmod

    inside = analysis._owner_of(va)
    end = analysis._end_of(va)
    if end is None:
        return True
    # Слоты кадра, чей адрес тело берёт (`lea r,[ebp-N]`): их может прочесть
    # вызванная. Слот ниже самого глубокого такого адреса — часть массива
    # под ним; слот выше всех — ничей, кроме тела.
    exposed = _exposed_depth(analysis, inside, end)

    def reachable_by_callee(slot: str) -> bool:
        return int(slot[5:-1], 16) <= exposed

    start = (va, frozenset({"eax"}), frozenset(), None)
    work = [start]
    seen: set = set()
    steps = 0
    while work:
        state = work.pop()
        at, tainted, consts, zf = state
        if not tainted:
            continue
        if state in seen:
            continue
        seen.add(state)
        steps += 1
        if steps > 4000 or at >= end:
            return True
        insn = analysis.insns.get(at)
        if insn is None:
            return True
        mnem = insn.mnem
        parts = liveinmod._operands(insn.ops)
        reads = analysis._reads(mnem, insn.ops, parts)
        writes = analysis._writes(mnem, parts)
        known = dict(consts)
        for reg in writes:
            known.pop(reg, None)
        if mnem.startswith("ret"):
            continue
        if mnem == "call":
            target = _branch(insn.ops or "")
            if target is None:
                wanted = {"eax", "ecx", "edx"}
            else:
                wanted = set(analysis.of(analysis._owner_of(target), 1))
            if tainted & (wanted | reads) or any(
                    t.startswith("[") and reachable_by_callee(t)
                    for t in tainted):
                return True
            for reg in ("eax", "ecx", "edx"):
                known.pop(reg, None)
            work.append((insn.end, tainted - {"eax", "ecx", "edx"},
                         frozenset(known.items()), None))
            continue
        dest = parts[0] if parts else ""
        source = parts[1] if len(parts) > 1 else ""
        slot_src = _slot(source) if mnem in _CARRY else None
        slot_dst = _slot(dest)
        hit = tainted & reads
        if slot_src is not None and slot_src in tainted and dest in _WHOLE:
            work.append((insn.end, (tainted - writes) | {dest},
                         frozenset(known.items()), zf))
            continue
        if any(t.startswith("[") and t in (insn.ops or "") for t in tainted) \
                and slot_dst is None:
            return True
        if hit:
            if mnem in _CARRY and dest in _WHOLE:
                work.append((insn.end, (tainted - writes) | {dest},
                             frozenset(known.items()), zf))
                continue
            if mnem == "mov" and slot_dst is not None and source in hit:
                work.append((insn.end, tainted | {slot_dst},
                             frozenset(known.items()), zf))
                continue
            return True
        after = set(tainted - writes)
        if mnem == "mov" and slot_dst is not None:
            after.discard(slot_dst)
        # константы и флаг нуля
        new_zf = zf if mnem.startswith("j") or mnem in _CARRY \
            or mnem in ("lea", "push", "pop", "nop") else None
        if mnem == "xor" and len(parts) == 2 and parts[0] == parts[1] \
                and dest in _WHOLE:
            known[dest] = 0
            new_zf = True
        elif mnem == "mov" and dest in _WHOLE and _IMM.match(source):
            known[dest] = int(source, 0)
        elif mnem == "test" and len(parts) == 2 and parts[0] == parts[1] \
                and parts[0] in consts_dict(consts):
            new_zf = consts_dict(consts)[parts[0]] == 0
        elif mnem == "cmp" and dest in consts_dict(consts) \
                and _IMM.match(source):
            new_zf = consts_dict(consts)[dest] == int(source, 0)
        state_consts = frozenset(known.items())
        if mnem == "jmp" or mnem.startswith("j") or mnem.startswith("loop"):
            target = _branch(insn.ops or "")
            if target is None or not (inside <= target < end):
                return True
            after_f = frozenset(after)
            if mnem in ("je", "jz") and zf is not None:
                work.append((target if zf else insn.end, after_f,
                             state_consts, None))
                continue
            if mnem in ("jne", "jnz") and zf is not None:
                work.append((insn.end if zf else target, after_f,
                             state_consts, None))
                continue
            work.append((target, after_f, state_consts, None))
            if mnem != "jmp":
                work.append((insn.end, after_f, state_consts, None))
            continue
        if mnem in ("int3", "hlt", "ud2"):
            continue
        work.append((insn.end, frozenset(after), state_consts, new_zf))
    return False


def consts_dict(consts) -> dict:
    return dict(consts)

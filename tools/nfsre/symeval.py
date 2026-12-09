"""Крошечный символьный вычислитель ответа прямолинейной функции.

Считает, что кладёт функция в eax, как выражение от входных регистров и
памяти. Нужен, чтобы сравнивать ответ оригинала с ответом нашей подмены на
одном языке: полярность тернарника видна именно в этом выражении.

Разбирает только то, что встречается у выбора из двух значений: пересылки,
сравнения, setcc, sbb/neg, and/or/xor и один ромб на условном переходе.
Всё остальное честно объявляется неразобранным.
"""
import re
import time

REGS8 = {"al": "eax", "bl": "ebx", "cl": "ecx", "dl": "edx",
         "ah": "eax", "bh": "ebx", "ch": "ecx", "dh": "edx"}
REGS16 = {"ax": "eax", "bx": "ebx", "cx": "ecx", "dx": "edx",
          "si": "esi", "di": "edi"}
REGS32 = {"eax", "ebx", "ecx", "edx", "esi", "edi", "ebp", "esp"}

class Unsupported(Exception):
    pass


# Читатель неизменяемых данных игры: адрес и размер -> вещественное число.
# Оригинал держит нули и единицы в `.rdata` и грузит их оттуда, а GCC пишет
# `fldz`. Без подстановки это разные тексты и мнимое расхождение.
RODATA = None


def set_rodata(reader):
    global RODATA
    RODATA = reader

def _canon_addr(addr):
    """Адрес слота, приведённый к общему виду.

    `exprnorm` ввозит отсюда `show`, поэтому ввозится он на месте, а не
    в шапке. Что привести не вышло -- остаётся как есть: ключ, отличающийся
    от чужого, честнее ключа, свалившего разбор.
    """
    from . import exprnorm
    try:
        return exprnorm.simp(addr)
    except Exception:
        return addr


def show(e):
    if not isinstance(e, tuple):
        return str(e)
    k = e[0]
    if k == "imm":
        v = e[1] & 0xffffffff
        return hex(v) if v >= 10 else str(v)
    if k == "in":
        return e[1]
    if k == "fimm":
        return repr(e[1])
    if k == "load":
        return f"[{show(e[2])}:{e[1]}]"
    if k == "sel":
        return f"({show(e[1])} ? {show(e[2])} : {show(e[3])})"
    if k == "cond":
        return f"{show(e[2])} {e[1]} {show(e[3])}"
    if k == "inset":
        return f"{show(e[1])} in {{{','.join(hex(v) for v in e[2])}}}"
    if k == "call":
        return f"вызов{show(e[1])}({', '.join(show(x) for x in e[2:])})"
    if k == "clobber":
        return f"после{show(e[1])}.{show(e[2])}.{e[3]}"
    return "(" + e[0] + " " + " ".join(show(x) for x in e[1:]) + ")"

def imm(v):
    """Все числа держим одной шириной: 0xfffffffc и -4 -- одно число."""
    return ("imm", v & 0xffffffff)

# --- разбор операндов ------------------------------------------------------
MEM = re.compile(r"^(?:(BYTE|WORD|DWORD|QWORD)\s+PTR\s+)?"
                 r"(?:(\w+):)?\[(.*)\]$")
ABS = re.compile(r"^(?:(?:BYTE|WORD|DWORD|QWORD)\s+PTR\s+)?(ds):(0x[0-9a-fA-F]+)$")
NUM = re.compile(r"^[-+]?(?:0x[0-9a-fA-F]+|\d+)$")

def parse_num(t):
    t = t.strip()
    if not NUM.match(t):
        return None
    return int(t, 16) if t.lower().startswith(("0x", "-0x", "+0x")) else int(t, 0)

def fold_add(e):
    """Свести сумму к «база + одно число»: адреса должны совпадать текстом."""
    total = 0
    parts = []
    stack = [e]
    while stack:
        x = stack.pop()
        if isinstance(x, tuple) and x[0] == "add":
            stack.extend(x[1:])
        elif isinstance(x, tuple) and x[0] == "imm":
            total += x[1]
        else:
            parts.append(x)
    parts.sort(key=show)
    out = None
    for p in parts:
        out = p if out is None else ("add", out, p)
    if total:
        out = imm(total) if out is None else ("add", out, imm(total))
    return out if out is not None else imm(0)


class Machine:
    def __init__(self):
        self.hint = None
        self.reg = {r: ("in", r) for r in REGS32}
        self.flags = None       # ("cmp", a, b) | ("test", a, b) | ("fcmp", a, b)
        self.mem = {}
        self.st = []            # стек сопроцессора, st(0) -- последний
        self.written = {}       # что функция положила в память: ключ -> (адрес, размер, значение)
        self.calls = 0          # сколько вызовов уже сделано на этом пути

    def fork(self):
        """Копия состояния для второй ветви.

        Раньше здесь стояла глубокая копия, и это было и медленно, и дорого
        по последствиям. Всё, что машина держит, -- либо число, либо кортеж
        выражения, а кортеж неизменяем: ни одна инструкция не правит узел
        на месте, она кладёт на его место новый. Значит достаточно скопировать
        сами словари и список, а рекурсивно обходить дерево выражения незачем.

        Цена глубокой копии здесь не косметическая. Разбор ветвится на каждом
        условном переходе, и она обходила всё накопленное выражение заново на
        каждом ветвлении: на длинном теле это и есть тот «шаг на разросшемся
        выражении», из-за которого истекал бюджет времени, а тело уходило в
        неразобранные. Оттуда же брался `RecursionError` -- его поднимал не
        разбор, а сама копия, спускаясь по дереву выражения; полярность ловила
        его наравне с `Unsupported` именно поэтому.
        """
        other = Machine.__new__(Machine)
        other.hint = self.hint
        other.reg = dict(self.reg)
        other.flags = self.flags
        other.mem = dict(self.mem)
        other.st = list(self.st)
        other.written = dict(self.written)
        other.calls = self.calls
        return other

    def opsize(self, text):
        t = text.strip()
        if t.startswith("BYTE"):
            return 1
        if t.startswith("WORD"):
            return 2
        if t.split()[0] in REGS8 or t in REGS8:
            return 1
        if t in REGS16:
            return 2
        # Без префикса `PTR` ширину задаёт второй операнд: у
        # `mov al,ds:0x90d9ec` читается байт, а не слово. Отсюда шло
        # одиннадцать расхождений вида `[0x90d9ec:4]` против `[0x90d9ec:1]`
        # -- наша сторона читала верно, ошибался разбор оригинала.
        return self.hint or 4

    def addr(self, inner):
        # base [+ index*scale] [+ disp]
        e = None
        for part in re.split(r"(?=[+-])", inner):
            part = part.strip()
            if not part:
                continue
            sign = -1 if part.startswith("-") else 1
            part = part.lstrip("+-").strip()
            if "*" in part:
                reg, scale = [x.strip() for x in part.split("*", 1)]
                if reg == "eiz":
                    continue
                if reg not in REGS32:
                    raise Unsupported("индекс " + part)
                n = parse_num(scale)
                if n is None:
                    raise Unsupported("шкала " + scale)
                term = ("mul", self.reg[reg], imm(n))
                e = term if e is None else ("add", e, term)
                continue
            n = parse_num(part)
            if n is not None:
                term = imm(sign * n)
            elif part in REGS32:
                term = self.reg[part]
                if sign < 0:
                    raise Unsupported("вычитание регистра в адресе")
            else:
                raise Unsupported("операнд адреса " + part)
            e = term if e is None else ("add", e, term)
        return fold_add(e)

    def read(self, text):
        t = text.strip()
        if t.startswith("fs:") or " fs:" in t:
            # Блок нити: MSVC читает оттуда голову цепочки SEH в прологе
            # каждой функции с `try`. Значение непрозрачно и одинаково у
            # обеих сторон -- сравнивать в нём нечего.
            return ("in", "fs")
        key = None
        n = parse_num(t)
        if n is not None:
            return imm(n)
        if t in REGS32:
            return self.reg[t]
        if t in REGS8:
            # ah/ch/dh/bh -- это биты 8..15, а не младший байт
            base = self.reg[REGS8[t]]
            if t.endswith("h"):
                return ("byte", ("shr", base, imm(8)), t)
            return ("byte", base, t)
        if t in REGS16:
            return ("word", self.reg[REGS16[t]])
        m = MEM.match(t)
        if m:
            if m.group(2) not in (None, "ds"):
                raise Unsupported("сегментный префикс")
            e = ("load", self.opsize(t), self.addr(m.group(3)))
            return self.mem.get(show(e), e)
        m = ABS.match(t)
        if m:
            e = ("load", self.opsize(t), imm(int(m.group(2), 16)))
            return self.mem.get(show(e), e)
        raise Unsupported("операнд " + t)

    def write(self, text, value):
        t = text.strip()
        if t.startswith("fs:") or " fs:" in t:
            return          # запись в блок нити -- это SEH, не игра
        if t in REGS32:
            self.reg[t] = value
            return
        if t in REGS8:
            if t.endswith("h"):
                raise Unsupported("запись в старший байт " + t)
            self.reg[REGS8[t]] = ("setbyte", self.reg[REGS8[t]], value)
            return
        if t in REGS16:
            self.reg[REGS16[t]] = ("setword", self.reg[REGS16[t]], value)
            return
        m = MEM.match(t)
        if m:
            self.store(self.addr(m.group(3)), self.opsize(t), value)
            return
        m = ABS.match(t)
        if m:
            self.store(imm(int(m.group(2), 16)), self.opsize(t), value)
            return
        raise Unsupported("назначение " + t)

    def store(self, addr, size, value):
        slot = ("load", size, addr)
        self.mem[show(slot)] = value
        self.written[show(slot)] = (addr, size, value)

CC = {"e": "==", "z": "==", "ne": "!=", "nz": "!=",
      "l": "<s", "nge": "<s", "ge": ">=s", "nl": ">=s",
      "g": ">s", "nle": ">s", "le": "<=s", "ng": "<=s",
      "b": "<u", "nae": "<u", "c": "<u", "ae": ">=u", "nb": ">=u", "nc": ">=u",
      "a": ">u", "nbe": ">u", "be": "<=u", "na": "<=u",
      "s": "neg", "ns": "nonneg", "p": "par", "np": "npar"}

NEG = {"==": "!=", "!=": "==", "<s": ">=s", ">=s": "<s", ">s": "<=s",
       "<=s": ">s", "<u": ">=u", ">=u": "<u", ">u": "<=u", "<=u": ">u",
       "neg": "nonneg", "nonneg": "neg", "par": "npar", "npar": "par",
       # Несравнимость из ответов выброшена (см. _fpu_condition), поэтому
       # исходов ровно три и дополнение каждого отношения -- тоже отношение.
       # Печатать `!>=f` там, где есть `<f`, значит развести одно и то же
       # условие по двум разным именам и получить ложное расхождение.
       "<f": ">=f", ">=f": "<f", ">f": "<=f", "<=f": ">f",
       "==f": "<>f", "<>f": "==f", "?f": "!?f", "!?f": "?f"}

def condition(flags, cc):
    if flags is None:
        raise Unsupported("условие без сравнения")
    op = CC.get(cc)
    if op is None:
        raise Unsupported("условие " + cc)
    kind, a, b = flags[0], flags[1], flags[2]
    if kind in ("fcmp", "fsw"):
        # Исход сравнения -- одно из четырёх: меньше, больше, равно, несравнимы.
        # Каждая проверка флагов оставляет своё подмножество исходов, и по нему
        # уже собирается условие. Считать «маска -> отношение» нельзя: у
        # `test ah,0x44` смысл несут не биты, а их чётность.
        outcomes = _fpu_outcomes(flags, cc)
        return _fpu_condition(outcomes, a, b)
    if kind == "neg":
        if op in ("<u", "!="):
            return ("cond", "!=", a, imm(0))
        if op in (">=u", "=="):
            return ("cond", "==", a, imm(0))
        raise Unsupported("условие " + cc + " после neg")
    if kind == "test":
        if a == b:
            return ("cond", op, a, imm(0))
        return ("cond", op, ("and", a, b), imm(0))
    if kind == "incdec":
        # inc и dec ставят знак, ноль и переполнение, а перенос не трогают:
        # после них он тот же, что был до. Модель хранит один источник флагов
        # на все условия, поэтому беззнаковое сравнение здесь ответить нечем --
        # честнее объявить тело неразобранным, чем ответить знаком.
        if op in ("<u", ">=u", ">u", "<=u"):
            raise Unsupported("перенос после inc/dec")
        return ("cond", op, a, b)
    return ("cond", op, a, b)

def negate(c):
    return ("cond", NEG[c[1]], c[2], c[3])


# Биты слова состояния: C0 -- «меньше», C2 -- «несравнимы», C3 -- «равно».
_C = {"lt": 0x01, "gt": 0x00, "eq": 0x40, "un": 0x45}
_ALL = ("lt", "gt", "eq", "un")


def _fpu_outcomes(flags, cc):
    """Какие исходы сравнения проходят эту проверку флагов."""
    kind = flags[0]
    keep = set()
    for o in _ALL:
        if kind == "fsw":
            bits = _C[o] & flags[3]
            zf = bits == 0
            pf = bin(bits & 0xff).count("1") % 2 == 0
            cf = sf = False
        else:                       # fcomi/fucomi кладут исход прямо во флаги
            cf = o in ("lt", "un")
            zf = o in ("eq", "un")
            pf = o == "un"
            sf = False
        table = {"e": zf, "z": zf, "ne": not zf, "nz": not zf,
                 "p": pf, "pe": pf, "np": not pf, "po": not pf,
                 "b": cf, "c": cf, "nae": cf,
                 "ae": not cf, "nb": not cf, "nc": not cf,
                 "a": not cf and not zf, "nbe": not cf and not zf,
                 "be": cf or zf, "na": cf or zf,
                 "s": sf, "ns": not sf}
        if cc not in table:
            raise Unsupported("условие " + cc + " после сравнения вещественных")
        if table[cc]:
            keep.add(o)
    return keep


_FPU_ATOM = {
    frozenset({"lt"}): "<f", frozenset({"gt"}): ">f",
    frozenset({"eq"}): "==f", frozenset({"un"}): "?f",
    frozenset({"lt", "eq"}): "<=f", frozenset({"gt", "eq"}): ">=f",
    frozenset({"lt", "gt"}): "<>f", frozenset({"lt", "gt", "eq"}): "!?f",
    frozenset({"gt", "un"}): "!<=f", frozenset({"lt", "un"}): "!>=f",
    frozenset({"eq", "un"}): "!<>f", frozenset({"gt", "eq", "un"}): "!<f",
    frozenset({"lt", "eq", "un"}): "!>f", frozenset({"lt", "gt", "un"}): "!=f",
}


def _fpu_condition(outcomes, a, b):
    # Несравнимость (NaN) из ответа выбрасывается намеренно. MSVC ветвился по
    # `fnstsw`, GCC берёт `fucomi`, и на NaN они расходятся всегда и везде;
    # оставь это в сравнении -- и настоящая инверсия утонет в этом шуме.
    key = frozenset(outcomes)
    if key != frozenset({"un"}):
        key = key - {"un"}
    if not key:
        # Осталась одна несравнимость -- по нашему уговору это «никогда».
        return ("cond", "==", imm(0), imm(1))
    if key == frozenset({"un"}):
        return ("cond", "==", imm(0), imm(1))
    if key == frozenset({"lt", "gt", "eq"}) or key == frozenset(_ALL):
        return ("cond", "==", imm(0), imm(0))
    if key not in _FPU_ATOM:
        raise Unsupported("исходы " + ",".join(sorted(key)))
    return ("cond", _FPU_ATOM[key], a, b)

# --- сопроцессор -----------------------------------------------------------
FPU = {"fld", "fld1", "fldz", "fild", "fstp", "fst", "fistp", "fxch",
       "fcmovb", "fcmovbe", "fcmove", "fcmovnb", "fcmovnbe", "fcmovne",
       "fcmovu", "fcmovnu", "fiadd", "fisub", "fimul", "fidiv",
       "fadd", "faddp", "fsub", "fsubp", "fsubr", "fsubrp", "fmul", "fmulp",
       "fdiv", "fdivp", "fdivr", "fdivrp", "fchs", "fabs", "fsqrt",
       "fcom", "fcomp", "fcompp", "fucom", "fucomp", "fucompp",
       "fcomi", "fcomip", "fucomi", "fucomip", "fnstsw", "fstsw",
       "fnstcw", "fldcw", "fwait", "fnclex", "frndint", "ftst"}

ST = re.compile(r"^st\(?(\d)?\)?$")


def fpu(m, mnem, args):
    # Стек сопроцессора здесь моделируется, а не эмулируется: путь, на котором
    # разбор до него не дошёл (вход в середину цикла, ветвь после `fnstsw` без
    # своего `fld`), оставляет его короче, чем требует инструкция. Такой путь
    # честно объявляется неразобранным, а не роняет весь прогон.
    try:
        return _fpu(m, mnem, args)
    except IndexError:
        raise Unsupported(mnem + " на пустом стеке сопроцессора")


def _fpu(m, mnem, args):
    def slot(text):
        g = ST.match(text.strip())
        if g is None:
            return None
        return int(g.group(1) or 0)

    def get(text):
        i = slot(text)
        if i is not None:
            if i >= len(m.st):
                raise Unsupported("пустой " + text)
            return m.st[-1 - i]
        value = m.read(text)
        if RODATA is not None and isinstance(value, tuple) \
                and value[0] == "load" and value[2][0] == "imm":
            known = RODATA(value[2][1], value[1])
            if known is not None:
                return ("fimm", known)
        return value

    if mnem in ("fnstcw", "fldcw", "fwait", "fnclex"):
        return
    if mnem.startswith("fcmov"):
        if m.flags is None or m.flags[0] != "fcmp":
            raise Unsupported(mnem + " без сравнения")
        c = condition(m.flags, mnem[5:])
        m.st[-1] = ("sel", c, get(args[-1]), m.st[-1])
        return
    if mnem in ("fiadd", "fisub", "fimul", "fidiv"):
        m.st[-1] = ("f" + mnem[2:], m.st[-1], ("sint", m.read(args[0])))
        return
    if mnem == "fld":
        m.st.append(get(args[0]))
    elif mnem == "fld1":
        m.st.append(("fimm", 1.0))
    elif mnem == "fldz":
        m.st.append(("fimm", 0.0))
    elif mnem == "fild":
        m.st.append(("sint", m.read(args[0])))
    elif mnem in ("fstp", "fst", "fistp"):
        if not m.st:
            raise Unsupported(mnem + " с пустого стека")
        value = m.st[-1]
        i = slot(args[0])
        if i is not None:
            m.st[-1 - i] = value
        else:
            m.write(args[0], ("int", value) if mnem == "fistp" else value)
        if mnem != "fst":
            m.st.pop()
    elif mnem == "fxch":
        i = slot(args[0]) if args else 1
        if i is None or i >= len(m.st):
            raise Unsupported("fxch " + str(args))
        m.st[-1], m.st[-1 - i] = m.st[-1 - i], m.st[-1]
    elif mnem == "fchs":
        m.st[-1] = ("fneg", m.st[-1])
    elif mnem == "fabs":
        m.st[-1] = ("fabs", m.st[-1])
    elif mnem == "fsqrt":
        m.st[-1] = ("fsqrt", m.st[-1])
    elif mnem in ("fcom", "fcomp", "fucom", "fucomp"):
        other = get(args[0]) if args else m.st[-2]
        m.reg["eax"] = ("fsw", m.st[-1], other)
        m.flags = ("fcmp", m.st[-1], other)
        if mnem.endswith("p"):
            m.st.pop()
    elif mnem in ("fcompp", "fucompp"):
        m.reg["eax"] = ("fsw", m.st[-1], m.st[-2])
        m.flags = ("fcmp", m.st[-1], m.st[-2])
        m.st.pop(); m.st.pop()
    elif mnem in ("fcomi", "fcomip", "fucomi", "fucomip"):
        other = get(args[-1])
        m.flags = ("fcmp", m.st[-1], other)
        if mnem.endswith("p"):
            m.st.pop()
    elif mnem in ("fnstsw", "fstsw"):
        if m.flags is not None and m.flags[0] == "fcmp":
            m.reg["eax"] = ("fsw", m.flags[1], m.flags[2])
        elif not (isinstance(m.reg["eax"], tuple) and m.reg["eax"][0] == "fsw"):
            raise Unsupported("fnstsw без сравнения")
    elif mnem == "ftst":
        m.reg["eax"] = ("fsw", m.st[-1], imm(0))
        m.flags = ("fcmp", m.st[-1], imm(0))
    elif mnem == "frndint":
        m.st[-1] = ("fround", m.st[-1])
    else:
        base = mnem[1:].rstrip("p")            # add, sub, subr, mul, div, divr
        pop = mnem.endswith("p")
        if len(args) == 2:
            a, b = args[0].strip(), args[1].strip()
            ia, ib = slot(a), slot(b)
            left = get(a)
            right = get(b)
            value = ("f" + base, left, right)
            if ia is not None:
                m.st[-1 - ia] = value
            else:
                raise Unsupported(mnem + " в память")
        else:
            value = ("f" + base, m.st[-1], get(args[0]))
            m.st[-1] = value
        if pop:
            m.st.pop()


def _stack_slot(addr):
    """Адрес считается стековым, если его база -- входной esp."""
    stack = [addr]
    while stack:
        x = stack.pop()
        if isinstance(x, tuple):
            if x[0] == "in" and x[1] in ("esp", "ebp"):
                return True
            stack.extend(y for y in x[1:] if isinstance(y, tuple))
    return False


# Сколько времени разрешено потратить на одно тело, считая все его пути.
# Ни глубина, ни число путей мерой не годятся: у длинного линейного тела путь
# один, а выражение на нём растёт, и каждое следующее упрощение стоит дороже
# предыдущего. Считать шаги тоже мало — дорог не шаг, а шаг на разросшемся
# выражении. Без предела по времени `--all` шёл не «часами», как обещано,
# а сутками: первые 3 700 адресов из 22 091 проходили за три минуты,
# следующие сто — за семь, а дальше разбор вставал на одном теле.
_TIME_BUDGET = 5.0


def run(insns, limit=17):
    """[(условия пути, ответ в eax)] для каждого пути до ret.

    insns -- [(адрес, мнемоника, операнды)] одной функции.
    """
    index = {a: k for k, (a, _, _) in enumerate(insns)}
    out = []
    deadline = time.monotonic() + _TIME_BUDGET

    def step(k, m, conds, depth, seen):
        if depth > limit:
            raise Unsupported("слишком много ветвей")
        if time.monotonic() > deadline:
            raise Unsupported("исчерпан бюджет времени")
        if len(out) > 256:
            # Глубина -- плохая мера: ветки бывают вложены, а бывают подряд.
            # Считаем сами пути, иначе разбор уходит в минуты на десятке
            # функций и не возвращается.
            raise Unsupported("слишком много путей")
        while True:
            if k >= len(insns):
                raise Unsupported("вышли за тело")
            addr, mnem, ops = insns[k]
            if (addr, len(conds)) in seen:
                raise Unsupported("цикл")
            seen = seen | {(addr, len(conds))}
            if time.monotonic() > deadline:
                raise Unsupported("исчерпан бюджет времени")
            args = [o.strip() for o in ops.split(",")] if ops else []
            # Ширина инструкции, выведенная из её регистровых операндов:
            # операнд памяти без `PTR` берёт её у соседа.
            m.hint = None
            for _a in args:
                if _a in REGS8:
                    m.hint = 1
                elif _a in REGS16:
                    m.hint = 2
                elif _a in REGS32:
                    m.hint = 4
            if mnem == "ret":
                state = {"eax": m.reg["eax"]}
                if m.st:
                    state["st0"] = m.st[-1]
                for key, (addr, size, value) in m.written.items():
                    if _stack_slot(addr):
                        continue
                    # Адрес слота приводится тем же, чем приводится значение.
                    # Без этого сам ключ несёт форму записи: MSVC маскирует
                    # до сдвига (`(x&3)<<4`), GCC после (`(x<<4)&0x30`), и
                    # один и тот же байт становился двумя разными слотами --
                    # «пишем только мы» с одной стороны и «пишет только
                    # оригинал» с другой. Так `FormatNumberRotating_724490`
                    # давала пять расхождений там, где записи совпадают.
                    addr = _canon_addr(addr)
                    key = show(("load", size, addr))
                    state["память " + key] = value
                    # Чем был слот до записи. Нужно там, где одна сторона
                    # пишет безусловно, а другая -- только в одной ветке:
                    # «прежнее» и чтение по тому же адресу -- одно значение,
                    # и без этого равные записи расходятся по имени.
                    ORIGIN["память " + key] = ("load", size, addr)
                out.append((conds, state))
                return
            elif mnem == "nop":
                # Многобайтный `nop` GCC пишет как `lea esi,cs:[esi+eiz*1+0x0]`,
                # и особого случая ему не нужно: `addr` знает `eiz`, а обычный
                # разбор `lea` сворачивает такую запись в сам регистр. Пока
                # условие спрашивало только про приёмник, оно глотало всякий
                # `lea` в esi -- 14 281 инструкцию в одном нашем модуле, -- и
                # значение регистра после них разбор считал прежним.
                pass
            elif mnem in ("cdq", "cltd"):
                # Знак eax, растянутый на edx: MSVC ставит его перед `idiv`
                # и перед знаковым сравнением 64-битных.
                m.reg["edx"] = ("sar", m.reg["eax"], imm(31))
            elif mnem in ("cwd", "cwtd"):
                m.reg["edx"] = ("sar", ("word", m.reg["eax"]), imm(15))
            elif mnem in ("cbw", "cwde", "cwtl"):
                m.reg["eax"] = ("sx", ("word", m.reg["eax"]))
            elif mnem == "leave":
                m.reg["esp"] = m.reg["ebp"]
                m.reg["ebp"] = m.mem.get(show(("load", 4, m.reg["esp"])),
                                         ("load", 4, m.reg["esp"]))
                m.reg["esp"] = fold_add(("add", m.reg["esp"], imm(4)))
            elif mnem == "mov":
                m.write(args[0], m.read(args[1]))
            elif mnem in ("movzx", "movsx"):
                v = m.read(args[1])
                m.write(args[0], ("zx" if mnem == "movzx" else "sx", v))
            elif mnem == "lea":
                mm = MEM.match(args[1].strip())
                if not mm:
                    raise Unsupported("lea " + args[1])
                m.write(args[0], m.addr(mm.group(3)))
            elif mnem == "xor" and len(args) == 2 and args[0] == args[1]:
                m.write(args[0], imm(0))
                m.flags = ("cmp", imm(0), imm(0))
            elif mnem in ("add", "sub", "and", "or", "xor"):
                a, bb = m.read(args[0]), m.read(args[1])
                if a[0] == "imm" and bb[0] == "imm":
                    v = {"add": a[1] + bb[1], "sub": a[1] - bb[1],
                         "and": a[1] & bb[1], "or": a[1] | bb[1],
                         "xor": a[1] ^ bb[1]}[mnem]
                    r = imm(v)
                elif mnem == "sub" and bb[0] == "imm":
                    # Вычитание числа -- это сложение с отрицательным, и
                    # писать его надо так же, иначе два обращения к одному
                    # слоту кадра получают разные ключи: `sub esp,8` и потом
                    # `+4` даёт `(add (sub esp 8) 4)`, а запись по тому же
                    # месту -- `(add esp -4)`. `fold_add` сводит сумму к
                    # «база и одно число», а узел `sub` для неё непрозрачен,
                    # и слот не находится.
                    r = fold_add(("add", a, imm(-bb[1])))
                else:
                    r = (mnem, a, bb)
                m.write(args[0], r)
                m.flags = ("cmp", r, imm(0))
            elif mnem == "neg":
                a = m.read(args[0])
                m.write(args[0], imm(-a[1]) if a[0] == "imm" else ("neg", a))
                # CF после neg -- это «источник не ноль», а не знак результата
                m.flags = ("neg", a, a)
            elif mnem == "not":
                m.write(args[0], ("not", m.read(args[0])))
            elif mnem in ("inc", "dec"):
                a = m.read(args[0])
                r = ("add", a, imm(1 if mnem == "inc" else -1))
                m.write(args[0], r)
                # Флаг ставят и они. Пока этой строки не было, он оставался от
                # предыдущей инструкции, и `sub eax,edx; dec eax; jns` читался
                # как «жаловаться на знак разности», хотя спрашивают про знак
                # разности без единицы. `StepClamped_764690` выглядела из-за
                # этого расхождением: у оригинала выходило `d <s 0 ? 0 : d-1`,
                # у нас -- верное `d-1 <s 0 ? 0 : d-1`. Отдельный вид, а не
                # "cmp", потому что перенос inc и dec не трогают вовсе: он
                # остаётся от того, что стояло раньше, и ответить по нему
                # нельзя -- см. condition().
                m.flags = ("incdec", r, imm(0))
            elif mnem == "cmp":
                m.flags = ("cmp", m.read(args[0]), m.read(args[1]))
            elif mnem == "test":
                left = args[0].strip()
                if left in ("ah", "ax", "eax") and isinstance(m.reg["eax"], tuple) \
                        and m.reg["eax"][0] == "fsw":
                    mask = parse_num(args[1])
                    if mask is None:
                        raise Unsupported("маска fnstsw не число")
                    fsw = m.reg["eax"]
                    m.flags = ("fsw", fsw[1], fsw[2], mask)
                else:
                    m.flags = ("test", m.read(args[0]), m.read(args[1]))
            elif mnem == "sahf":
                if not (isinstance(m.reg["eax"], tuple)
                        and m.reg["eax"][0] == "fsw"):
                    raise Unsupported("sahf не после fnstsw")
                m.flags = ("fcmp", m.reg["eax"][1], m.reg["eax"][2])
            elif mnem == "sbb" and len(args) == 2 and args[0] == args[1]:
                # sbb r,r  ->  -CF; CF читается из последнего сравнения
                c = condition(m.flags, "b")
                m.write(args[0], ("sel", c, imm(-1), imm(0)))
            elif mnem.startswith("set"):
                c = condition(m.flags, mnem[3:])
                m.write(args[0], ("sel", c, imm(1), imm(0)))
            elif mnem.startswith("cmov"):
                c = condition(m.flags, mnem[4:])
                m.write(args[0], ("sel", c, m.read(args[1]), m.read(args[0])))
            elif mnem in FPU:
                fpu(m, mnem, args)
            elif mnem == "call":
                target = call_target(m, ops)
                if target in NORETURN:
                    return          # путь мёртв: за этим вызовом кода нет
                do_call(m, target)
            elif mnem == "push":
                m.reg["esp"] = fold_add(("add", m.reg["esp"], imm(-4)))
                m.mem[show(("load", 4, m.reg["esp"]))] = m.read(args[0])
            elif mnem == "pop":
                m.write(args[0], m.mem.get(show(("load", 4, m.reg["esp"])),
                                           ("load", 4, m.reg["esp"])))
                m.reg["esp"] = fold_add(("add", m.reg["esp"], imm(4)))
            elif mnem in ("idiv", "div") and len(args) == 1:
                # Делимое лежит в edx:eax целиком, поэтому в выражение идёт
                # пара, а не один eax: иначе две стороны, делящие одно и то
                # же, дали бы одинаковый текст при разных делимых.
                top = ("pair", m.reg["edx"], m.reg["eax"])
                what = m.read(args[0])
                sign = "s" if mnem == "idiv" else "u"
                m.reg["eax"] = ("div" + sign, top, what)
                m.reg["edx"] = ("mod" + sign, top, what)
                m.flags = None
            elif mnem in ("imul", "mul") and len(args) == 1:
                # Одноместная форма кладёт произведение в edx:eax, а не в свой
                # операнд. Без неё `imul ecx` писал ответ в ecx, edx оставался
                # входным, и деление на константу через магическое умножение
                # расходилось у двух компиляторов на пустом месте: MSVC берёт
                # знак у старшего слова, GCC -- у самого делимого.
                a, bb = m.reg["eax"], m.read(args[0])
                hi = "mulhi_s" if mnem == "imul" else "mulhi_u"
                m.reg["edx"] = (hi, a, bb)
                m.reg["eax"] = ("mul", a, bb)
                m.flags = None
            elif mnem in ("shl", "sal", "shr", "sar", "imul"):
                a = m.read(args[0])
                bb = m.read(args[1]) if len(args) > 1 else imm(1)
                if len(args) == 3:
                    a, bb = m.read(args[1]), m.read(args[2])
                if a[0] == "imm" and bb[0] == "imm":
                    v = {"shl": a[1] << bb[1], "sal": a[1] << bb[1],
                         "shr": a[1] >> bb[1], "sar": a[1] >> bb[1],
                         "imul": a[1] * bb[1]}[mnem]
                    r = imm(v)
                else:
                    r = (mnem, a, bb)
                m.write(args[0], r)
                m.flags = ("cmp", r, imm(0))
            elif mnem == "jmp":
                t = parse_num(ops)
                if t is not None and t not in index and t in BODIES:
                    # Хвостовой переход в чужое тело: MSVC так зовёт функцию,
                    # чей ответ отдаёт наружу без изменений. Считается вызовом
                    # с немедленным возвратом -- иначе разбор обрывался на ста
                    # восьми телах, и все они кончались именно так.
                    if t in NORETURN:
                        return
                    do_call(m, t)
                    state = {"eax": m.reg["eax"]}
                    if m.st:
                        state["st0"] = m.st[-1]
                    for key, (addr, size, value) in m.written.items():
                        if _stack_slot(addr):
                            continue
                        state["память " + key] = value
                        ORIGIN["память " + key] = ("load", size, addr)
                    out.append((conds, state))
                    return
                if t is None or t not in index:
                    raise Unsupported("переход " + str(ops))
                k = index[t]
                continue
            elif mnem.startswith("j"):
                c = condition(m.flags, mnem[1:])
                t = parse_num(ops)
                if t is None or t not in index:
                    raise Unsupported("условный переход наружу")
                step(index[t], m.fork(), conds + [c], depth + 1, seen)
                conds = conds + [negate(c)]
            else:
                raise Unsupported(mnem)
            k += 1

    step(0, Machine(), [], 0, frozenset())
    return out

def _tree(items):
    """Свернуть пути в дерево выбора по общим префиксам условий."""
    if all(not c for c, _ in items):
        vals = {show(v) for _, v in items}
        if len(vals) == 1:
            return items[0][1]
        raise Unsupported("расхождение без условия")
    head = next(c[0] for c, _ in items if c)
    yes = [(c[1:], v) for c, v in items if c and show(c[0]) == show(head)]
    no = [(c[1:] if c else c, v) for c, v in items
          if not c or show(c[0]) != show(head)]
    if not no:
        # Вторая ветвь этого условия мертва -- за ней стоял вызов, из
        # которого не возвращаются. Условие на ответ не влияет: спускаемся
        # в выжившую половину, а не объявляем разбор несостоявшимся.
        return _tree(yes)
    if not yes:
        raise Unsupported("пути не делятся")
    return ("sel", head, _tree(yes), _tree(no))


ORIGIN = {}

# Имя функции модуля -> адрес оригинала, который она подменяет. Заполняется
# снаружи: без него вызов по имени не свести с вызовом по адресу.
CALLMAP = {}


def set_callmap(mapping):
    CALLMAP.clear()
    CALLMAP.update(mapping)


# Адрес копии -> адрес канона её группы. MSVC 7.1 инстанцировал шаблоны в
# каждой единице трансляции заново и одинаковые тела не свёл, поэтому одна и
# та же функция лежит по нескольким адресам. Какую копию зовёт оригинал и
# какую наша подмена -- решил случай раскладки, а не смысл: `ArrayAt_467e90`
# у оригинала зовёт 0x452940, у нас -- байт в байт такую же 0x5dc8e0.
# Без приведения к канону это тридцать три мнимых расхождения.
TWINS = {}


def set_twins(mapping):
    TWINS.clear()
    TWINS.update(mapping)


# Адреса, откуда управление не возвращается: `throw`, `abort`, `_Xlen`.
# Разбор моделирует всякий `call` как возврат, и код за таким вызовом
# попадает в ответ, хотя исполняться ему нечем. У `Allocate_5d6610` за
# `call 0x5d6360` идёт `lea edi,[eax*8]`, и eax там -- остаток самого
# throw'а: двадцать шесть векторов расходились на этом, притом что проверку
# переполнения наша сторона делает как надо.
NORETURN = set()

# Начала известных тел. Хвостовой `jmp` считается вызовом только сюда: переход
# в середину чужого тела -- это разбитая граница, и делать вид, что там вызов,
# значило бы сравнивать выдумку.
BODIES = set()


def set_bodies(addrs):
    BODIES.clear()
    BODIES.update(addrs)


def set_noreturn(addrs):
    NORETURN.clear()
    NORETURN.update(addrs)


def call_target(m, ops):
    """Куда уходит `call`. Одним числом -- адресом оригинала."""
    ops = ops.strip()
    if ops.startswith("sym:"):
        name = ops[4:]
        if name not in CALLMAP:
            raise Unsupported("вызов не подменённого " + name)
        return CALLMAP[name]
    n = parse_num(ops)
    if n is not None:
        return n
    if ops in REGS32:
        v = m.reg[ops]
        if v[0] == "imm":
            # `mov $ADDR,%eax; call *%eax` -- так GCC зовёт оригинал по адресу.
            return v[1]
        raise Unsupported("вызов по регистру")
    inner = ABS.match(ops)
    if inner is not None:
        return int(inner.group(2), 16)
    raise Unsupported("цель вызова " + ops)


def do_call(m, target):
    """Вызов как непрозрачное значение от того, что мы сами ему передали.

    Что считает вызванная функция, разбор не знает и знать не должен: он
    сверяет не арифметику, а порядок и полярность ветвей. Достаточно, чтобы
    два одинаковых вызова с одинаковыми аргументами дали один и тот же текст,
    а разные -- разный.
    """
    # Берётся ровно один аргумент -- тот, что лежит по самому `esp`. Сколько
    # их на самом деле, разбор не знает: выше по стеку вперемешку лежат и
    # аргументы, и сохранённые регистры, и локальные слоты, и у MSVC с GCC
    # они лежат по-разному. Первый же слот у обоих один и тот же -- левый
    # аргумент, -- и его хватает, чтобы `f(a)` и `f(b)` не слились в одно.
    # `this` в ecx по той же причине не берётся: он есть не у всякого вызова,
    # а отличить thiscall от cdecl здесь не по чему.
    first = m.mem.get(show(("load", 4, m.reg["esp"])))
    if first is not None and first[0] == "in" \
            and first[1] in ("ebx", "esi", "edi", "ebp"):
        # По самому esp лежит не аргумент, а сохранённый в прологе регистр:
        # у этого вызова аргументов на стеке нет вовсе.
        first = None
    args = () if first is None else (first,)
    m.calls += 1
    answer = ("call", imm(TWINS.get(target, target))) + args
    # Вызванная функция могла записать куда угодно, кроме нашего же кадра:
    # он лежит выше её стека, и трогать его ей нечем. Всё остальное,
    # прочитанное раньше, придётся перечитать.
    m.mem = {k: v for k, v in m.mem.items() if _stack_slot(v) or "esp" in k
             or "ebp" in k}
    m.reg["eax"] = answer
    for r in ("ecx", "edx"):
        m.reg[r] = ("clobber", imm(target), imm(m.calls), r)
    m.flags = None
    return answer


def answer(insns, limit=14):
    """Ответ функции в eax как одно выражение (вложенные sel)."""
    paths = run(insns, limit)
    if not paths:
        raise Unsupported("нет ret")
    return _tree([(c, s["eax"]) for c, s in paths])


def answer_slots(insns, limit=17):
    """Все следы функции: ответ, вершина сопроцессора и записи в память."""
    ORIGIN.clear()
    paths = run(insns, limit)
    if not paths:
        raise Unsupported("нет ret")
    keys = set()
    for _, state in paths:
        keys |= set(state)
    out = {}
    for key in sorted(keys):
        items = [(c, s[key]) for c, s in paths if key in s]
        if len(items) != len(paths):
            # слот записан не на всех путях: на остальных он остаётся прежним
            before = ORIGIN.get(key, ("прежнее", key))
            items = [(c, s.get(key, before)) for c, s in paths]
        out[key] = _tree(items)
    return out


def simplify(e):
    """Свернуть цепочки байтовых пересылок: setcc/movzx -- это просто 0 или 1."""
    if not isinstance(e, tuple):
        return e
    k = e[0]
    e = (k,) + tuple(simplify(x) for x in e[1:])
    if k == "byte":
        inner = e[1]
        if isinstance(inner, tuple) and inner[0] == "setbyte":
            return inner[2]
        if isinstance(inner, tuple) and inner[0] == "imm":
            return ("imm", inner[1] & 0xff)
    if k in ("zx", "sx"):
        inner = e[1]
        if isinstance(inner, tuple) and inner[0] == "sel":
            return inner
        if isinstance(inner, tuple) and inner[0] == "imm":
            return inner
    if k == "and":
        a, b = e[1], e[2]
        if b == ("imm", 0xff) and isinstance(a, tuple) and a[0] == "sel":
            return a
        if a == ("imm", 0xff) and isinstance(b, tuple) and b[0] == "sel":
            return b
    if k == "sel":
        c, y, n = e[1], e[2], e[3]
        if show(y) == show(n):
            return y
        # (c ? 1 : 0) == 0  ->  !c    (свёртка не нужна, но полезна печати)
    if k == "cond":
        op, a, b = e[1], e[2], e[3]
        # (x ? 1 : 0) != 0  ->  x ;  == 0 -> !x
        if isinstance(a, tuple) and a[0] == "sel" and b == ("imm", 0) \
                and show(a[2]) == "1" and show(a[3]) == "0":
            if op == "!=":
                return a[1]
            if op == "==":
                return negate(a[1])
        if a[0] == "imm" and b[0] != "imm":
            flip = {"==": "==", "!=": "!=", "<s": ">s", ">s": "<s",
                    "<=s": ">=s", ">=s": "<=s", "<u": ">u", ">u": "<u",
                    "<=u": ">=u", ">=u": "<=u"}
            if op in flip:
                return ("cond", flip[op], b, a)
    return e


def value(insns, limit=6):
    return simplify(answer(insns, limit))

"""Форма косвенного вызова через слот таблицы: оригинал против нашего модуля.

У такого вызова нет ни имени, ни адреса, поэтому ни `make decls`, ни
`make livein` до него не достают: первая спрашивает соглашение по имени,
вторая -- по адресу. Ошибиться в нём можно двумя способами, и обе ошибки
молчат у всех двадцати пяти прочих проверок (см. docs/CHECKS.md, «Слот таблицы --
не адрес»). Первая -- **соглашение**: `Restart_82ff80` звала слот `+0x28`
объявленным `NFS_STDCALL` и объект не передавала вовсе, тогда как оригинал
на `0x0083023E` берёт владельца в ecx; за слотом стоит `0x0082B4A0`, чьё
первое же чтение -- `[ecx+0x10c]`. Вторая -- **глубина разыменования**:
`[[driver]+off]` там, где оригинал делает `mov eax,[esi]; push eax;
call [eax+0x34]`, то есть таблица плоская и лишнего шага нет.

Спрашивается здесь отношение между таблицей и объектом -- единственное, в чём
обе ошибки и состоят, -- и ответ даётся формой:

- `ecx`     -- таблица взята разыменованием того, что лежит в ecx:
               настоящая vtable, объект едет в ecx;
- `плоская` -- сама таблица и есть первый аргумент: плоская таблица
               указателей;
- `стек`    -- таблица взята разыменованием того, что ушло первым
               аргументом;
- `поле`    -- таблица взята из чужого места, объекта при вызове нет.

Сверяются наборы форм, а не позиции: порядок мест у двух компиляторов
совпадать не обязан. Сверяется то, что исполняется, -- оригинал из образа,
наша сторона из `objdump` собранного модуля.

Спрашивать про букву регистра при этом нельзя: MSVC держит `this` в ecx весь
кадр и пишет `mov eax,[ecx]`, а GCC перекладывает его в свой и пишет
`mov eax,[esi]`. Это одно и то же значение и разные тексты, и сравнение по
тексту дало 318 расхождений там, где их нет. Поэтому ниже сперва идёт
крошечный вычислитель значений, и область значений у него нарочно узкая --
ровно то, чем различаются формы: входное значение регистра, сложение с
числом, чтение слова по адресу и само число. Всё прочее -- неизвестное, и
неизвестное ни с чем не сходится.

Кадр при этом моделируется: без него выпадает всякое тело, берущее аргумент
со стека (432 из 1306), а `push eax` у MSVC и `mov DWORD PTR [esp],eax` у
GCC -- одно и то же действие и обязаны давать одно значение.
"""
import re
from pathlib import Path


REG = re.compile(r"^e[a-z]{2}$")
MEM = re.compile(r"^(?:(?:DWORD|BYTE|WORD)PTR)?\[(e[a-z]{2})"
                 r"(?:([+-])0x([0-9a-f]+))?\]$")
IMM = re.compile(r"^0x([0-9a-f]+)$")
GLOBAL = re.compile(r"^(?:(?:DWORD|BYTE|WORD)PTR)?ds:0x([0-9a-f]+)$")
WHOLE = {"al": "eax", "ah": "eax", "ax": "eax", "bl": "ebx", "bh": "ebx",
         "bx": "ebx", "cl": "ecx", "ch": "ecx", "cx": "ecx", "dl": "edx",
         "dh": "edx", "dx": "edx", "si": "esi", "di": "edi", "bp": "ebp"}
SCRATCH = ("eax", "ecx", "edx")
ALL = ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp")

UNK = ("?",)          # одно на всех: иначе слияние не сходится


def known(v):
    return v is not None and v != UNK


def _plus(v, n):
    if not known(v):
        return UNK
    if v[0] == "число":
        return ("число", (v[1] + n) & 0xffffffff)
    if v[0] == "плюс":
        n += v[2]
        v = v[1]
    # Смещение -- по модулю 2^32 и со знаком: `add ecx,0xffffffa0` у MSVC
    # и `[ecx-0x60]` -- одно значение (Unpack_672630, 0x00672634), а без
    # приведения первое читалось смещением +0xffffffa0 и форма «ecx»
    # становилась «стеком».
    n = ((n + 0x80000000) & 0xffffffff) - 0x80000000
    return v if n == 0 else ("плюс", v, n)


class State:
    """Регистры, глубина кадра и его слоты."""

    __slots__ = ("regs", "esp", "mem", "ep")

    def __init__(self, regs, esp, mem, ep=0):
        self.regs, self.esp, self.mem, self.ep = regs, esp, mem, ep

    def copy(self):
        return State(dict(self.regs), self.esp, dict(self.mem), self.ep)

    def key(self):
        return (tuple(sorted(self.regs.items())), self.esp, self.ep,
                tuple(sorted(self.mem.items(), key=repr)))

    def here(self):
        """Символ начала текущего отсчёта кадра."""
        return ("вход", f"esp{self.ep}")

    def merge(self, other):
        """Слияние путей: расходящееся становится неизвестным."""
        regs = {r: (self.regs.get(r) if self.regs.get(r) == other.regs.get(r)
                    else UNK) for r in ALL}
        same_frame = self.esp == other.esp and self.ep == other.ep
        esp = self.esp if same_frame else None
        mem = {}
        if same_frame:
            for k, v in self.mem.items():
                if other.mem.get(k) == v:
                    mem[k] = v
        return State(regs, esp, mem, self.ep if same_frame else self.ep)

    # -- адреса ------------------------------------------------------------

    def frame_key(self, reg, off):
        """Место в кадре как пара «отсчёт, смещение», или None.

        Отсчётов бывает два: `and esp,0xfffffff0` у MSVC 7.1 сдвигает
        вершину на неизвестное число, и после него `[esp+N]` и `[ebp+N]`
        считаются от РАЗНЫХ начал. Один счётчик на оба этого не выражает, и
        кадр у 0x006D71F0 терялся целиком вместе с первым аргументом.
        """
        if self.esp is None:
            return None
        if reg == "esp":
            return (self.ep, self.esp + off)
        base = self.regs.get(reg)
        if not known(base):
            return None
        core, delta = _core(base)
        if core[0] == "вход" and core[1].startswith("esp"):
            return (int(core[1][3:]), delta + off)
        return None

    def value(self, ops):
        s = ops.replace(" ", "")
        if REG.fullmatch(s):
            if s == "esp":
                return _plus(self.here(), self.esp) \
                    if self.esp is not None else UNK
            return self.regs.get(s, UNK)
        m = IMM.fullmatch(s)
        if m:
            return ("число", int(m.group(1), 16))
        m = GLOBAL.fullmatch(s)
        if m:
            return ("чтение", ("число", int(m.group(1), 16)), 0)
        m = MEM.fullmatch(s)
        if not m:
            return UNK
        off = int(m.group(3), 16) if m.group(3) else 0
        if m.group(2) == "-":
            off = -off
        key = self.frame_key(m.group(1), off)
        if key is not None:
            return self.mem.get(key, ("кадр", key))
        base = self.regs.get(m.group(1), UNK)
        return ("чтение", base, off) if known(base) else UNK

    def address(self, ops):
        """Значение адреса в скобках -- для `lea`."""
        s = ops.replace(" ", "")
        # `lea esi,cs:[esi+eiz*1+0x0]` -- многобайтовый nop выравнивания,
        # который GCC ставит перед головой цикла; eiz -- нулевой индекс,
        # сегмент на адрес не влияет. Не узнав его, разбор писал в esi
        # неизвестное и терял объект всех вызовов цикла: DoWheelForces_6ab2b0
        # и _6ad4f0 числились формой «поле» там, где у обеих сторон «ecx».
        s = re.sub(r"^[c-gs]s:", "", s).replace("+eiz*1", "")
        m = MEM.fullmatch(s)
        if not m:
            return UNK
        off = int(m.group(3), 16) if m.group(3) else 0
        if m.group(2) == "-":
            off = -off
        if m.group(1) == "esp":
            return _plus(self.here(), self.esp + off) \
                if self.esp is not None else UNK
        return _plus(self.regs.get(m.group(1), UNK), off)

    def store(self, ops, value):
        s = ops.replace(" ", "")
        m = MEM.fullmatch(s)
        if not m:
            return
        off = int(m.group(3), 16) if m.group(3) else 0
        if m.group(2) == "-":
            off = -off
        key = self.frame_key(m.group(1), off)
        if key is not None:
            self.mem[key] = value
            return
        # Запись мимо кадра кадра не трогает. К своим слотам компилятор
        # ходит от esp или ebp, а запись по указателю, которого он назвать не
        # может, в них не попадает: `mov DWORD PTR [esi+0x194],eax` у
        # 0x0083F465 пишет в только что выделенный блок, и esi там неизвестен
        # только потому, что его отдал аллокатор. Гашение по этому признаку
        # стирало первый аргумент у всякого тела, которое пишет в свой
        # объект между `push` и вызовом.
        return


_DIRECT = re.compile(r"^(?:0x)?([0-9a-f]+)\b")


def _compensations(insns):
    """Индексы `sub esp,N`, которыми GCC возвращает вершину после вызова.

    Вызванный по stdcall или thiscall снимает свои слова сам, и GCC
    возвращает вершину к своему учёту немедленным `sub esp,N`. Модель же
    вершины у `call` не двигала вовсе и считала этот `sub` резервом: кадр
    уезжал вниз на снятое, и всякий слот, прочитанный после вызова,
    читался чужим. У `ForwardPairToBinding` это делало из второго вызова
    «стек» там, где у оригинала «ecx», -- находку из ничего.

    Пара «call, sub esp,N» поэтому считается нейтральной целиком: чистое
    изменение вершины у неё ноль. У MSVC такой пары нет -- он убирает за
    cdecl через `add esp,N`, а аргументы кладёт через `push`.
    """
    targets = set()
    for va, mnem, ops in insns:
        if mnem.startswith("j"):
            m = _TARGET.match((ops or "").strip())
            if m:
                targets.add(int(m.group(1), 16))
    out = set()
    for k in range(1, len(insns)):
        if insns[k][1] != "sub":
            continue
        parts = [x.strip() for x in (insns[k][2] or "").split(",")]
        if not (len(parts) == 2 and parts[0] == "esp"
                and IMM.fullmatch(parts[1])):
            continue
        # Между вызовом и его компенсацией GCC успевает положить что-нибудь
        # полезное (`mov eax,[esi+0x4]` у ApplyPairThroughTable), поэтому
        # назад идём по прямому участку, пропуская всё, что вершины не
        # трогает. Первый значимый предшественник и решает.
        for j in range(k - 1, -1, -1):
            va, mnem, ops = insns[j]
            if va in targets or mnem.startswith("j") or mnem == "ret":
                break
            if mnem == "call":
                out.add(k)
                break
            first = (ops or "").split(",")[0].strip()
            if mnem in ("push", "pop", "leave") or first == "esp":
                break
    return out


def step(mnem, ops, st, keeps=None, va=None, neutral=False):
    parts = [p.strip() for p in (ops or "").split(",")]
    first = parts[0] if parts else ""
    rest = ",".join(parts[1:])

    if mnem == "call":
        # Ничьи регистры после чужого вызова -- неизвестны, кроме одного
        # случая: MSVC 7.1 знал, какие тела ecx не пишут, и проносил `this`
        # через такой вызов к следующему. У 0x004E7CCB `mov ecx,esi` стои́т
        # перед `call 0x4e7470`, а объектом пользуется `call [edx+0x40]`
        # через две инструкции после возврата; тело 0x004E7470 ecx только
        # читает. Не спросив об этом, мы объявляли объект неизвестным и
        # делали находку из верного места.
        m = _DIRECT.match(first)
        hold = st.regs.get("ecx", UNK)
        # Слот кадра, чей адрес ушёл вызванному, после вызова держит уже не
        # прежнее значение: вызванный пишет в него ответ. 0x005D5AA0 отдаёт `lower_bound`
        # приёмником `lea edx,[esp+0x2c]` -- слот собственного второго
        # аргумента, -- и берёт из него таблицу; оставшись прежним, слот
        # читался аргументом, и форма выходила «плоской» вместо «поля».
        # Адреса берутся только из пяти слов над вершиной: GCC кладёт
        # аргументы `mov [esp+N]`, и выше них лежат несвежие слова прошлых
        # вызовов -- `&surface` в `[esp+0x1c]` у `CaptureScreenshot_6c05e0`
        # гасил слот на пути через `call eax`, и слияние теряло объект. Объект в кадре, чей
        # адрес едет в ecx, не трогается: форма `ecx` у такого вызова и есть
        # связь «таблица -- разыменованный ecx», и новое значение слота её
        # рвало (`CaptureScreenshot_6c05e0` уходил в долг).
        if st.esp is not None:
            passed = [v for (ep, off), v in st.mem.items()
                      if ep == st.ep and st.esp <= off < st.esp + 0x14]
            for v in passed:
                if not known(v):
                    continue
                core, delta = _core(v)
                if core[0] == "вход" and core[1].startswith("esp"):
                    # Своё значение, а не неизвестность: таблица, взятая из
                    # такого слота, -- «поле», и форма определена; гашение до
                    # UNK уводило в долг шестнадцать тел, включая это.
                    at = (int(core[1][3:]), delta)
                    st.mem[at] = ("вывод", va, at) if va is not None else UNK
        for r in SCRATCH:
            st.regs[r] = UNK
        # Чем ответил вызов, мы не знаем, но знаем, что это ОДНО значение:
        # `mov edx,[eax]; mov ecx,eax; call [edx+0x80]` у 0x00410D60 берёт
        # таблицу разыменованием того же, что кладёт в ecx, -- то есть форма
        # там `ecx`, а не «неизвестно». Назвав ответ неизвестным, разбор
        # терял связь между базой и объектом и уводил тело в долг.
        if va is not None:
            st.regs["eax"] = ("ответ", va)
        if m and keeps is not None and keeps(int(m.group(1), 16)):
            st.regs["ecx"] = hold
        return
    if mnem == "push":
        v = st.value(first)
        if st.esp is not None:
            st.esp -= 4
            st.mem[(st.ep, st.esp)] = v
        return
    if mnem == "pop":
        if st.esp is not None:
            st.mem.pop((st.ep, st.esp), None)
            st.esp += 4
        if REG.fullmatch(first):
            st.regs[first] = UNK
        return
    if mnem in ("test", "cmp", "nop", "ret", "leave") or mnem.startswith("j"):
        if mnem == "leave":
            st.esp = None
        return
    if mnem in ("add", "sub") and first == "esp":
        if neutral:
            return
        m = IMM.fullmatch(rest.replace(" ", ""))
        if m and st.esp is not None:
            n = int(m.group(1), 16)
            st.esp += -n if mnem == "sub" else n
        else:
            st.esp = None
        return
    if first == "esp":
        # Всякая иная правка вершины -- выравнивание (`and esp,0xfffffff0`)
        # либо `sub esp,eax` у _alloca_probe: на сколько сдвинулось, мы не
        # знаем, зато знаем, что дальше всё считается от новой вершины.
        st.ep += 1
        st.esp = 0
        return
    if mnem == "movs":
        # Копия структуры по значению: MSVC разворачивает её в цепочку
        # `movs DWORD PTR es:[edi],DWORD PTR ds:[esi]`, и ячейка, лежавшая в
        # памяти, оказывается в кадре. Не исполнив её, разбор видел слот
        # кадра пустым и звал вызов из него «кадром» при том, что указатель
        # пришёл из той же ячейки, что и у нас: `DispatchCell` расходился
        # ровно на этом. Слово переносится, указатели двигаются вперёд;
        # байтовая и словная формы кадр не адресуют и потому гасят приёмник.
        if "DWORD PTR" not in (ops or ""):
            st.mem.clear()
            return
        v = st.value("[esi]")
        key = st.frame_key("edi", 0)
        if key is not None:
            st.mem[key] = v
        for r in ("esi", "edi"):
            st.regs[r] = _plus(st.regs.get(r, UNK), 4)
        return
    if mnem == "mov" and REG.fullmatch(first):
        st.regs[first] = st.value(rest)
        return
    if mnem == "lea" and REG.fullmatch(first):
        st.regs[first] = st.address(rest)
        return
    # `mov ecx,eax; sub ecx,0x4` у GCC -- это `lea ecx,[eax-0x4]` у MSVC.
    if mnem in ("add", "sub") and REG.fullmatch(first):
        m = IMM.fullmatch(rest.replace(" ", ""))
        if m:
            n = int(m.group(1), 16)
            st.regs[first] = _plus(st.regs.get(first, UNK),
                                   -n if mnem == "sub" else n)
        else:
            st.regs[first] = UNK
        return
    if mnem == "mov" and not REG.fullmatch(first):
        st.store(first, st.value(rest))
        return
    if REG.fullmatch(first):
        st.regs[first] = UNK
        return
    if first in WHOLE:
        st.regs[WHOLE[first]] = UNK
        return
    if first.startswith("[") or "PTR" in first:
        st.store(first, UNK)


def run(insns, preds, takes_ecx, keeps=None):
    """Состояние перед каждой инструкцией тела.

    `keeps(адрес)` отвечает, сохраняет ли прямой вызов по адресу ecx.
    """
    regs = {r: ("вход", r) for r in ALL}
    if not takes_ecx:
        # Тело, не принимающее объект, входящим ecx не располагает: значение
        # там чужое, и звать его объектом значит выдумать аргумент.
        regs["ecx"] = UNK
    neutral = _compensations(insns)
    succ = [[] for _ in insns]
    for s, ps in enumerate(preds):
        for j in ps:
            succ[j].append(s)
    before = [None] * len(insns)
    before[0] = State(regs, 0, {}, 0)
    for _ in range(8):                    # до неподвижной точки, с потолком
        changed = False
        for k in range(len(insns)):
            if before[k] is None:
                continue
            st = before[k].copy()
            step(insns[k][1], insns[k][2] or "", st, keeps, insns[k][0],
                 k in neutral)
            for s in succ[k]:
                old = before[s]
                if old is None:
                    before[s] = st.copy()
                    changed = True
                    continue
                merged = old.merge(st)
                if merged.key() != old.key():
                    before[s] = merged
                    changed = True
        if not changed:
            break
    return before


def _core(v):
    """Значение без внешнего сложения: (основа, смещение)."""
    if known(v) and v[0] == "плюс":
        return v[1], v[2]
    return v, 0


def same(a, b):
    """Одно ли это значение. `lea ecx,[eax-0x4]` и `eax-0x4` -- одно."""
    if not (known(a) and known(b)):
        return False
    return _core(a) == _core(b)


def loaded_from(table, obj):
    """Прочитана ли таблица из самого объекта.

    Смещение внутри объекта роли не играет: слот бывает и в нулевом слове
    (`mov edx,[ecx]`), и в поле (`mov eax,[ecx+0x10c]`). Роль играет
    ГЛУБИНА: `[[X]+off]` -- это чтение из того, что лежит в X, а не из
    самого X, и такая пара формой не совпадает. Ровно на этой разнице
    стоит вторая ошибка класса.
    """
    if not (known(table) and known(obj)):
        return False
    if table[0] != "чтение":
        return False
    return _core(table[1])[0] == _core(obj)[0]


_ESP0 = re.compile(r"^(?:DWORDPTR)?\[esp\]$")


def first_argument(insns, preds, before, k):
    """Значение, положенное первым стековым аргументом вызова в k.

    Считается не арифметикой вершины, а поиском самой укладки: `push eax` у
    MSVC и `mov DWORD PTR [esp],eax` у GCC. Вершину для этого держать нельзя
    -- у косвенного вызова неизвестно, снимает ли снятое он сам, и на первом
    же слиянии двух путей с разным числом таких вызовов счёт расходится
    (0x006C5075 сводит -4 и -12). Поиск же одинаково точен на обеих
    сторонах.
    """
    seen, work, found = set(), [k], set()
    while work:
        idx = work.pop()
        for j in preds[idx]:
            if j in seen:
                continue
            seen.add(j)
            mnem, ops = insns[j][1], (insns[j][2] or "").strip()
            st = before[j]
            if mnem == "call" or st is None:
                found.add(UNK)          # область аргументов не наша
                continue
            if mnem == "push":
                found.add(st.value(ops))
                continue
            parts = [x.strip() for x in ops.split(",")]
            if (mnem == "mov" and len(parts) == 2
                    and _ESP0.match(parts[0].replace(" ", ""))):
                # Запись в вершину бывает и не аргументом: GCC резервирует
                # `sub esp,0x4` и прячет туда ecx на время вызова
                # (`mov DWORD PTR [esp],ecx` на 703884E2, обратно
                # `mov ecx,DWORD PTR [esp]` через три инструкции). Аргумент
                # обратно не читают никогда, и это единственное, чем они
                # здесь различаются.
                found.add(UNK if _reloaded(insns, k) else st.value(parts[1]))
                continue
            if mnem == "pop" or (mnem == "add" and parts[0] == "esp"):
                found.add(UNK)          # прежняя область уже снята
                continue
            if not preds[j]:
                found.add(UNK)
                continue
            work.append(j)
    return found.pop() if len(found) == 1 else UNK


def _reloaded(insns, k):
    """Читают ли вершину обратно сразу за вызовом в k."""
    for n in range(k + 1, min(k + 9, len(insns))):
        mnem, ops = insns[n][1], (insns[n][2] or "").strip()
        if mnem == "call" or mnem.startswith("j") or mnem == "ret":
            break
        parts = [x.strip() for x in ops.split(",")]
        if (mnem == "mov" and len(parts) == 2 and REG.fullmatch(parts[0])
                and _ESP0.match(parts[1].replace(" ", ""))):
            return True
        if parts and parts[0] == "esp":
            break
    return False


SLOT = re.compile(
    r"^(?:DWORD PTR )?\[(e[a-z]{2})(?:([+-])0x([0-9a-f]+))?\]$")
_TARGET = re.compile(r"^(?:0x)?([0-9a-f]+)\b")
_REG = re.compile(r"^e[a-z]{2}$")
_LOAD = re.compile(
    r"^(e[a-z]{2}),(?:DWORD PTR )?\[(e[a-z]{2})(?:([+-])0x([0-9a-f]+))?\]$")


def _offset(sign, digits):
    if not digits:
        return 0
    off = int(digits, 16)
    return -off if sign == "-" else off


def _split_load(insns, k, reg):
    """Индекс загрузки слота у вызова `call reg`, разделённого на две части.

    MSVC пишет чтение слота и переход одной инструкцией (`call [edx+0x28]`),
    GCC делит их на `mov edx,[eax+0x28]` и `call edx` -- особенно у
    хвостового перехода, где сперва надо снять сохранённые регистры. Форма
    вызова при этом ровно та же, и слепота к ней стоила 63 телам счётчика
    «структура косвенных расходится: N против 0»: у оригинала слот был, а у
    нас его не видели вовсе.

    Назад идём только по прямому участку: первая же метка или переход
    обрывает поиск, потому что значение регистра за ними уже не наше.
    Масштабированный адрес (`[eax*4+0x...]`) сюда не попадает по построению
    -- это таблица `switch`, а не слот объекта.
    """
    targets = set()
    for va, mnem, ops in insns:
        if mnem.startswith("j"):
            m = _TARGET.match((ops or "").strip())
            if m:
                targets.add(int(m.group(1), 16))
    for j in range(k - 1, -1, -1):
        va, mnem, ops = insns[j]
        if va in targets:
            return None
        if mnem.startswith("j") or mnem in ("call", "ret"):
            return None
        if mnem == "mov":
            m = _LOAD.match((ops or "").strip())
            if m and m.group(1) == reg:
                return j, m.group(2), _offset(m.group(3), m.group(4)), k
            if (ops or "").split(",")[0].strip() == reg:
                return None
        elif (ops or "").split(",")[0].strip() == reg:
            return None
    return None


def slot_calls(insns):
    out = []
    for k, (va, mnem, ops) in enumerate(insns):
        if mnem not in ("call", "jmp"):
            continue
        text = (ops or "").strip()
        m = SLOT.match(text)
        if m:
            out.append((k, m.group(1), _offset(m.group(2), m.group(3)), k))
            continue
        if _REG.match(text):
            split = _split_load(insns, k, text)
            if split is not None:
                out.append(split)
    return out


def predecessors(insns):
    """Обратные рёбра потока управления внутри тела.

    Ребро из недостижимой инструкции -- фальшивое: набивка между блоками
    (`lea esi,cs:[esi+eiz*1+0x0]`) лежит сразу за `ret`, своих входов не
    имеет, а её проход «насквозь» приводил бы в чужой блок сбоку.
    """
    index = {va: k for k, (va, _, _) in enumerate(insns)}
    out = []
    for k, (va, mnem, ops) in enumerate(insns):
        if mnem == "ret":
            succ = []
        elif mnem.startswith("j"):
            m = _TARGET.match((ops or "").strip())
            t = index.get(int(m.group(1), 16)) if m else None
            succ = [] if t is None else [t]
            if mnem != "jmp":
                succ.append(k + 1)
        else:
            succ = [k + 1]
        out.append([s for s in succ if 0 <= s < len(insns)])

    live, stack = {0}, [0]
    while stack:
        for s in out[stack.pop()]:
            if s not in live:
                live.add(s)
                stack.append(s)

    preds = [[] for _ in insns]
    for k in live:
        for s in out[k]:
            preds[s].append(k)
    return preds


def tail_slot_jumps(insns):
    """Индексы хвостовых переходов, которые суть вызовы через слот.

    `jmp [edx+0x28]` и пара `mov edx,[eax+0x28]; jmp edx` -- это вызов, чей
    возврат идёт сразу к нашему вызывающему, и рёбер внутри тела он не
    теряет: управление уходит наружу. Таблица `switch`
    (`jmp [edx*4+0x7072d414]`) -- наоборот, и её терять нельзя.
    """
    out = set()
    for k, (va, mnem, ops) in enumerate(insns):
        if mnem != "jmp":
            continue
        text = (ops or "").strip()
        if SLOT.match(text):
            out.add(k)  # noqa: слот-переход, а не таблица switch
        elif _REG.match(text) and _split_load(insns, k, text) is not None:
            out.add(k)
    return out


def flow_parsed(insns):
    """Разобран ли поток управления тела целиком.

    Косвенный переход (`jmp DWORD PTR [edx*4+0x7072d414]` -- таблица
    `switch`) рёбер не даёт, и всё, что достижимо только через него,
    выпадает из графа: у 0x005C1460 это 174 инструкции из 351. Сверять такое
    тело нельзя ни в ту, ни в другую сторону -- место без входов одинаково
    похоже и на находку, и на зелёный ответ.

    Хвостовой вызов через слот под это правило не подпадает, и гасить его им
    значило объявлять неразобранным целое тело из-за той самой инструкции,
    о которой проверка и спрашивает.
    """
    allowed = tail_slot_jumps(insns)
    for k, (va, mnem, ops) in enumerate(insns):
        if mnem.startswith("j") and not _TARGET.match((ops or "").strip()):
            if k in allowed:
                continue
            return False
    return True


def _tail_argument(insns, before, kc):
    """Первый аргумент хвостового вызова: слот кадра, а не укладка в [esp].

    У хвостового перехода аргументы уже лежат там, где их ждёт цель:
    в момент `jmp` вершина показывает на адрес возврата НАШЕГО
    вызывающего, и первое слово цели -- `[esp+4]`. Укладки в `[esp]` при
    этом нет вовсе, и `first_argument` отвечал «неизвестно»: у
    `ReleaseRecord_837c80` из-за этого выходило «поле» там, где у
    оригинала «стек».
    """
    if kc is None or insns[kc][1] != "jmp":
        return UNK
    st = before[kc]
    if st is None:
        return UNK
    key = st.frame_key("esp", 4)
    if key is None:
        return UNK
    return st.mem.get(key, ("кадр", key))


def shape(insns, preds, before, k, base, off=0, kc=None):
    """Форма одного вызова через слот.

    - `ecx`     -- таблица взята разыменованием того, что лежит в ecx:
                   настоящая vtable, объект едет в ecx
                   (`mov edx,[ecx]; call [edx+0x28]` -- 0x00830244);
    - `плоская` -- сама таблица и есть первый аргумент: плоская таблица
                   указателей (`mov eax,[esi]; push eax; call [eax+0x34]`);
    - `стек`    -- таблица взята разыменованием того, что ушло первым
                   аргументом (`mov edx,[eax]; push eax; call [edx+0x1c]`
                   -- 0x006DF9FF);
    - `кадр`    -- вызов не через таблицу вовсе: указатель на функцию лежит
                   в слоте собственного кадра и пришёл туда не из объекта
                   (предикат, переданный аргументом, -- `call [esp+0x2c]` у
                   0x0040FCE7). Объекта у такого вызова нет по построению;
    - `поле`    -- таблица взята из чужого места, объекта при вызове нет.

    Через слот собственного кадра смотреть надо НАСКВОЗЬ. GCC охотно кладёт
    прочитанный указатель во временный слот и зовёт уже оттуда, тогда как
    MSVC зовёт прямо из поля, и ответ «кадр» на нашей стороне против «ecx»
    у оригинала был бы находкой из разной кодогенерации: у
    `Qsort_7c5250` таких мест восемь, у `PATH_createstreamimp` одно.
    """
    st = before[k]
    if st is None:
        return "неизвестно"
    # Спрашивать надо не про букву регистра, а про то, кадр ли это. MSVC
    # ходит к своему кадру от ebp (`call [ebp+0x14]` у Qsort), GCC -- от
    # esp, и разделение по имени регистра давало «поле» против «кадра» на
    # восьми местах одного тела при полном согласии сторон.
    key = st.frame_key(base, off)
    if key is not None:
        # Тот же дефолт, что и у чтения кадра: слот, в который писал не мы,
        # а вызывающий, -- это входящий аргумент, а не пустота.
        held = st.mem.get(key, ("кадр", key))
        if not known(held):
            return "неизвестно"
        if held[0] != "чтение":
            # Указатель попал в слот не чтением из чего-то: аргумент вызова,
            # адрес функции числом. Объекта за ним нет.
            return "кадр"
        table = held[1]
        if not known(table):
            return "неизвестно"
    else:
        table = st.regs.get(base, UNK)
        if not known(table):
            return "неизвестно"
    # Укладка аргументов у разделённого вызова стои́т МЕЖДУ загрузкой слота
    # и самим вызовом: GCC читает слот, зовёт что-нибудь ещё, восстанавливает
    # слот из своего кадра и только потом кладёт объект в `[esp]`. Спросив
    # про аргумент у состояния перед загрузкой, разбор не видел укладки
    # вовсе и отвечал «поле» там, где обе стороны согласны:
    # `OpenSoundDevice_820762` так расходился на первом из пяти своих
    # вызовов. Объект же берётся оттуда же, если только сам слот не приехал
    # в ecx -- тогда ecx на месте вызова держит таблицу, а не объект.
    at = kc if kc is not None else k
    st_call = before[at] if before[at] is not None else st
    # «Слот приехал в ecx» -- это `mov ecx,[ecx+N]; call ecx`, а не всякая
    # загрузка слота от ecx. Пока здесь спрашивалось одно `base == "ecx"`,
    # разделённый вызов `mov edx,[ecx+0x8]; mov ecx,eax; jmp edx` брал
    # объектом таблицу, какой ecx был при загрузке, и отвечал «поле» там,
    # где у оригинала «ecx»: EnsureThenForward_7f9ad3, хвостовой переход в
    # слот +0x8.
    via_ecx = base == "ecx" and (
        at == k or (insns[at][2] or "").strip() == "ecx")
    this = (st.regs.get("ecx", UNK) if via_ecx
            else st_call.regs.get("ecx", UNK))
    arg0 = first_argument(insns, preds, before, at)
    if not known(arg0):
        arg0 = _tail_argument(insns, before, at)
    # Порядок существен. Объект, ушедший на стек, решает всё: у 0x006D72C6
    # MSVC делает `push ecx` тем же значением, которое держит в ecx, потому
    # что ecx у него был временным под саму таблицу, -- и вызов там stdcall,
    # а не thiscall. Спросив про ecx первым, мы называли это thiscall'ом и
    # делали находку из верного места.
    if same(table, arg0):
        return "плоская"
    if loaded_from(table, arg0):
        # Объект, ушедший на стек, решает всё -- но не тогда, когда он же
        # едет в ecx и таблица прочитана из него: путь объекта такой формой
        # не определён, и назвать её одним словом значит выбрать наугад. GCC
        # держит подобъект сразу в двух местах (`lea ecx,[ecx+0x34];
        # mov [esp],ecx; call [eax+0x20]` у Sample_66b1d0, где слот он же
        # двумя инструкциями ниже и перечитывает), MSVC -- только в ecx.
        if same(arg0, this) and loaded_from(table, this):
            return "неизвестно"
        # Основа у обоих одна, но таблица прочитана ровно по адресу из ecx,
        # а из стекового слова -- только полем: `lea ecx,[ecx+0x50];
        # mov [esp],edx; call [[edx+0x50]+0x34]` у CanCollideWithWorld_699b00.
        # Слово на вершине тут -- сам объект, сбережённый GCC в кадр через
        # вызов, а объект вызова -- его подобъект в ecx.
        cell = _plus(table[1], table[2] if len(table) > 2 else 0)
        if known(this) and same(cell, this) and not same(cell, arg0):
            return "ecx"
        return "стек"
    if loaded_from(table, this):
        return "ecx"
    return "поле"


_ECX = {"ecx", "cx", "cl", "ch"}
_BUSY = ("rep", "loop", "cpuid", "xchg", "enter")


def keeps_ecx(insns):
    """Проносит ли тело входящий ecx до своего возврата.

    MSVC 7.1 этим пользуется: `mov ecx,esi` перед одним вызовом и объект в
    ecx у следующего. Ответ нужен грубый и безопасный, поэтому вопрос
    ставится строго: тело не зовёт никого само, не уходит переходом за свои
    границы и ecx только читает.
    """
    if not insns:
        return False
    inside = {va for va, _, _ in insns}
    for va, mnem, ops in insns:
        if mnem == "call":
            return False
        if mnem.startswith(_BUSY):
            return False
        ops = (ops or "").strip()
        if mnem.startswith("j"):
            m = _TARGET.match(ops)
            if m is None or int(m.group(1), 16) not in inside:
                return False
            continue
        first = ops.split(",")[0].strip()
        if first in _ECX or (mnem == "pop" and first in _ECX):
            return False
    return True


def shapes(insns, calls, takes_ecx, keeps=None):
    preds = predecessors(insns)
    before = run(insns, preds, takes_ecx, keeps)
    return [shape(insns, preds, before, k, base, off, kc)
            for k, base, off, kc in calls]




def load_baseline(path: Path) -> set[int]:
    """Разобранный остаток: строка гасит одну подмену по адресу."""
    out: set[int] = set()
    if not path.exists():
        return out
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.split("#")[0].strip()
        if line:
            out.add(int(line.split()[0], 16))
    return out

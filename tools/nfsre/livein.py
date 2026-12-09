"""Живые на входе регистры: что оригинал читает раньше, чем пишет.

Одиннадцатая проверка, заведённая после краха при запуске 29 августа.

`make regs` смотрит в одну сторону: какие из ничьих регистров портим мы там,
где оригинал их не трогал, и не рассчитывает ли на них вызывающий. Эта смотрит
в обратную — какие из них оригинал ЧИТАЕТ, не записав, то есть какие приходят
к нему аргументами вне стека. Соглашение x86 таких аргументов не знает; MSVC
7.1 их раздавал, и по дизассемблеру это видно только так.

Разница между двумя направлениями стоила чёрного экрана 27 августа (та) и
краха при запуске 29 августа (эта). Во втором случае оригинал `0x00516AF0`
делал так:

    call 0x572070      ; mov eax,ds:0x91d21c — и всё
    mov  ecx,eax       ; это и есть таблица для 0x00585820
    call 0x591d90      ; ecx проносит насквозь, сам его не пишет

Мы решили, что ответ `0x00572070` отбрасывается, вызов выбросили, а
`0x00585820` объявили stdcall. В ecx оставалось то, что положил туда наш
вызывающий, — объект из восьми байт, у которого по +4 лежит байт-флаг, а не
кольцевой список. Обход списка прочитал `0xcdcdcd00`, вычел четыре, и игра
упала на `[esi+0x18]` ещё до главного меню.

Ни `abi`, ни `consts`, ни `regs` этого не видели: операнд `ret` сходится
(один аргумент на стеке у обоих), адреса сходятся, лишних записей нет.

Проверка идёт по двум спискам сразу, потому что ошибиться можно с обеих сторон
границы:

  * каждая наша подмена — соглашение в её определении обязано отдать те
    регистры, которые оригинал по этому адресу читает не записав;

  * каждый `OriginalAt<Сигнатура>(адрес)` — то же самое для сигнатуры вызова.
    Именно этот список ловит разобранный выше случай.

Чтение считается по потоку управления, с распространением через `call` и
хвостовой `jmp`: `0x00591D90` не трогает ecx сам, но передаёт его в
`0x00585820`, который читает, — и потому живым на входе считается у обоих.
После чужого вызова все три регистра принадлежат вызванному, и дальнейшие
чтения к нашему входу отношения не имеют.

Идиомы, в которых регистр выглядит прочитанным, а на деле только записан,
гасятся по месту: `xor r,r`, `sub r,r`, `sbb r,r`, `or r,-1`, `and r,0`
(последние две — любой ширины: `or al,0xff` считается тем же),
`rdtsc`. Без последней двадцать девять копий `SeedFromCounter` попадали в
список ложно. `push ecx` за чтение не считается вовсе: у MSVC это ещё и способ
занять четыре байта на стеке, и отличить одно от другого здесь нечем.

Соглашение нашей стороны читается из исходников — по определению функции, по
псевдониму `using ... = ...` (ближайшему предшествующему: `Fn` объявляется
заново в каждой функции) и по макросам из `core/preserve.h`. Что разобрать не
удалось, печатается числом и в расхождения не идёт.
"""

from __future__ import annotations

import itertools
import re
from pathlib import Path

from . import cppsrc
from .cppsrc import strip_comments

from .binary import Binary
from .disasm import Insn, stream_text

# Три ничьих регистра и все их части.
PART = {"eax": ("eax", "ax", "al", "ah"),
        "ecx": ("ecx", "cx", "cl", "ch"),
        "edx": ("edx", "dx", "dl", "dh"),
        # Четыре сохраняемых. Соглашение говорит, что вызванный обязан вернуть
        # их как было, и потому ни одно соглашение их вызывающему не отдаёт --
        # а MSVC 7.1 всё равно раздавал по ним аргументы. 0x005C79A0 открывает
        # тело на `test ebx,ebx`, ни разу ebx не записав, и все восемь её
        # вызывающих кладут туда число элементов прямо перед call. Наш вызов
        # через OriginalAt объявлял её двухаргументным cdecl, в ebx оставалось
        # что попало, и двоичный поиск делил пополам указатель.
        #
        # Отсюда и разница в разборе: для трёх ничьих вопрос -- отдаёт ли их
        # объявленное нами соглашение; для этих четырёх ответ всегда «нет», и
        # любое чтение до записи -- дефект. Чинится переходником
        # NFS_PASS_EBX_CDECL_R из core/preserve.h.
        "ebx": ("ebx", "bx", "bl", "bh"),
        "esi": ("esi", "si"),
        "edi": ("edi", "di"),
        "ebp": ("ebp", "bp")}

WHOLE = {part: whole for whole, parts in PART.items() for part in parts}

_TOKEN = re.compile(r"\b(eax|ax|al|ah|ecx|cx|cl|ch|edx|dx|dl|dh"
                    r"|ebx|bx|bl|bh|esi|si|edi|di|ebp|bp)\b")

# Ширина регистрового операнда: от неё зависит, какое непосредственное значение
# «все единицы». `or eax,0xffffffff` и `or al,0xff` — одна и та же идиома, и
# гасить надо обе: 0x00765350 кончается на `or al,0xff`, и без этого её eax
# выглядит живым на входе, хотя ответ там однобайтовый и от прежнего eax не
# зависит.
WIDTH = {"eax": 0xffffffff, "ecx": 0xffffffff, "edx": 0xffffffff,
         "ax": 0xffff, "cx": 0xffff, "dx": 0xffff,
         "al": 0xff, "ah": 0xff, "cl": 0xff, "ch": 0xff,
         "dl": 0xff, "dh": 0xff,
         "ebx": 0xffffffff, "esi": 0xffffffff, "edi": 0xffffffff,
         "ebp": 0xffffffff, "esp": 0xffffffff,
         "bx": 0xffff, "si": 0xffff, "di": 0xffff, "bp": 0xffff,
         "bl": 0xff, "bh": 0xff}


def _assigns_constant(mnem: str, target: str, source: str) -> bool:
    """`or r,-1` и `and r,0` любой ширины: запись, не читающая прежнее."""
    if mnem not in ("or", "and"):
        return False
    ones = WIDTH.get(target)
    if ones is None:
        return False
    try:
        value = int(source, 0)
    except ValueError:
        return False
    return value == (ones if mnem == "or" else 0)


# Мнемоники, пишущие свой первый (в Intel) операнд.
WRITE1 = {"mov", "movzx", "movsx", "lea", "add", "sub", "adc", "sbb", "and",
          "or", "xor", "not", "neg", "inc", "dec", "shl", "shr", "sar", "rol",
          "ror", "rcl", "rcr", "bswap", "pop", "xadd", "bsf", "bsr", "imul",
          "fnstsw", "fnstcw", "lahf",
          "setne", "sete", "seta", "setb", "setg", "setl", "setae", "setbe",
          "setge", "setle"}

# Запись, не зависящая от прежнего значения: после неё регистр наш, а не их.
PURE = {"mov", "lea", "pop", "movzx", "movsx", "fnstsw", "fnstcw", "lahf",
        "setne", "sete", "seta", "setb", "setg", "setl", "setae", "setbe",
        "setge", "setle"}

# Команды SSE/MMX, чей приёмник -- регистр общего назначения: пишут его
# целиком и прежнего значения не читают. Без них SSE2-ветвь `pow`
# (0x007CE719, `pextrw ecx,xmm4,0x3` и следом `sub edx,ecx`) объявляла ecx
# живым, и находку получали три обёртки Power_* в math/crtwrappers.cpp на
# четыре вызова выше. Приёмник-xmm сюда не попадает: `_TOKEN` его не знает.
SSE_TO_GPR = {"pextrw", "movd", "movmskps", "movmskpd", "pmovmskb",
              "cvtsd2si", "cvttsd2si", "cvtss2si", "cvttss2si"}
WRITE1 |= SSE_TO_GPR
PURE |= SSE_TO_GPR

# Ограничители обхода: столько шагов на функцию и столько уровней вглубь.
_STEPS = 4000
_DEPTH = 4
_LONGEST = 8192


def _operands(ops: str) -> list[str]:
    """Разбить операнды по запятым верхнего уровня: `[edx*4+0x8f5630]` цел."""
    out: list[str] = []
    depth = 0
    current = ""
    for ch in ops:
        if ch == "[":
            depth += 1
        elif ch == "]":
            depth -= 1
        if ch == "," and depth == 0:
            out.append(current.strip())
            current = ""
        else:
            current += ch
    if current.strip():
        out.append(current.strip())
    return out


def _mentioned(text: str) -> set[str]:
    return {WHOLE[t] for t in _TOKEN.findall(text)}


# Листы `cpuid`, у которых есть подлист: для них ecx — второй аргумент, и
# читать его надо. Для всех прочих (и для 0, и для 1, которыми пользуется
# MSVC 7.1) ecx игнорируется процессором.
_CPUID_SUBLEAF = frozenset({0x4, 0x7, 0xB, 0xD, 0xF, 0x10, 0x12, 0x14,
                            0x17, 0x18, 0x1B, 0x1D, 0x1F})

# `lea ecx,[ecx+0x0]` -- набивка MSVC до границы, а не обращение к ecx: адрес
# никуда не идёт. Пока приёмник вычитался из чтений безусловно, форма эта была
# безобидна; с тех пор как источник читается по праву, всякая такая набивка на
# пути объявляла бы свой регистр живым. Та же запись стои́т в `regs`
# (`_alignment_nop`). Записью она здесь по-прежнему считается -- так было и до
# правки, и трогать это правило ради набивки нечего.
_NOP_LEA = re.compile(r"^(e[a-z]{2}),\[\1(?:\+e?iz\*1)?(?:\+0x0)?\]$")

# `DWORD PTR [ebp+0xc]`, `[esp+0x2c]` -- слот стекового кадра и ничего больше:
# индекса, множителя и второго регистра тут быть не должно.
_STACK_SLOT = re.compile(
    r"(?:[A-Z]+ PTR )?\[(ebp|esp)\s*([+-])\s*(0x[0-9a-fA-F]+)\]")


class Analysis:
    """Что каждая функция читает, не записав. Считается один раз на прогон."""

    def __init__(self, binary: Binary, bounds: dict[int, int],
                 excused: "set[tuple[int, str]] | None" = None) -> None:
        self.insns: dict[int, Insn] = {i.va: i for i in stream_text(binary)}
        self.bounds = bounds
        self.starts = sorted(bounds)
        # Разобранный остаток гасится ЗДЕСЬ, а не только в ответе. Строка в
        # `data/livein-baseline.txt` значит «этот регистр не аргумент», а не
        # аргумент не может стать аргументом вызывающего: без этого затравка
        # обфускации всплывала у каждого предка на четыре вызова вверх.
        # `0x005ECB80` (два младших бита кадра как индекс таблицы) погашена в
        # остатке с 31 августа, и она же объявляла живым ebp у 0x00666590 --
        # игрового потока, до которого от неё четыре вызова через
        # 0x00665FC0, 0x005FA430 и 0x005F8E30.
        self.excused: dict[int, set[str]] = {}
        for address, register in (excused or ()):
            self.excused.setdefault(address, set()).add(register)
        # `_setjmp3` (0x007CA628) кладёт ebp, ebx, edi и esi вызывающего в
        # jmp_buf -- это сохранение, а не чтение аргумента. Без этого каждый,
        # кто на четыре вызова выше зовёт lua_cpcall через 0x006069C0,
        # объявлялся читающим edi: так 0x0061F490 (LuaRuntime::Init) дал
        # ложную находку 23 сентября 2026. Узнаётся тело по содержанию, а не
        # по адресу: только setjmp пишет в буфер магию 'VC20' (0x56433230).
        for insn in self.insns.values():
            if insn.mnem == "mov" and insn.ops.endswith(",0x56433230"):
                owner = self._owner_of(insn.va)
                self.excused.setdefault(owner, set()).update(
                    {"ebp", "ebx", "edi", "esi"})
        # Ключ — адрес И оставшаяся глубина: ответ, посчитанный на исходе
        # глубины, беднее полного, и переиспользовать его сверху нельзя.
        self._cache: dict[tuple[int, int], frozenset[str]] = {}
        self._left_cache: dict[int, frozenset[str]] = {}
        self._busy: set[int] = set()

    def _owner_of(self, va: int) -> int:
        """Начало тела, в котором лежит адрес; сам адрес, если он не внутри.

        Разбор считает функцией любой адрес, на который пришли переходом, и
        начинает с пустого набора записанных. Для середины чужого тела это
        неверно: всё, что записано выше по телу, теряется. 0x00613130 кладёт
        `mov ebx,0x1` на 0x00613144 и читает его на 0x0061314a линейно, без
        единой ветви, -- а вход с 0x00613174 объявлял ebx живым, и живым он
        всплывал у luaG_ordererror через две функции.

        Такие цели рождаются на осколках: 0x006130B0 и 0x00613130 -- одно
        тело, разрезанное надвое границей из базы, и переход между половинами
        выглядит переходом наружу. Считать от начала владельца тут вернее.

        Цена известна и записана в долг: настоящий хвостовой `jmp` в середину
        чужого тела мы посчитаем от его начала и увидим запись там, где на
        реальном пути её не было. Обратная ошибка -- та, что даёт ложные
        находки сотнями.
        """
        start = self.bounds.get(va)
        if start is not None:
            return va  # сам начало функции
        import bisect
        i = bisect.bisect_right(self.starts, va) - 1
        if i < 0:
            return va
        owner = self.starts[i]
        return owner if self.bounds[owner] > va else va

    def _end_of(self, va: int) -> int | None:
        """Конец тела, в котором лежит адрес. Цели переходов бывают внутри."""
        end = self.bounds.get(va)
        if end is not None and end > va:
            return end
        import bisect
        i = bisect.bisect_right(self.starts, va) - 1
        if i < 0:
            return None
        end = self.bounds[self.starts[i]]
        return end if end > va else None

    def of(self, start: int, depth: int = 0) -> frozenset[str]:
        cached = self._cache.get((start, depth))
        if cached is not None:
            return cached
        if start in self._busy or depth > _DEPTH:
            return frozenset()
        end = self._end_of(start)
        if end is None or end - start > _LONGEST:
            return frozenset()

        self._busy.add(start)
        try:
            live: set[str] = set()
            seen: set[tuple[int, frozenset[str]]] = set()
            work: list[tuple[int, frozenset[str]]] = [(start, frozenset())]
            # Нижняя граница «своего» кода -- начало тела, а не точка входа
            # разбора. Спрашивают нас чаще всего про середину: `make retval`
            # берёт адрес ЗА `call`, чтобы узнать, читает ли вызывающий eax.
            # Если этот адрес стоит в цикле, обратный переход ведёт ВЫШЕ него,
            # и по `start <= target` он выглядел переходом наружу -- разбор
            # бросал накопленное и брал весь живой набор функции целиком.
            # Так `0x007ed66a` объявлялась потерявшей ответ: её единственный
            # вызывающий eax не читает вовсе (`inc esi; cmp; pop ecx; jl`), а
            # eax приходил из `of(0x007edd78)` через обратный переход цикла.
            inside = self._owner_of(start)
            steps = 0
            while work:
                va, written = work.pop()
                steps += 1
                if steps > _STEPS:
                    break
                if (va, written) in seen:
                    continue
                seen.add((va, written))
                # За концом тела разбирать нечего. Функция, чьё тело кончается
                # на `call` и не содержит ни одного `ret`, управление не
                # возвращает -- luaD_throw (0x00606980) уходит в 0x007ca320 и
                # не приходит назад. Без этой границы ход шёл дальше по прямой:
                # пятнадцать байт `cc` паддинга, а за ними чужое тело
                # 0x006069c0, где `_setjmp3` кладёт ebx, edi и esi в jmp_buf.
                # Так luaL_error объявлялась читающей ebx и edi, которых её
                # тело не упоминает вовсе. То же правило уже стои́т в
                # symeval.py для `make polarity`.
                if va >= end:
                    continue
                insn = self.insns.get(va)
                if insn is None:
                    continue
                mnem, parts = insn.mnem, _operands(insn.ops)
                if mnem == "cpuid" and self._inside_pusha(va, inside, end):
                    reads = set()
                elif mnem == "cpuid" and not self._cpuid_reads_ecx(va, inside,
                                                                   end):
                    reads = {"eax"}
                else:
                    reads = self._reads(mnem, insn.ops, parts)
                live |= reads - written
                after = set(written) | self._writes(mnem, parts)

                if mnem == "ret":
                    continue
                if mnem == "call":
                    if parts and parts[0].startswith("0x"):
                        callee = self._owner_of(int(parts[0], 16))
                        live |= (self.of(callee, depth + 1) - after
                                 - self._saved_to_stack(callee))
                        after |= self._left_written(callee)
                    # После чужого вызова все три принадлежат вызванному.
                    after |= {"eax", "ecx", "edx"}
                    work.append((insn.end, frozenset(after)))
                    continue
                if mnem == "jmp" or mnem.startswith("j"):
                    if parts and parts[0].startswith("0x"):
                        target = int(parts[0], 16)
                        if inside <= target < end:
                            work.append((target, frozenset(after)))
                        else:
                            live |= self.of(self._owner_of(target),
                                            depth + 1) - after
                    if mnem != "jmp":
                        work.append((insn.end, frozenset(after)))
                    continue
                work.append((insn.end, frozenset(after)))

            answer = frozenset(live) - self.excused.get(start, set())
            self._cache[(start, depth)] = answer
            return answer
        finally:
            self._busy.discard(start)

    def _left_written(self, start: int) -> set[str]:
        """Сохраняемые регистры, которые вызванная пишет и не возвращает.

        `__SEH_prolog` (0x0085EB3C) ставит кадр вызывающему: `lea ebp,
        [esp+0x10]` и `ret` без `pop ebp`. Вызывающий открывается на `push
        0x1c; push 0x8c5a68; call 0x0085EB3C` и дальше читает [ebp-0x1c] --
        ebp он получил из вызова, а разбор, не знавший этого, объявлял
        0x00816752 и 0x008167E3 читающими ebp от своего вызывающего.

        Берётся только прямое тело без ветвлений, кончающееся `ret`: там
        запись без `pop` того же регистра после неё безусловна.
        """
        cached = self._left_cache.get(start)
        if cached is not None:
            return cached
        out: set[str] = set()
        end = self._end_of(start)
        va = start
        while end is not None and va < end:
            insn = self.insns.get(va)
            if insn is None:
                out = set()
                break
            mnem, parts = insn.mnem, _operands(insn.ops)
            if mnem.startswith("j") or mnem == "call" or mnem == "loop":
                out = set()
                break
            if mnem.startswith("ret"):
                break
            if parts and parts[0] in ("ebx", "esi", "edi", "ebp"):
                if mnem == "pop":
                    out.discard(parts[0])
                elif mnem in ("mov", "lea", "xor", "add", "sub", "and",
                              "or", "inc", "dec", "shl", "shr", "sar"):
                    out.add(parts[0])
            va = insn.end
        else:
            out = set()
        self._left_cache[start] = frozenset(out)
        return self._left_cache[start]

    def _saved_to_stack(self, start: int) -> set[str]:
        """Сохраняемые регистры, которые прямое тело кладёт в стек и пишет.

        Та же `__SEH_prolog`: `mov [esp+0x10],ebp` -- это сохранение ebp
        вызывающего в кадр (эпилог `__SEH_epilog` вернёт его), а не чтение
        аргумента. `push ebp` разбор и так чтением не считает; здесь то же
        самое, записанное через `mov` в слот стека, после которого регистр
        переписан. Только в прямом теле без ветвлений, как и выше.
        """
        if not self._left_written(start):
            return set()
        out: set[str] = set()
        seen: set[str] = set()
        va, end = start, self._end_of(start)
        while end is not None and va < end:
            insn = self.insns.get(va)
            if insn is None or insn.mnem.startswith("ret"):
                break
            parts = _operands(insn.ops)
            if (insn.mnem == "mov" and len(parts) == 2
                    and parts[0].replace(" ", "").startswith(
                        ("DWORDPTR[esp", "[esp"))
                    and parts[1] in ("ebx", "esi", "edi", "ebp")
                    and parts[1] not in seen):
                out.add(parts[1])
            for reg in ("ebx", "esi", "edi", "ebp"):
                if reg in (insn.ops or ""):
                    seen.add(reg)
            va = insn.end
        return out & set(self._left_written(start))

    def _inside_pusha(self, va: int, inside: int, end: int) -> bool:
        """Стои́т ли этот `cpuid` внутри пары `pusha`…`popa`.

        Такой `cpuid` ничего не спрашивает: он стои́т барьером сериализации
        перед `rdtsc`, читает то, что `pusha` уже сохранила, и всё, что он
        пишет, `popa` возвращает обратно. Из тела наружу уходит один только
        счётчик, положенный в память.

        Так устроен замер времени 0x007FDD78 (`push ecx; push ebx; push esi;
        push edi; pusha; cpuid; rdtsc; mov [ebp-4],eax; popa`), и без этого
        правила он объявлялся читающим eax и ecx: предшественник `cpuid` там
        не `mov eax,imm`, и `_cpuid_reads_ecx` честно уступает. Цена уступки
        шла дальше самого тела — `0x007FBF9E` зовёт его первой же
        инструкцией, и живой ecx всплывал у вызывающего.

        Пара ищется по адресу, а не по потоку: `pusha` пишется рукой, в
        ветвлении не встречается, и компилятор её не порождает.
        """
        depth = 0
        for candidate in self.insns.values():
            if candidate.va < inside or candidate.va >= end:
                continue
            if candidate.va >= va:
                break
            if candidate.mnem in ("pusha", "pushad"):
                depth += 1
            elif candidate.mnem in ("popa", "popad"):
                depth -= 1
        return depth > 0

    def _cpuid_reads_ecx(self, va: int, inside: int, end: int) -> bool:
        """Читает ли `cpuid` по этому адресу ecx.

        Объявить `cpuid` читающим ecx всегда — значит выдать живой ecx у
        всякой функции, которая опрашивает процессор. 0x006DD230 (определение
        частоты счётчика) открывается на `mov eax,0x0; cpuid`, и лист 0
        подлиста не имеет: ecx процессор игнорирует. Наш вызов ecx не отдаёт,
        и это не дефект.

        Считаем по предшественнику **по адресу**, и только когда он и правда
        передаёт управление дальше по прямой: инструкция кончается ровно на
        этом адресе, сама не ветвление, и на сам `cpuid` никто не прыгает.
        Иначе eax мог прийти с другого пути с другим листом.
        """
        previous = None
        for candidate in self.insns.values():
            if candidate.end == va and candidate.va >= inside:
                previous = candidate
                break
        if previous is None:
            return True
        if previous.mnem.startswith("j") or previous.mnem in ("ret", "call"):
            return True
        parts = _operands(previous.ops)
        if previous.mnem != "mov" or len(parts) != 2 or parts[0] != "eax":
            return True
        if not parts[1].startswith("0x"):
            # Лист пришёл не литералом. Единственная форма, которую мы всё же
            # берёмся доказать, -- обёртка `__cpuid(int[4], int leaf)`: лист
            # лежит аргументом на её собственном стеке, и решают его
            # вызывающие. Спрашиваем их; хоть один неразобранный -- уступаем.
            index = self._argument_slot(parts[1], inside, va)
            if index is None:
                return True
            leaves = self._pushed_leaves(inside, index)
            if leaves is None:
                return True
            if any(leaf in _CPUID_SUBLEAF for leaf in leaves):
                return True
            return False
        try:
            leaf = int(parts[1], 16)
        except ValueError:
            return True
        if leaf in _CPUID_SUBLEAF:
            return True
        # Прыгнуть на сам `cpuid` не должен никто: иначе eax приходит не
        # отсюда, и лист нам неизвестен.
        for other in self.insns.values():
            if not (inside <= other.va < end):
                continue
            if not (other.mnem == "jmp" or other.mnem.startswith("j")):
                continue
            target = _operands(other.ops)
            if target and target[0].startswith("0x"):
                try:
                    if int(target[0], 16) == va:
                        return True
                except ValueError:
                    return True
        return False

    def _argument_slot(self, operand: str, inside: int, va: int) -> "int | None":
        """Номер стекового аргумента, если операнд -- `[ebp+K]` или `[esp+K]`.

        Смещение считается от точки входа: проход от начала тела до адреса
        ведёт дельту esp по `push`, `pop`, `sub esp,imm` и `add esp,imm` и
        запоминает её на `mov ebp,esp`. У точки входа [esp+0] -- адрес
        возврата, [esp+4] -- первый аргумент.

        Проход идёт по прямой и обрывается на первом же ветвлении: за ним
        дельта уже не одна. Обеим обёрткам `__cpuid` этого хватает -- у
        0x008251BD лист лежит в `[ebp+0xc]`, у 0x00825B46 в `[esp+0x2c]`
        после девяти `push`, и обе формы называют второй аргумент.
        """
        match = _STACK_SLOT.fullmatch(operand.strip())
        if match is None:
            return None
        base, sign, digits = match.group(1), match.group(2), match.group(3)
        offset = int(digits, 16) * (-1 if sign == "-" else 1)

        delta = 0
        frame: "int | None" = None
        at = inside
        while at < va:
            insn = self.insns.get(at)
            if insn is None:
                return None
            mnem, parts = insn.mnem, _operands(insn.ops)
            if mnem == "jmp" or mnem.startswith("j") or mnem == "ret":
                return None
            if mnem == "push":
                delta -= 4
            elif mnem == "pop":
                delta += 4
            elif mnem == "pushf":
                delta -= 4
            elif mnem == "popf":
                delta += 4
            elif mnem == "mov" and len(parts) == 2 and parts[0] == "ebp" \
                    and parts[1] == "esp":
                frame = delta
            elif mnem in ("sub", "add") and len(parts) == 2 \
                    and parts[0] == "esp" and parts[1].startswith("0x"):
                step = int(parts[1], 16)
                delta += -step if mnem == "sub" else step
            elif "esp" in _mentioned(parts[0] if parts else ""):
                return None
            elif mnem != "call" and "ebp" in _mentioned(parts[0] if parts else ""):
                frame = None
            at = insn.end

        if base == "ebp":
            if frame is None:
                return None
            slot = offset + frame
        else:
            slot = offset + delta
        if slot < 4 or slot % 4:
            return None
        return slot // 4

    def _pushed_leaves(self, target: int, index: int) -> "set[int] | None":
        """Значения `index`-го аргумента у всех вызывающих `target`.

        None, если хоть одно не доказано: неполный ответ здесь равен
        отсутствию ответа -- достаточно одного вызывающего с подлистом.
        """
        leaves: set[int] = set()
        for insn in self.insns.values():
            if insn.mnem != "call":
                continue
            parts = _operands(insn.ops)
            if not parts or not parts[0].startswith("0x"):
                continue
            try:
                if int(parts[0], 16) != target:
                    continue
            except ValueError:
                continue

            pushes: list[Insn] = []
            at = self._owner_of(insn.va)
            walk = at
            order: list[Insn] = []
            while walk < insn.va:
                step = self.insns.get(walk)
                if step is None:
                    return None
                order.append(step)
                walk = step.end
            for step in reversed(order):
                if step.mnem != "push":
                    break
                pushes.append(step)
                if len(pushes) >= index:
                    break
            if len(pushes) < index:
                return None
            value = self._pushed_value(pushes[index - 1], at)
            if value is None:
                return None
            leaves.add(value)
        return leaves or None

    def _pushed_value(self, push: Insn, body: int) -> "int | None":
        """Что кладёт `push`: литерал либо регистр с доказанной константой."""
        parts = _operands(push.ops)
        if not parts:
            return None
        operand = parts[0].strip()
        if operand.startswith("0x"):
            try:
                return int(operand, 16) & 0xFFFFFFFF
            except ValueError:
                return None
        if not _TOKEN.fullmatch(operand):
            return None
        return self._constant_of(WHOLE[operand], push.va, body)

    def _constant_of(self, register: str, use: int, body: int) -> "int | None":
        """Значение регистра перед адресом, если оно доказуемо постоянно.

        Ищется последняя запись регистра выше по телу, разбираются только
        бесспорные формы (`mov r,imm`, `xor r,r`, `push imm; pop r`), а затем
        путь от неё до места чтения проходится вперёд: `inc`/`dec` меняют
        значение, любая другая запись гасит ответ. Отдельно требуется, чтобы
        в этот участок не приходило управление извне -- иначе значение могло
        прийти другим путём, -- и чтобы летучий регистр не пережил `call`.

        Этого хватает ровно на ту форму, ради которой всё написано:
        `xor esi,esi; inc esi` у 0x0082263F и чтение esi аргументом на
        0x00822672, через два вызова.
        """
        order: list[Insn] = []
        walk = body
        while walk < use:
            step = self.insns.get(walk)
            if step is None:
                return None
            order.append(step)
            walk = step.end

        start = None
        value = None
        for position in range(len(order) - 1, -1, -1):
            step = order[position]
            parts = _operands(step.ops)
            if register not in self._writes(step.mnem, parts):
                continue
            if step.mnem == "mov" and len(parts) == 2 and parts[0] == register \
                    and parts[1].startswith("0x"):
                value = int(parts[1], 16) & 0xFFFFFFFF
            elif step.mnem == "xor" and len(parts) == 2 \
                    and parts[0] == parts[1] == register:
                value = 0
            elif step.mnem == "pop" and parts and parts[0] == register \
                    and position > 0 and order[position - 1].mnem == "push":
                previous = _operands(order[position - 1].ops)
                if not previous or not previous[0].startswith("0x"):
                    return None
                value = int(previous[0], 16) & 0xFFFFFFFF
            elif step.mnem in ("inc", "dec") and parts and parts[0] == register:
                # Не присваивание, а поправка: её применит проход вперёд.
                # Искать определение надо дальше вверх, иначе `xor r,r; inc r`
                # обрывается на `inc` -- ровно форма 0x0082263F.
                continue
            else:
                return None
            start = position
            break
        if start is None or value is None:
            return None

        for step in order[start + 1:]:
            parts = _operands(step.ops)
            if step.mnem == "call":
                if register in ("eax", "ecx", "edx"):
                    return None
                continue
            if register not in self._writes(step.mnem, parts):
                continue
            if step.mnem in ("inc", "dec") and parts and parts[0] == register:
                value = (value + (1 if step.mnem == "inc" else -1)) & 0xFFFFFFFF
                continue
            return None

        low, high = order[start].va, use
        for insn in self.insns.values():
            if not (insn.mnem == "jmp" or insn.mnem.startswith("j")):
                continue
            parts = _operands(insn.ops)
            if not parts or not parts[0].startswith("0x"):
                continue
            try:
                target = int(parts[0], 16)
            except ValueError:
                continue
            if low < target <= high and not (low <= insn.va < high):
                return None
        return value

    @staticmethod
    def _reads(mnem: str, ops: str, parts: list[str]) -> set[str]:
        if mnem in ("rdtsc", "rdpmc"):
            return set()
        if mnem == "lea" and _NOP_LEA.match((ops or "").replace(" ", "")):
            return set()
        # `mov edi,edi` -- двухбайтовая набивка MSVC (она же затравка под
        # горячую заплату), а не обращение к edi: 0x00460C2E стои́т ровно на
        # входе в цикл `bStringHash`. Пока приёмник вычитался из чтений
        # безусловно, форма эта была безобидна; с чтением источника по праву
        # она объявляла edi живым у 461 тела разом.
        if mnem == "mov" and len(parts) == 2 and parts[0] == parts[1]:
            return set()
        if mnem == "cpuid":
            # Читает номер листа в eax (и подлист в ecx); прежние ebx и edx
            # ему не нужны -- он их назначает.
            return {"eax", "ecx"}
        if mnem == "push":
            # `push ecx` у MSVC — ещё и «занять четыре байта»; за чтение не
            # считаем. `push DWORD PTR [ecx+4]` — считаем.
            return _mentioned(parts[0]) if parts and "[" in parts[0] else set()
        if mnem in ("xor", "sub", "sbb") and len(parts) == 2 and parts[0] == parts[1]:
            return set()
        if len(parts) == 2 and _assigns_constant(mnem, parts[0], parts[1]):
            # Присваивание константы, записанное как чтение-запись.
            return _mentioned(parts[0]) if parts and "[" in parts[0] else set()
        reads = _mentioned(ops)
        if mnem in PURE and parts and _TOKEN.fullmatch(parts[0]):
            # Приёмник тот же, но регистр стои́т и в источнике:
            # `mov ecx,DWORD PTR [ecx+0x4]` читает ecx прежде, чем его
            # записать, и перезаписью считаться не может. Того же вида
            # `lea edx,[edx+eax]` и `movzx eax,al`. `regs._pure_write` это
            # знает с 4 сентября 2026, а здесь не знал никто: 0x00454810
            # (Attrib_GetValuePtr) целиком состои́т из такой пары, и живой
            # ecx у неё не видел ни один из двух списков проверки.
            target = WHOLE[parts[0]]
            rest = ",".join(parts[1:])
            if target not in _mentioned(rest):
                reads.discard(target)
        return reads

    @staticmethod
    def _writes(mnem: str, parts: list[str]) -> set[str]:
        written: set[str] = set()
        if mnem in ("rdtsc", "rdpmc"):
            return {"eax", "edx"}
        # `cpuid` пишет все четыре ничьих разом. Без этого `mov [esi],ebx`
        # следующей же инструкцией читается как живой ebx, и 0x00816752 с
        # 0x008251BD -- обе всего лишь опрос процессора -- попадали в находки.
        if mnem == "cpuid":
            return {"eax", "ebx", "ecx", "edx"}
        if mnem in ("cdq", "cwd"):
            return {"edx"}
        if mnem in ("cwde", "cbw"):
            return {"eax"}
        if mnem in ("mul", "imul", "div", "idiv") and len(parts) <= 1:
            return {"eax", "edx"}
        if mnem in WRITE1 and parts and _TOKEN.fullmatch(parts[0]):
            written.add(WHOLE[parts[0]])
        return written


# --- соглашения нашей стороны, прочитанные из исходников -------------------

# NFS_REGPARM1 и NFS_REGPARM2 -- токены, которыми `convs._normalize_attributes`
# заменяет голое `__attribute__((regparm(N)))` в голове. Само написание
# `regparm(N)` тоже остаётся: оно встречается там, где голову никто не
# нормализовал, -- в подписи под `CodeAt<...>`, написанной прямо в скобках.
CONV = re.compile(r"\b(NFS_TAKES_[A-Z_]+"
                  r"|NFS_THISCALL|NFS_FASTCALL|NFS_REGPARM3|NFS_REGPARM2"
                  r"|NFS_REGPARM1|NFS_STDCALL"
                  r"|__thiscall|__fastcall|__stdcall|regparm\s*\(\s*[0-9]\s*\))")

_GIVES = {"NFS_THISCALL": {"ecx"}, "__thiscall": {"ecx"},
          "NFS_FASTCALL": {"ecx", "edx"}, "__fastcall": {"ecx", "edx"},
          "NFS_REGPARM3": {"eax", "edx", "ecx"},
          "NFS_REGPARM2": {"eax", "edx"}, "NFS_REGPARM1": {"eax"},
          "NFS_STDCALL": set(), "__stdcall": set(), "cdecl": set()}

_REGPARM = re.compile(r"regparm\s*\(\s*([0-9])\s*\)")

# Переходники, которые принимают регистровые аргументы: core/preserve.h,
# семейство NFS_TAKE_. Соглашения, которое отдаёт esi или edi, в C++ нет вовсе,
# поэтому такая подмена — голая функция с asm-прологом, а её «соглашение»
# записано именем: регистры в порядке передачи плюс базовое соглашение, на
# котором стоят остальные аргументы. Имя читается и с головы определения
# (маркер NFS_TAKES_…, который ни во что не разворачивается), и с макроса
# NFS_TAKE_…, который определение пишет сам.
_TAKES = re.compile(r"NFS_TAKES_([A-Z]+(?:_[A-Z]+)*?)"
                    r"_(CDECL|STDCALL|THISCALL|FASTCALL|REGPARM3)$")

_NAMESPACE = re.compile(r"\bnamespace\s+([\w:]+)\s*\{")
# Безымянный namespace: всё внутри него принадлежит своему файлу и
# столкнуться с одноимённым из чужого не может.
_ANONYMOUS = re.compile(r"\bnamespace\s*\{")
_CLASS = re.compile(r"^(?:template\s*<[^>]*>\s*)?(?:struct|class)\s+(\w+)\b",
                    re.M)
_DEFINITION = re.compile(
    r"([A-Za-z_][\w:*&<>,\s]{0,120}?)\b(\w+)\s*\(([^;{}()]|\([^()]*\))*\)"
    r"\s*(const\s*)?\{")
_KEYWORD = re.compile(r"\b(return|if|else|while|for|switch|do)\b")

# Атрибут внутри головы определения разрывает её класс символов: круглые
# скобки через [\w:*&<>,\s] не проходят, и у
# `NFS_TAKES_ESI_EDI_CDECL __attribute__((naked)) void BindClosure(…)`
# головой считалось одно слово `void`. Соглашение вырождалось в cdecl, и
# сорок два регистратора Lua числились не отдающими esi и edi — молча, без
# счётчика «не разобрано». Гасится копией текста с сохранением смещений;
# _ATTRIBUTE ниже по-прежнему читает исходный текст, ему атрибут и нужен.
_ATTRIBUTE_ANY = re.compile(r"__attribute__\s*\(\((?:[^()]|\([^()]*\))*\)\)")

# Комментарии и литералы гасятся до подсчёта скобок: иначе фигурная скобка из
# строки или из пояснения закрывает область раньше времени.
_LEXICAL = re.compile(r"//[^\n]*|/\*.*?\*/|\"(?:\\.|[^\"\\])*\"|'(?:\\.|[^'\\])*'",
                      re.S)


def _blank(text: str) -> str:
    def blanked(m: re.Match) -> str:
        return re.sub(r"[^\n]", " ", m.group(0))
    return _LEXICAL.sub(blanked, text)


def _scopes(text: str) -> tuple[list[tuple[int, int, str]],
                                list[tuple[int, int, str]]]:
    """Границы namespace и class/struct: (открывающая, закрывающая, имя).

    Раньше окружение считалось «последним `namespace`, начавшимся раньше», без
    оглядки на закрытие: `Register` в grow.cpp стоит после закрытого
    `wordvecdetail` и звалась `wordvecdetail::Register`, полное имя из
    NFS_BIND_CODE не находилось, и соглашение искалось по короткому — а коротких
    `Register` в дереве четыре, с двумя разными соглашениями.
    """
    clean = _blank(text)
    closing: dict[int, int] = {}
    stack: list[int] = []
    for index, ch in enumerate(clean):
        if ch == "{":
            stack.append(index)
        elif ch == "}" and stack:
            closing[stack.pop()] = index

    spaces: list[tuple[int, int, str]] = []
    for m in _NAMESPACE.finditer(clean):
        brace = m.end() - 1
        end = closing.get(brace)
        if end is not None:
            # Span начинается с самого слова `namespace`, а не со скобки:
            # генераторы партий кладут голову на ту же строку
            # (`namespace nfs::math {void X(...);}`), и голова стоит до
            # скобки -- без этого оставалась без пространства в полном
            # имени, и `decls` считала её объявлением-сиротой.
            spaces.append((m.start(), end, m.group(1)))

    # Безымянный namespace скрывает имя от всего дерева, а разбор его не видел
    # вовсе: файловый помощник `Ufill` в vectorinsert8.cpp ложился под тем же
    # ключом `nfs::stl::Ufill`, что и шаблон в vector.h, соглашения у них разные
    # — и двадцать шесть подмен молча уходили в «соглашение не разобрано».
    # Такой span считается классом с именем `(файл)`: имя перестаёт совпадать с
    # чужим, а внутри файла зовётся как прежде.
    classes: list[tuple[int, int, str]] = []
    for m in _ANONYMOUS.finditer(clean):
        brace = m.end() - 1
        end = closing.get(brace)
        if end is not None:
            classes.append((brace, end, "(анонимный)"))

    for m in _CLASS.finditer(clean):
        cursor = m.end()
        while cursor < len(clean) and clean[cursor] not in "{;":
            cursor += 1
        if cursor >= len(clean) or clean[cursor] == ";":
            continue  # объявление без тела
        end = closing.get(cursor)
        if end is not None:
            classes.append((cursor, end, m.group(1)))
    return spaces, classes


def _covering(position: int, spans: list[tuple[int, int, str]]) -> list[str]:
    return [name for start, end, name in spans if start < position < end]

# Атрибут разрывает голову определения (в ней нет места круглым скобкам), и
# три подмены с раздачей аргументов по регистрам оставались без соглашения.
_ATTRIBUTE = re.compile(r"__attribute__\s*\(\(\s*(regparm\s*\(\s*[0-9]\s*\))"
                        r"\s*\)\)\s*(\w+)\s*\(")
# Соглашение читается из имени макроса, а не из перечисления вариантов:
# список в core/preserve.h растёт, и забытый в перечислении вариант
# возвращался счётчиком «соглашение не разобрано» — слепой зоной, а не
# ошибкой. Так добавленный NFS_KEEP_EDX_STDCALL_R гасил одну подмену.
_PRESERVE = re.compile(r"NFS_KEEP_\w+?_(CDECL|STDCALL|THISCALL|FASTCALL"
                       r"|REGPARM3)(?:_R)?\s*\(\s*\d+\s*,"
                       r"(?:[^,]+,)?\s*(\w+)\s*,")
# Проверка обратного: макрос, объявленный в preserve.h, но не отвечающий
# форме выше, обязан быть замечен, а не пропущен молча.
_PRESERVE_DEFINE = re.compile(r"^#define\s+(NFS_(?:KEEP|TAKE)_\w+)\s*\(", re.M)
# Тот же разбор для семейства NFS_TAKE_: имя задаёт макрос, и без этого
# определение, написанное им, осталось бы без соглашения — то есть без
# регистров, ради которых макрос и заведён. Суффикс `_R` — вариант с ответом,
# и он так же необязателен здесь, как у _PRESERVE выше: без него четыре
# подмены, написанные NFS_TAKE_ESI_EAX_CDECL_R и NFS_TAKE_ESI_CDECL_R,
# числились «определений не нашлось» — то есть выпадали из проверки, и как
# раз те, ради регистровых аргументов которых макрос и написан.
_TAKE_MACRO = re.compile(r"NFS_TAKE_([A-Z]+(?:_[A-Z]+)*?)"
                         r"_(CDECL|STDCALL|THISCALL|FASTCALL|REGPARM3)"
                         r"(?:_R)?"
                         r"\s*\(\s*\d+\s*,(?:[^,]+,)?\s*(\w+)\s*,")
_ALIAS = re.compile(r"using\s+(\w+)\s*=\s*([^;]+);")
# Второй способ назвать тип функции, и в этом дереве он живёт вперемешку с
# первым: `typedef int NFS_REGPARM3 CompareFn(const char*, const char*);`.
# Пока разбор знал только `using`, одиннадцать вызовов по адресу уходили в
# счётчик «псевдоним не разрешён» — то есть из проверки выпадали вовсе.
_TYPEDEF = re.compile(r"\btypedef\s+([^;{}]*?)\b(\w+)\s*(\([^;{}]*\))\s*;")
# Третий способ назвать тип функции, и подписи он не пишет вовсе:
# `using HashStringFn = decltype(::nfs::HashString);` берёт её у объявления
# цели вместе с соглашением -- у GCC/i386 оно часть типа функции. Текст
# `decltype(...)` скобку содержит, поэтому в счётчик «псевдоним не разрешён»
# такое место не попадало: оно читалось как cdecl, и каждый вызов, правленный
# `make byname`, становился ложной находкой про непереданный ecx.
_DECLTYPE = re.compile(r"\Adecltype\s*\(\s*([:\w]+)\s*\)\Z")


def _expand_decltype(signature: str, functions: dict[str, str]) -> str | None:
    """Подпись, записанную через `decltype`, взять у объявления цели."""
    match = _DECLTYPE.match(signature.strip())
    if match is None:
        return signature
    full = match.group(1).lstrip(":")
    return functions.get(full) or functions.get(full.split("::")[-1])


def aliases(text: str) -> list[tuple[int, str, str]]:
    """(смещение, имя, тип) для каждого имени типа функции в файле.

    Оба написания приводятся к одному виду — тексту сигнатуры без имени, — и
    дальше разрешаются одинаково: ближайшим ПРЕДШЕСТВУЮЩИМ объявлением.
    """
    out = [(m.start(), m.group(1), m.group(2)) for m in _ALIAS.finditer(text)]
    for m in _TYPEDEF.finditer(text):
        # Указатель на функцию (`typedef int (*Fn)(int);`) сюда не идёт: имя
        # у него лежит внутри скобок, и разбор принял бы за имя тип возврата.
        if m.group(3).lstrip().startswith("(*"):
            continue
        out.append((m.start(), m.group(2), f"{m.group(1)}{m.group(3)}"))
    return sorted(out)
# `CodeAt` наравне с `OriginalAt`: соглашение объявляет вызывающий, и регистры
# он обязан отдать одинаково, чьё бы тело ни лежало по адресу.
#
# Суффикс целого литерала — `0x005f81d0u` — обязателен в разборе, а не
# необязателен: без него закрывающая скобка не сходилась, и вызов пропадал из
# проверки целиком. Так пропадали 3 200 вызовов из 7 107 — сорок пять
# процентов, — и молча: счётчик показывал число найденных, а не число
# написанных. Крах 3 сентября был ровно там: `0x005f81d0` объявлен в
# тогдашнем `unknown/recordconcatstack.cpp` как stdcall, тогда как оригинал
# берёт объект в ecx. Это место теперь в `protect/fe2helpers.cpp`.
_ORIGINAL_AT = re.compile(
    r"(?:OriginalAt|CodeAt)\s*<([^<>]*?)>"
    r"\s*\(\s*(0[xX][0-9a-fA-F]+)[uUlL]*\s*\)",
    re.S)
# Тот же вызов, но адрес назван именем: константой файла или нетиповым
# параметром шаблона. Раскрывает его `cppsrc.name_resolver`; имя, которое
# раскрыть нельзя, -- переменная времени выполнения, и адреса у неё нет.
_ORIGINAL_AT_NAMED = re.compile(
    r"(?:OriginalAt|CodeAt)\s*<([^<>]*?)>"
    r"\s*\(\s*([A-Za-z_]\w*)\s*\)",
    re.S)

# Имя, взятое в скобки, -- это шаблонная подмена: скобки стоя́т затем, чтобы
# запятые шаблона не разошлись по аргументам макроса, и именем они не
# являются. Без них образец не совпадал вовсе, и пятнадцать подмен
# (`WalkTable`, `VisitFields`, `CapabilityLevel`, `ConstructTwoTables`,
# `NextAfterSelf`) выпадали из проверки целиком -- не в счётчик
# «соглашение не разобрано», а мимо знаменателя, то есть незаметно.
# Ту же скобку `cppsrc`, `width` и `polarity` знают давно.
_REPLACE = re.compile(r"NFS_BIND_CODE\s*\(\s*(0x[0-9a-fA-F]+)\s*,"
                      r"\s*\(?\s*([A-Za-z_][\w:]*(?:<[^>]*>)?)\s*\)?\s*\)")


def gives(convention: str) -> set[str]:
    """Какие регистры соглашение отдаёт под аргументы."""
    m = _REGPARM.match(convention)
    if m:
        return set(("eax", "edx", "ecx")[:int(m.group(1))])
    m = _TAKES.match(convention)
    if m:
        base = "cdecl" if m.group(2) == "CDECL" else f"NFS_{m.group(2)}"
        return ({part.lower() for part in m.group(1).split("_")}
                | set(_GIVES.get(base, set())))
    return set(_GIVES.get(convention, set()))


def _convention(head: str) -> str:
    m = CONV.search(head)
    return m.group(1).replace(" ", "") if m else "cdecl"


def sources(root: Path) -> list[Path]:
    return sorted(p for p in (root / "src").rglob("*")
                  if p.suffix in (".cpp", ".h"))


def read_definitions(paths: list[Path]) -> dict[str, set[str]]:
    """Имя (короткое и с пространствами имён) -> соглашения его определений."""
    found: dict[str, set[str]] = {}

    def note(name: str, spaces: list[str], convention: str) -> None:
        # Имя кладётся под каждым суффиксом пространств: NFS_BIND_CODE пишет его
        # то полностью, то от ближайшего видимого уровня.
        found.setdefault(name, set()).add(convention)
        for cut in range(len(spaces)):
            prefix = "::".join(spaces[cut:])
            found.setdefault(f"{prefix}::{name}", set()).add(convention)

    for path in paths:
        text = path.read_text(encoding="utf-8", errors="replace")
        spaces, classes = _scopes(text)
        # Комментарии гасятся ДО поиска определений, с сохранением позиций.
        # Тот же разрыв разбора, что чинился в retval: строка «// add 0x…»
        # склеивается со следующей и читается как голова определения, а имя
        # получает второе, выдуманное соглашение и уходит в неразобранные.
        code = _blank(text)
        heads = _ATTRIBUTE_ANY.sub(
            lambda m: re.sub(r"[^\n]", " ", m.group(0)), code)

        # Голова с `__attribute__((regparm(N)))` разбирается ДВАЖДЫ: сюда она
        # приходит с погашенным атрибутом и потому выглядит cdecl, а ниже
        # `_ATTRIBUTE` читает тот же атрибут и даёт настоящее соглашение. Имя
        # получало два разных ответа, и подмена молча уходила в счётчик
        # «соглашение не разобрано»: тридцать штук, из них двадцать шесть —
        # `Ufill`. Позиции при гашении сохранены, поэтому имя узнаётся по
        # смещению.
        attributed = {m.start(2) for m in _ATTRIBUTE.finditer(code)}

        for m in _DEFINITION.finditer(heads):
            if m.start(2) in attributed:
                continue
            head = m.group(1)
            # По слову, а не по подстроке: «Shift» в списке параметров шаблона
            # содержит «if», и сорок два BitField оставались неразобранными.
            if _KEYWORD.search(head):
                continue
            # Член класса зовётся так же, как свободный шаблон рядом с ним:
            # `Ucopy` — и подмена, и статическая обёртка `Ops::Ucopy`. Пока имя
            # у них было общее, соглашение выглядело неоднозначным, и сто
            # двадцать четыре подмены выпадали из проверки.
            owner = _covering(m.start(), classes)
            name = "::".join(owner + [m.group(2)])
            note(name, _covering(m.start(), spaces), _convention(head))
        for m in _ATTRIBUTE.finditer(code):
            note(m.group(2), _covering(m.start(), spaces),
                 m.group(1).replace(" ", ""))
        for m in _PRESERVE.finditer(text):
            # Переходники из core/preserve.h: имя задаёт макрос, обычным
            # разбором определения его не видно.
            kind = m.group(1)
            convention = "cdecl" if kind == "CDECL" else f"NFS_{kind}"
            note(m.group(2), _covering(m.start(), spaces), convention)
        for m in _TAKE_MACRO.finditer(text):
            note(m.group(3), _covering(m.start(), spaces),
                 f"NFS_TAKES_{m.group(1)}_{m.group(2)}")
        for m in _PASS_MACRO.finditer(code):
            # Переходник вызова, ставший самим телом подмены: 0x0064E920 —
            # два слова на стеке, из них одно уходит дальше в eax. Снаружи
            # это cdecl без регистров; без этой строки подмена числилась
            # «определений не нашлось» и выпадала из проверки.
            # Переходник в безымянном namespace -- помощник своего файла,
            # не подмена: 0x00613800 так же зовётся переходником в
            # lua/runerror.cpp, и имя получало два определения. Владелец
            # тот же, что у обычных голов выше.
            owner = _covering(m.start(), classes)
            note("::".join(owner + [m.group(1)]),
                 _covering(m.start(), spaces), "cdecl")
    return found


_PASS_MACRO = re.compile(r"^\s*NFS_PASS_\w+?_CDECL(?:_R)?"
                         r"\s*\(\s*\d+\s*,[^,]+,\s*(\w+)\s*,", re.M)


def unreadable_preserve(root: Path) -> list[str]:
    """Макросы core/preserve.h, которых разбор выше не узнает."""
    header = root / "src" / "core" / "preserve.h"
    if not header.exists():
        return []
    text = header.read_text(encoding="utf-8", errors="replace")
    out = []
    for m in _PRESERVE_DEFINE.finditer(text):
        name = m.group(1)
        # Хвостовой `_` — помощник внутри preserve.h (NFS_TAKE_PAIR_CDECL_R_):
        # его зовут только обёртки там же, у каждой своё имя с регистрами, и
        # разбирается именно оно. Зов помощника из src/ ловит строка ниже.
        if name.endswith("_"):
            continue
        probe = name + "(0, X,"
        if not _PRESERVE.match(probe) and not _TAKE_MACRO.match(probe):
            out.append(name)
    for path in (root / "src").rglob("*"):
        if path.suffix not in (".cpp", ".h") or path.name == "preserve.h":
            continue
        body = path.read_text(encoding="utf-8", errors="replace")
        for m in _PRIVATE_USE.finditer(body):
            out.append(f"{m.group(1)} (зов помощника в {path.name})")
    return out


_PRIVATE_USE = re.compile(r"\b(NFS_(?:KEEP|TAKE)_\w+_)\s*\(")


def replacements(paths: list[Path]) -> dict[int, str]:
    out: dict[int, str] = {}
    for path in paths:
        text = path.read_text(encoding="utf-8", errors="replace")
        for m in _REPLACE.finditer(text):
            # Пробелы схлопываются. И здесь, и в retval имя режется по `<.*`,
            # а точка не ловит перевод строки: у подмены, чей список шаблонных
            # аргументов не поместился в строку, от имени оставался хвост, имя
            # не находилось, и тридцать подмен ушли в счётчики «соглашение не
            # разобрано» и «тип возврата не разобран» вместо проверки.
            out[int(m.group(1), 16)] = " ".join(m.group(2).split())
    return out


def _is_call(text: str, end: int) -> bool:
    """Стоя́т ли за `CodeAt<...>(адрес)` скобки вызова."""
    index = end
    while index < len(text) and text[index] in " \t\r\n":
        index += 1
    return index < len(text) and text[index] == "("


def call_sites(
        paths: list[Path],
        root: Path) -> tuple[list[tuple[int, str, str]], int, int]:
    """Каждый `OriginalAt<...>(адрес)(...)`: адрес, соглашение, файл.

    Скобки в конце существенны. `CodeAt<Fn>(адрес)` без них — не вызов, а
    ВЗЯТИЕ АДРЕСА: указатель уходит аргументом дальше, и зовёт по нему чужой
    код со своими регистрами. Вопрос этой проверки — «отдаёт ли наше место
    вызова то, что оригинал читает», — такому месту задать нельзя вовсе:
    места вызова там нет. Восемь аксессоров `bound74bc20.cpp` (0x0073D970..
    0x0073D9E0) числились непереданным `ecx` именно так: их адреса едут
    пятым аргументом в 0x0073E090, и `ecx` им кладёт он сам на 0x0073E0C0.
    Число таких мест печатается рядом с ответом: пропущенное молча, оно
    сделало бы следующую настоящую находку неотличимой от разобранной.
    """
    sites: dict[tuple[int, str, str], None] = {}
    unresolved = 0
    taken = 0
    # Адрес, названный именем, разбирается наравне с литералом: константа
    # файла и нетиповой параметр шаблона. До 7 сентября 2026 таких вызовов
    # было 443 и не видел их никто -- см. `cppsrc.name_resolver`.
    insts = cppsrc.instantiations(root / "src")
    # Вызов по имени (`Named<Fn>(&Тело)`) -- тот же вызов по адресу тела в
    # `NFS_BIND_CODE`; см. `cppsrc.NAMED_CALL`.
    bodies = cppsrc.replaced_bodies(root / "src")
    from . import convs as convsmod
    functions = convsmod.declared_functions(paths)
    for path in paths:
        text = strip_comments(
            path.read_text(encoding="utf-8", errors="replace"))
        alias_list = aliases(text)
        resolve = cppsrc.name_resolver(text, insts)
        named = cppsrc.named_resolver(text, bodies)
        for m in itertools.chain(_ORIGINAL_AT.finditer(text),
                                 _ORIGINAL_AT_NAMED.finditer(text),
                                 cppsrc.NAMED_CALL.finditer(text)):
            if not _is_call(text, m.end()):
                taken += 1
                continue
            signature = m.group(1).strip()
            # Псевдоним берётся ближайший ПРЕДШЕСТВУЮЩИЙ: `using Fn = ...`
            # объявляется заново в каждой функции, и словарь по имени взял бы
            # последний в файле — с чужим соглашением.
            for _ in range(8):
                nearest = None
                # Псевдоним объявляется коротким именем, а зовётся бывает
                # с пространством: `using AssignFn = …` в xlendetail, а на
                # месте вызова `OriginalAt<xlendetail::AssignFn>`. Сначала
                # ищется точное совпадение, и только потом — по последнему
                # звену: иначе два одноимённых псевдонима из разных
                # пространств одного файла слились бы.
                short = signature.rsplit("::", 1)[-1]
                for start, name, value in alias_list:
                    if start < m.start() and name == signature:
                        nearest = value
                if nearest is None:
                    for start, name, value in alias_list:
                        if start < m.start() and name == short:
                            nearest = value
                if nearest is None:
                    break
                signature = nearest.strip()
            signature = _expand_decltype(signature, functions) or ""
            if "(" not in signature:
                unresolved += 1
                continue
            written = m.group(2)
            if m.re is cppsrc.NAMED_CALL:
                addresses = named(written, m.start())
            elif written.lower().startswith("0x"):
                addresses = [int(written.rstrip("uUlL"), 16)]
            else:
                addresses = resolve(written, m.start())
            for address in addresses:
                key = (address, _convention(signature),
                       str(path.relative_to(root)))
                sites[key] = None
    return sorted(sites), unresolved, taken


def load_baseline(path: Path) -> set[tuple[int, str]]:
    """Законный остаток: строка «0xАДРЕС регистр» гасит ровно одну пару."""
    out: set[tuple[int, str]] = set()
    if not path.exists():
        return out
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        parts = line.split()
        if len(parts) >= 2:
            out.add((int(parts[0], 16), parts[1]))
    return out

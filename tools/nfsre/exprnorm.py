"""Приведение двух выражений к одному виду.

Оригинал и наша сборка считают одно и то же разными идиомами: MSVC любит
`sub; neg; sbb; inc`, GCC -- `cmp; sete`. Пока это разный текст, настоящая
инверсия ветвей тонет среди мнимых расхождений. Здесь только правила,
сохраняющие смысл.
"""
from .symeval import show, imm, negate, NEG

TRUE = ("bool", True)
FALSE = ("bool", False)

def _imm(e):
    return isinstance(e, tuple) and e[0] == "imm"


def _width(e):
    """Ширина чтения в битах, если её видно; иначе None."""
    if not isinstance(e, tuple):
        return None
    if e[0] == "load":
        return e[1] * 8
    if e[0] == "byte":
        return 8
    if e[0] == "word":
        return 16
    return None


def _bits(e, depth: int = 0):
    """Сколько младших битов значения могут быть ненулевыми, если это видно.

    Нужна там, где одна сторона дописывает частичный регистр поверх старого
    значения, а другая -- нет. `mov al,X; and al,1` у MSVC оставляет в eax
    старшие биты того, что там лежало, и это важно ровно до тех пор, пока
    они могли быть ненулевыми. У `(x >> 9)` шириной в слово их всего семь.
    """
    if depth > 12 or not isinstance(e, tuple):
        return None
    k = e[0]
    if k == "imm":
        return e[1].bit_length()
    if k == "load":
        return e[1] * 8
    if k == "byte":
        return 8
    if k == "word":
        return 16
    if k == "zx":
        return _bits(e[1], depth + 1)
    if k in ("shr",) and _imm(e[2]):
        inner = _bits(e[1], depth + 1)
        return None if inner is None else max(0, inner - e[2][1])
    if k == "and":
        parts = [_bits(x, depth + 1) for x in e[1:]]
        parts = [p for p in parts if p is not None]
        return min(parts) if parts else None
    if k in ("or", "xor", "sel"):
        parts = [_bits(x, depth + 1) for x in (e[1:] if k != "sel" else e[2:])]
        if any(p is None for p in parts):
            return None
        return max(parts)
    return None



def _unnarrow(e, mask: int, depth: int = 0):
    """Снять сужения, которые маска и так съедает; None -- если нечего снимать.

    Снимаются `byte` и `word`, чья ширина не у́же маски. Спуск разрешён через
    операции, у которых младшие биты ответа зависят только от младших битов
    операндов: побитовые, сложение, вычитание, умножение и отрицание. Через
    `shr`, `sar`, `sel`, `load` и расширения спускаться нельзя -- там старшие
    биты в ответ попадают.
    """
    if depth > 8 or not isinstance(e, tuple):
        return None
    k = e[0]
    if k == "byte" and mask <= 0xff:
        return _unnarrow(e[1], mask, depth + 1) or e[1]
    if k == "word" and mask <= 0xffff:
        return _unnarrow(e[1], mask, depth + 1) or e[1]
    if k in ("not", "neg", "and", "or", "xor", "add", "sub", "mul"):
        parts = [_unnarrow(x, mask, depth + 1) for x in e[1:]]
        if any(p is not None for p in parts):
            return (k,) + tuple(p if p is not None else x
                                for p, x in zip(parts, e[1:]))
    return None


def simp(e):
    if not isinstance(e, tuple):
        return e
    for _ in range(24):
        new = _once(e)
        if show(new) == show(e):
            return new
        e = new
    return e

def _once(e):
    if not isinstance(e, tuple):
        return e
    k = e[0]
    e = (k,) + tuple(_once(x) for x in e[1:])
    k = e[0]

    # -- сужение ширины ------------------------------------------------
    if k in ("byte", "word"):
        w = 0xff if k == "byte" else 0xffff
        x = e[1]
        if _imm(x):
            return imm(x[1] & w)
        if isinstance(x, tuple):
            if x[0] == "setbyte" and k == "byte":
                return x[2]
            if x[0] == "setbyte" and k == "word":
                return e
            if x[0] == "setword":
                # `mov ax,X` кладёт X в младшее слово; читаем его обратно --
                # получаем X, а не то, что лежало в регистре раньше.
                return x[2] if k == "word" else ("byte", x[2], "al")
            if x[0] == "load":
                return ("load", 1 if k == "byte" else 2, x[2])
            if x[0] in ("zx", "sx"):
                return (k, x[1]) if k != "byte" else ("byte", x[1], "al")
            if x[0] in ("and", "or", "xor", "add", "sub"):
                if k == "byte":
                    return (x[0], ("byte", x[1], "al"), ("byte", x[2], "al"))
                return (x[0], ("word", x[1]), ("word", x[2]))
            if x[0] == "sel" and _imm(x[2]) and _imm(x[3]):
                return ("sel", x[1], imm(x[2][1] & w), imm(x[3][1] & w))
            if x[0] == "sel":
                # Сужение проходит внутрь обеих ветвей: выбор от него не
                # зависит, а ветви от него упрощаются.
                narrow = (lambda v: ("byte", v, "al")) if k == "byte" \
                    else (lambda v: ("word", v))
                return ("sel", x[1], narrow(x[2]), narrow(x[3]))
    if k in ("zx", "sx"):
        x = e[1]
        if _imm(x):
            return x
        if isinstance(x, tuple) and x[0] == "load" and x[1] in (1, 2):
            return x if k == "zx" else e
        if isinstance(x, tuple) and x[0] == "sel":
            return x
    # Частичная запись поверх значения, у которого старших битов и так нет,
    # -- это просто значение. Так `TestBit_7647b0` у MSVC собирает ответ в
    # `al` поверх уже сдвинутого слова, а GCC пишет `ax` целиком: одиннадцать
    # расхождений об одном и том же бите.
    if k == "setbyte" and (_bits(e[1]) or 32) <= 8:
        return e[2]
    if k == "setword" and (_bits(e[1]) or 32) <= 16:
        return e[2]
    # `and` с нулевой маской -- ноль при любой ширине и любом адресе.
    # Оригинал гасит поле записью `and DWORD PTR [..],0`, наш GCC --
    # пересылкой нуля (`mov DWORD PTR [..],0`): значение одно, а до этого
    # правила сужение ниже успевало превратить сторону оригинала в
    # `and [(адрес):1],0` -- чтение байта, которого наша сторона не делала.
    # Ячейка различается слотом, а не значением, так что адреса под маской
    # здесь не теряются: ключ слота строится раньше значения.
    if k == "and" and _imm(e[2]) and e[2][1] == 0:
        return imm(0)
    # Маска меньше слова читает из памяти ровно столько, сколько ей нужно:
    # у little-endian младший байт лежит по тому же адресу.
    if k == "and" and _imm(e[2]) and isinstance(e[1], tuple) \
            and e[1][0] == "load" and e[1][1] == 4:
        if e[2][1] <= 0xff:
            return ("and", ("load", 1, e[1][2]), e[2])
        if e[2][1] <= 0xffff:
            return ("and", ("load", 2, e[1][2]), e[2])
    if k == "and" and _imm(e[2]) and isinstance(e[1], tuple):
        if e[1][0] == "setbyte" and e[2][1] <= 0xff:
            return ("and", e[1][2], e[2])
        if e[1][0] == "setword" and e[2][1] <= 0xffff:
            return ("and", e[1][2], e[2])
    # Маска поверх умножения на степень двойки -- это та же маска под ним.
    # MSVC берёт младшие биты и умножает (`and 3; mul 0x10`), GCC умножает и
    # маскирует уже сдвинутое (`mul 0x10; and 0x30`); величина одна, а вид
    # разный, и слот памяти по такому адресу выглядел «пишем только мы» с
    # одной стороны и «пишет только оригинал» с другой -- то есть одно
    # расхождение считалось за два. Приводится к виду MSVC: маска внутрь,
    # потому что под ней уже стои́т сужение ширины чтения из памяти строкой
    # выше, и `[a:4] & 3` становится `[a:1] & 3` только там.
    if k == "and":
        for mask, other in ((e[2], e[1]), (e[1], e[2])):
            if not (_imm(mask) and isinstance(other, tuple)
                    and other[0] == "mul" and _imm(other[2])):
                continue
            step = other[2][1]
            if step <= 0 or step & (step - 1):
                continue
            shift = step.bit_length() - 1
            if mask[1] <= 0 or mask[1] & (step - 1):
                continue
            return ("mul", ("and", other[1], imm(mask[1] >> shift)), other[2])
    if k == "byte" and (_bits(e[1]) or 32) <= 8:
        return e[1]
    if k == "word" and (_bits(e[1]) or 32) <= 16:
        return e[1]
    if k == "setword":
        old, v = e[1], e[2]
        if isinstance(old, tuple) and old[0] == "setword":
            return ("setword", old[1], v)
        if _imm(old) and old[1] == 0:
            return imm(v[1] & 0xffff) if _imm(v) else ("word", v)
    if k == "setbyte":
        old, v = e[1], e[2]
        if isinstance(old, tuple) and old[0] == "setbyte":
            return ("setbyte", old[1], v)
        if _imm(old) and old[1] == 0 and isinstance(v, tuple) and v[0] == "sel" \
                and _imm(v[2]) and _imm(v[3]) and v[2][1] < 256 and v[3][1] < 256:
            return v
        if _imm(old) and old[1] == 0 and _imm(v):
            return imm(v[1] & 0xff)

    # -- алгебра -------------------------------------------------------
    if k == "fsubr":
        return ("fsub", e[2], e[1])
    if k == "fdivr":
        return ("fdiv", e[2], e[1])
    if k in ("fadd", "fmul"):
        a, b = show(e[1]), show(e[2])
        if a > b:
            return (k, e[2], e[1])
    if k == "imul":
        return ("mul",) + tuple(e[1:])
    if k == "mul" and _imm(e[1]) and _imm(e[2]):
        return imm(e[1][1] * e[2][1])
    if k == "mul" and _imm(e[2]) and isinstance(e[1], tuple) \
            and e[1][0] == "mul" and _imm(e[1][2]):
        return ("mul", e[1][1], imm(e[1][2][1] * e[2][1]))
    if k == "mul" and _imm(e[2]) and e[2][1] == 1:
        return e[1]
    if k == "mul" and _imm(e[1]) and e[1][1] == 1:
        return e[2]
    if k == "sar" and _imm(e[2]) and e[2][1] == 31 \
            and isinstance(e[1], tuple) and e[1][0] == "sx":
        w = _width(e[1][1])
        if w:
            # Знак, размазанный по всему слову: это маска «бит установлен».
            # MSVC добывал тот же бит сдвигом вправо, и без общего вида
            # два одинаковых смещения выглядели разными.
            top = ("and", e[1][1], imm(1 << (w - 1)))
            return ("sel", ("cond", "!=", top, imm(0)), imm(-1), imm(0))
    if k == "shr" and _imm(e[2]) and isinstance(e[1], tuple) \
            and e[1][0] == "and" and (_imm(e[1][1]) or _imm(e[1][2])):
        # Маска у `and` бывает с любой стороны: коммутативная сортировка
        # ставит её слева, когда второй операнд длиннее по тексту.
        mask = e[1][1][1] if _imm(e[1][1]) else e[1][2][1]
        bit = mask.bit_length() - 1 if mask and mask & (mask - 1) == 0 else -1
        if bit >= e[2][1]:
            return ("sel", ("cond", "!=", e[1], imm(0)),
                    imm(1 << (bit - e[2][1])), imm(0))
    if k == "sub" and e[1] == e[2]:
        return imm(0)
    if k == "sub" and _imm(e[2]):
        return ("add", e[1], imm(-e[2][1]))
    if k == "and" and _imm(e[2]) and isinstance(e[1], tuple) \
            and e[1][0] == "load":
        want = 1 if e[2][1] <= 0xff else (2 if e[2][1] <= 0xffff else 4)
        if want < e[1][1]:
            # Младший байт двойного слова и байт по тому же адресу -- одно и
            # то же. Оригинал читал слово целиком, мы -- байтом; под маской
            # разницы нет, а по тексту слоты расходились.
            return ("and", ("load", want, e[1][2]), e[2])
    if k == "or" and _imm(e[1]) and e[1][1] == 0xffffffff:
        return e[1]
    if k == "or" and _imm(e[2]) and e[2][1] == 0xffffffff:
        return e[2]
    if k == "and" and isinstance(e[1], tuple) and e[1][0] == "sel" \
            and _imm(e[1][2]) and _imm(e[1][3]) \
            and {e[1][2][1], e[1][3][1]} == {0xffffffff, 0}:
        s = e[1]
        yes, no = (e[2], imm(0)) if s[2][1] == 0xffffffff else (imm(0), e[2])
        return ("sel", s[1], yes, no)
    if k == "and" and isinstance(e[1], tuple) and e[1][0] == "setbyte" \
            and _imm(e[2]) and 0 <= e[2][1] <= 0xff:
        return ("and", e[1][2], e[2])
    # арифметика над готовым выбором сворачивается в обе ветви
    if k in ("shl", "sal", "shr", "sar", "or", "xor", "add", "sub", "mul") \
            and isinstance(e[1], tuple) and e[1][0] == "sel" \
            and _imm(e[1][2]) and _imm(e[1][3]) and _imm(e[2]) \
            and not (k in ("shl", "sal", "shr", "sar") and e[2][1] < 0):
        s, n = e[1], e[2][1]
        def apply(v):
            if k in ("shl", "sal"):
                return v << n
            if k == "shr":
                return (v & 0xffffffff) >> n
            if k == "sar":
                s = v - 0x100000000 if v & 0x80000000 else v
                return s >> n
            if k == "or":
                return v | n
            if k == "xor":
                return v ^ n
            if k == "add":
                return v + n
            if k == "sub":
                return v - n
            return v * n
        return ("sel", s[1], imm(apply(s[2][1])), imm(apply(s[3][1])))
    # (x >> n) & m  ->  (x & (m << n)) >> n: маска возвращается на своё место
    if k == "and" and isinstance(e[1], tuple) and e[1][0] in ("shr", "sar") \
            and _imm(e[1][2]) and _imm(e[2]) and e[1][0] == "shr" \
            and (e[2][1] << e[1][2][1]) <= 0xffffffff:
        n = e[1][2][1]
        return ("shr", ("and", e[1][1], imm(e[2][1] << n)), imm(n))
    if k == "add" and _imm(e[2]) and isinstance(e[1], tuple) \
            and e[1][0] == "sel" and _imm(e[1][2]) and _imm(e[1][3]):
        s = e[1]
        return ("sel", s[1], imm(s[2][1] + e[2][1]), imm(s[3][1] + e[2][1]))
    if k == "add" and _imm(e[1]) and isinstance(e[2], tuple) \
            and e[2][0] == "sel" and _imm(e[2][2]) and _imm(e[2][3]):
        s = e[2]
        return ("sel", s[1], imm(s[2][1] + e[1][1]), imm(s[3][1] + e[1][1]))
    if k == "neg" and isinstance(e[1], tuple) and e[1][0] == "sel" \
            and _imm(e[1][2]) and _imm(e[1][3]):
        s = e[1]
        return ("sel", s[1], imm(-s[2][1]), imm(-s[3][1]))
    if k == "and" and isinstance(e[1], tuple) and e[1][0] == "sel" \
            and _imm(e[1][2]) and _imm(e[1][3]) and _imm(e[2]):
        s, mask = e[1], e[2][1]
        return ("sel", s[1], imm(s[2][1] & mask), imm(s[3][1] & mask))

    if k == "add":
        # Сумма собирается в «слагаемые с кратностями плюс одно число»:
        # (x+(-4))+0xc и x+8 обязаны быть одним текстом, иначе стек до пролога
        # и после -- разный; а x*16+x*2+x и x*0x13 -- одно число, но MSVC
        # писал первое умножением, GCC второе сдвигами, и по тексту они
        # расходились.
        terms, total = {}, 0
        stack = [e]
        while stack:
            x = stack.pop()
            if isinstance(x, tuple) and x[0] == "add":
                stack.extend(x[1:])
                continue
            if _imm(x):
                total += x[1]
                continue
            body, mult = x, 1
            if isinstance(x, tuple) and x[0] == "mul" and _imm(x[2]):
                body, mult = x[1], x[2][1]
            elif isinstance(x, tuple) and x[0] == "mul" and _imm(x[1]):
                body, mult = x[2], x[1][1]
            key = show(body)
            have = terms.get(key)
            terms[key] = (body, (have[1] if have else 0) + mult)
        parts = []
        for key in sorted(terms):
            body, mult = terms[key]
            mult &= 0xffffffff
            if mult == 0:
                continue
            parts.append(body if mult == 1 else ("mul", body, imm(mult)))
        chosen = [p for p in parts
                  if isinstance(p, tuple) and p[0] == "sel"]
        if len(chosen) == 1:
            # Выбор внутри суммы поднимается наружу целиком.
            # Раздавать сумму по веткам по одному слагаемому нельзя: порядок
            # слагаемых у двух сторон разный, и они застревают на полпути.
            s = chosen[0]
            rest = [p for p in parts if p is not s]
            if total & 0xffffffff:
                rest.append(imm(total))
            base = None
            for q in sorted(rest, key=show):
                base = q if base is None else ("add", base, q)
            if base is None:
                return ("sel", s[1], s[2], s[3])
            return ("sel", s[1], ("add", base, s[2]), ("add", base, s[3]))
        if total & 0xffffffff:
            parts.append(imm(total))
        out = None
        for q in sorted(parts, key=show):
            out = q if out is None else ("add", out, q)
        if out is None:
            out = imm(0)
        if show(out) != show(e):
            return out
    if k in ("and", "or", "xor", "fadd", "fmul"):
        a, b = show(e[1]), show(e[2])
        if a > b:
            return (k, e[2], e[1])
    # одинаковое условие в обеих частях операции -- это выбор снаружи
    if k in ("add", "sub", "or", "and", "xor", "mul") \
            and isinstance(e[1], tuple) and e[1][0] == "sel" \
            and isinstance(e[2], tuple) and e[2][0] == "sel" \
            and show(e[1][1]) == show(e[2][1]):
        return ("sel", e[1][1], (k, e[1][2], e[2][2]), (k, e[1][3], e[2][3]))

    if k == "sel" and isinstance(e[1], tuple) and e[1][0] == "cond" \
            and _imm(e[1][2]) and _imm(e[1][3]):
        held = _decide(e[1][1], e[1][2][1], e[1][3][1])
        if held is not None:
            return e[2] if held else e[3]
    if k in ("mul", "imul") and _imm(e[2]) and isinstance(e[1], tuple):
        # Умножение на число раскрывается по сумме и по выбору. Оригинал
        # умножал сумму целиком, GCC разнёс слагаемые -- одно и то же число,
        # но по тексту два разных выражения.
        if e[1][0] == "add":
            return ("add", (k, e[1][1], e[2]), (k, e[1][2], e[2]))
        if e[1][0] == "sel":
            return ("sel", e[1][1], (k, e[1][2], e[2]), (k, e[1][3], e[2]))
    if k in ("mul", "imul") and _imm(e[1]) and isinstance(e[2], tuple) \
            and e[2][0] in ("add", "sel"):
        return (k, e[2], e[1])
    if k == "sel" and e[2] == e[3]:
        # Обе ветви дают одно и то же -- условие ни на что не влияет. У
        # оригинала так выходит, когда MSVC развёл по веткам две одинаковые
        # записи нуля, а GCC свёл их в одну.
        return e[2]
    # -- избыточный выбор ------------------------------------------------
    # `x != 0 ? x : 0` -- это просто `x`. MSVC такое оставлял: у него ветвь
    # уже была нужна для записи полей, и ответ он собирал в ней же.
    if k == "sel" and _imm(e[3]) and e[3][1] == 0 \
            and e[1][0] == "cond" and e[1][1] == "!=" \
            and _imm(e[1][3]) and e[1][3][1] == 0 \
            and show(e[1][2]) == show(e[2]):
        return e[2]
    # Выбор по условию, уже решённому выше по дереву. Внутри своей ветви
    # условие известно, и повторная проверка сворачивается в ответ. MSVC
    # такие оставлял, GCC сворачивал сам: `CursorAt_5e1a30` перепроверяет
    # `[ecx+0xc] != 0` через две ветви после того, как уже вошла по нему.
    # Смотреть только на прямого потомка мало -- вложенность бывает глубже.
    if k == "sel" and isinstance(e[1], tuple) and e[1][0] == "cond":
        yes = _assume(e[2], show(e[1]), show(negate(e[1])))
        no = _assume(e[3], show(negate(e[1])), show(e[1]))
        if yes is not e[2] or no is not e[3]:
            return ("sel", e[1], yes, no)

    if k == "sel" and isinstance(e[1], tuple) and e[1][0] == "cond":
        # `c ? A : B` и `!c ? B : A` -- один выбор; берём меньшую по тексту
        other = negate(e[1])
        if show(other) < show(e[1]):
            return ("sel", other, e[3], e[2])
    if k == "sel" and isinstance(e[1], tuple) and e[1][0] == "cond" \
            and e[1][1] in ("==", "!="):
        what, val, op = e[1][2], e[1][3], e[1][1]
        if len(show(what)) < len(show(val)):
            what, val = val, what
        if op == "==":
            return ("sel", e[1], _subst(e[2], what, val), e[3])
        return ("sel", e[1], e[2], _subst(e[3], what, val))

    # Сдвиг влево на константу -- это умножение: `lea edi,[eax*8]` у MSVC
    # против `shl` у GCC. Приводится к умножению, потому что вокруг него уже
    # собрана вся остальная алгебра.
    if k in ("shl", "sal") and _imm(e[2]) and 0 < e[2][1] < 31:
        return ("mul", e[1], imm(1 << e[2][1]))

    # Один бит как ноль-или-один. MSVC сдвигает его вниз и маскирует
    # (`shr; and al,1`), GCC проверяет маску на месте (`test; setne`).
    # Приводится к сдвинутому виду -- он короче и не зависит от разрядности.
    if k == "sel" and _imm(e[2]) and _imm(e[3]) and {e[2][1], e[3][1]} == {0, 1} \
            and isinstance(e[1], tuple) and e[1][0] == "cond" \
            and e[1][1] in ("==", "!=") and _imm(e[1][3]) and e[1][3][1] == 0 \
            and isinstance(e[1][2], tuple) and e[1][2][0] == "and":
        inner = e[1][2]
        mask = inner[2] if _imm(inner[2]) else (inner[1] if _imm(inner[1]) else None)
        what = inner[1] if _imm(inner[2]) else inner[2]
        if mask is not None and mask[1] > 0 and (mask[1] & (mask[1] - 1)) == 0:
            bit = ("and", ("shr", what, imm(mask[1].bit_length() - 1)), imm(1))
            hot = (e[1][1] == "!=") == (e[2][1] == 1)
            return bit if hot else ("xor", bit, imm(1))
    # Маска в один бит снимает сужение: `al & 1` и `eax & 1` -- один бит.
    if k == "and" and _imm(e[2]) and e[2][1] <= 0xff \
            and isinstance(e[1], tuple) and e[1][0] == "byte":
        return ("and", e[1][1], e[2])
    # То же сужение, стоящее не прямо под маской, а под арифметикой, которая
    # старшие биты вниз не тянет. MSVC сужает у самой операции (`shr eax,6;
    # not al; and al,1`), GCC считает во всю ширину и маскирует в конце
    # (`shr; not %eax; and $0x1`); величина после маски одна, вид разный.
    # Спуск идёт только через те узлы, у которых младшие N бит ответа зависят
    # ровно от младших N бит операндов -- через сдвиг вправо, выбор и чтение
    # памяти он не идёт по построению.
    if k == "and" and _imm(e[2]) and isinstance(e[1], tuple):
        thin = _unnarrow(e[1], e[2][1])
        if thin is not None:
            return ("and", thin, e[2])

    # Условие, которое само зависит от выбора: GCC переставляет два зажима
    # подряд, и `x<0 ? 0 : (x<2001 ? x : 2000)` у оригинала превращается в
    # `y<0 ? 0 : y` при `y = (x<2001 ? x : 2000)`. Ответ тот же, запись
    # разная. Выбор поднимается наружу, и обе стороны приходят к дереву по
    # одним и тем же первичным условиям.
    if k == "sel":
        inner = _sel_inside(e[1])
        if inner is not None and len(show(e)) < 4000:
            return ("sel", inner[1], _subst(e, inner, inner[2]),
                    _subst(e, inner, inner[3]))

    # -- знаковый бит --------------------------------------------------
    # Обоим компиляторам нужно «0 или 1 по знаку», и берут они его от разных
    # величин: MSVC -- от уже сдвинутого или умноженного, GCC -- от самого
    # делимого. Арифметический сдвиг знак сохраняет, умножение на
    # положительную константу -- тоже, поэтому все они об одном.
    if k == "shr" and _imm(e[2]) and e[2][1] == 31 and isinstance(e[1], tuple):
        inner = e[1]
        if inner[0] == "sar" and _imm(inner[2]) and 0 < inner[2][1] < 31:
            return ("shr", inner[1], e[2])
        if inner[0] == "mulhi_s" and _imm(inner[1]) and 0 < inner[1][1] < (1 << 31):
            return ("shr", inner[2], e[2])
        if inner[0] == "mulhi_s" and _imm(inner[2]) and 0 < inner[2][1] < (1 << 31):
            return ("shr", inner[1], e[2])
    # `x >>s 31` -- это 0 или -1; вычесть его значит прибавить 0 или 1.
    if k == "sub" and isinstance(e[2], tuple) and e[2][0] == "sar" \
            and _imm(e[2][2]) and e[2][2][1] == 31:
        return ("add", e[1], ("shr", e[2][1], imm(31)))

    # -- условия -------------------------------------------------------
    if k == "cond":
        op, a, b = e[1], e[2], e[3]
        w = _width(a) or _width(b)
        if w and w < 32:
            mask = (1 << w) - 1
            if _imm(b) and b[1] > mask:
                return ("cond", op, a, imm(b[1] & mask))
            if _imm(a) and a[1] > mask:
                return ("cond", op, imm(a[1] & mask), b)
        if op in ("==", "!=") and isinstance(a, tuple) and a[0] == "sub" \
                and _imm(b) and b[1] == 0:
            return ("cond", op, a[1], a[2])
        # То же для `xor`: MSVC сравнивает через `cmp`, GCC складывает
        # разницу битов и смотрит на ноль. Предикат один и тот же.
        if op in ("==", "!=") and isinstance(a, tuple) and a[0] == "xor" \
                and _imm(b) and b[1] == 0:
            return ("cond", op, a[1], a[2])
        # Знаковый бит разности -- это и есть «меньше нуля», когда вычитается
        # ноль: `test x,x; js` у MSVC против `cmp x,0; jl` у GCC. При ненулевом
        # втором операнде равенства нет -- `js` смотрит SF, `jl` смотрит
        # SF != OF, и на переполнении они расходятся, -- поэтому правило
        # сужено до нуля намеренно.
        # Ноль после сдвига вправо не зависит от того, арифметический он или
        # логический: у отрицательного значения ответ отрицателен в одном
        # случае и велик в другом, но нулём не станет ни там, ни там.
        if op in ("==", "!=") and isinstance(a, tuple) and a[0] == "sar" \
                and _imm(a[2]) and _imm(b) and b[1] == 0:
            return ("cond", op, ("shr", a[1], a[2]), b)
        if op in ("neg", "nonneg") and _imm(b) and b[1] == 0:
            return ("cond", "<s" if op == "neg" else ">=s", a, b)
        # Строгое против нестрогого: `jle k` и `jl k+1` -- одно условие.
        # Нестрогое приводится к строгому; края (0x7fffffff со знаком,
        # 0xffffffff без) пропускаются -- там прибавление переполняет.
        if _imm(b):
            tighten = {"<=s": ("<s", 0x7fffffff), ">s": (">=s", 0x7fffffff),
                       "<=u": ("<u", 0xffffffff), ">u": (">=u", 0xffffffff)}
            if op in tighten and b[1] != tighten[op][1]:
                return ("cond", tighten[op][0], a, imm(b[1] + 1))
        if op in ("==", "!=") and isinstance(a, tuple) and a[0] == "sub" \
                and _imm(a[2]) and _imm(b):
            return ("cond", op, a[1], imm(b[1] + a[2][1]))
        if op in ("==", "!=") and isinstance(a, tuple) and a[0] == "add" and _imm(b):
            if _imm(a[2]):
                return ("cond", op, a[1], imm(b[1] - a[2][1]))
            if _imm(a[1]):
                return ("cond", op, a[2], imm(b[1] - a[1][1]))
        # (c ? 1 : 0) сравнили с нулём
        if isinstance(a, tuple) and a[0] == "sel" and _imm(b) \
                and _imm(a[2]) and _imm(a[3]):
            hit = {a[2][1], a[3][1]}
            if b[1] in hit and len(hit) == 2:
                yes = (a[2][1] == b[1])
                if op == "==":
                    return a[1] if yes else negate(a[1])
                if op == "!=":
                    return negate(a[1]) if yes else a[1]
        fflip = {"<f": ">f", ">f": "<f", "<=f": ">=f", ">=f": "<=f",
                 "!<f": "!>f", "!>f": "!<f", "!<=f": "!>=f", "!>=f": "!<=f",
                 "==f": "==f", "!=f": "!=f", "?f": "?f", "!?f": "!?f",
                 "<>f": "<>f", "!<>f": "!<>f"}
        if op in fflip and show(a) > show(b):
            return ("cond", fflip[op], b, a)
        flip = {"==": "==", "!=": "!=", "<s": ">s", ">s": "<s",
                "<=s": ">=s", ">=s": "<=s", "<u": ">u", ">u": "<u",
                "<=u": ">=u", ">=u": "<=u"}
        if op in flip and (_imm(a) and not _imm(b)
                           or not _imm(a) and not _imm(b) and show(a) > show(b)):
            return ("cond", flip[op], b, a)
        # (x & k) == k при одном бите -- это просто «бит стоит»
        if op == "==" and isinstance(a, tuple) and a[0] == "and" and _imm(b) \
                and b[1] > 0 and (b[1] & (b[1] - 1)) == 0 \
                and (_imm(a[1]) and a[1][1] == b[1] or _imm(a[2]) and a[2][1] == b[1]):
            return ("cond", "!=", a, imm(0))
        # сдвинутая маска: младшие биты нулевые, поэтому сдвиг не меняет «ноль ли»
        if op in ("==", "!=") and isinstance(a, tuple) and a[0] in ("shr", "sar") \
                and _imm(a[2]) and _imm(b) and b[1] == 0 \
                and isinstance(a[1], tuple) and a[1][0] == "and":
            mask = a[1][1] if _imm(a[1][1]) else (a[1][2] if _imm(a[1][2]) else None)
            if mask is not None and mask[1] % (1 << a[2][1]) == 0:
                return ("cond", op, a[1], imm(0))
        # диапазон: (x - k) <=u n  ->  x in {k..k+n}
        if op in ("<=u", "<u") and _imm(b):
            n = b[1] if op == "<=u" else b[1] - 1
            base, inner = None, None
            if isinstance(a, tuple) and a[0] == "add" and _imm(a[2]):
                base, inner = -a[2][1], a[1]
            elif isinstance(a, tuple) and a[0] == "sub" and _imm(a[2]):
                base, inner = a[2][1], a[1]
            if base is not None and n == 0:
                return ("cond", "==", inner, imm(base))
            if base is not None and 0 <= n <= 8:
                if n == 0:
                    return ("cond", "==", inner, imm(base))
                return ("inset", inner, tuple(range(base, base + n + 1)))
            if base is None and 0 <= n <= 8 and not _imm(a):
                if n == 0:
                    return ("cond", "==", a, imm(0))
                return ("inset", a, tuple(range(0, n + 1)))
    return e




def _sel_inside(e, depth: int = 0):
    """Первый выбор, спрятанный внутри условия."""
    if depth > 8 or not isinstance(e, tuple) or e[0] == "imm":
        return None
    if e[0] == "sel":
        return e
    for x in e[1:]:
        if isinstance(x, tuple):
            hit = _sel_inside(x, depth + 1)
            if hit is not None:
                return hit
    return None


def _assume(e, known: str, denied: str):
    """Свернуть выборы по условию, чья истинность на этом пути уже решена."""
    if not isinstance(e, tuple) or e[0] == "imm":
        return e
    if e[0] == "sel" and isinstance(e[1], tuple) and e[1][0] == "cond":
        seen = show(e[1])
        if seen == known:
            return _assume(e[2], known, denied)
        if seen == denied:
            return _assume(e[3], known, denied)
    out = tuple(_assume(x, known, denied) if isinstance(x, tuple) else x
                for x in e[1:])
    if all(a is b for a, b in zip(out, e[1:])):
        return e
    return (e[0],) + out


def _subst(e, what, val):
    """Внутри ветви равенства известное значение подставляется на место."""
    if show(e) == show(what):
        return val
    if not isinstance(e, tuple) or e[0] == "imm":
        return e
    if e[0] == "inset":
        return ("inset", _subst(e[1], what, val), e[2])
    return (e[0],) + tuple(_subst(x, what, val) if isinstance(x, tuple) else x
                           for x in e[1:])


# --- булев слой ------------------------------------------------------------
def _decide(op, a, b):
    """Значение сравнения двух чисел, если оно определено."""
    sa = a - (1 << 32) if a >= (1 << 31) else a
    sb = b - (1 << 32) if b >= (1 << 31) else b
    table = {"==": a == b, "!=": a != b,
             "<u": a < b, "<=u": a <= b, ">u": a > b, ">=u": a >= b,
             "<s": sa < sb, "<=s": sa <= sb, ">s": sa > sb, ">=s": sa >= sb}
    return table.get(op)


def truth(e):
    """Формула, если выражение принимает только 0 и 1; иначе None."""
    if not isinstance(e, tuple):
        return None
    if e[0] == "imm":
        return TRUE if e[1] == 1 else (FALSE if e[1] == 0 else None)
    if e[0] == "inset":
        f = FALSE
        for c in e[2]:
            f = _or(f, ("atom", simp(("cond", "==", e[1], imm(c)))))
        return f
    if e[0] == "cond":
        if _imm(e[2]) and _imm(e[3]):
            # `0 == 0` и `0 == 1` -- это «всегда» и «никогда», а не условие;
            # оставленные литералами, они пролезают в конъюнкцию и делают
            # два одинаковых ответа разными по тексту.
            held = _decide(e[1], e[2][1], e[3][1])
            if held is not None:
                return TRUE if held else FALSE
        return ("atom", e)
    if e[0] == "sel":
        y, n = truth(e[2]), truth(e[3])
        if y is None or n is None:
            return None
        c = truth(e[1]) if e[1][0] in ("cond", "inset") else truth(e[1])
        if c is None:
            return None
        return _or(_and(c, y), _and(_not(c), n))
    if e[0] in ("and", "or"):
        a, b = truth(e[1]), truth(e[2])
        if a is None or b is None:
            return None
        return _and(a, b) if e[0] == "and" else _or(a, b)
    if e[0] in ("zx", "sx", "byte", "word", "setbyte"):
        return truth(e[-1] if e[0] == "setbyte" else e[1])
    if e[0] == "and" and (_imm(e[1]) and e[1][1] == 1
                          or _imm(e[2]) and e[2][1] == 1):
        return ("atom", simp(("cond", "!=", e, imm(0))))
    if e[0] in ("shr", "sar") and _imm(e[2]) and isinstance(e[1], tuple) \
            and e[1][0] == "and":
        mask = e[1][1] if _imm(e[1][1]) else (e[1][2] if _imm(e[1][2]) else None)
        if mask is not None and (mask[1] >> e[2][1]) == 1:
            return ("atom", simp(("cond", "!=", e[1], imm(0))))
    return None

def _and(a, b):
    if a == FALSE or b == FALSE:
        return FALSE
    if a == TRUE:
        return b
    if b == TRUE:
        return a
    return ("and", a, b)

def _or(a, b):
    if a == TRUE or b == TRUE:
        return TRUE
    if a == FALSE:
        return b
    if b == FALSE:
        return a
    return ("or", a, b)

def _not(a):
    if a == TRUE:
        return FALSE
    if a == FALSE:
        return TRUE
    if a[0] == "atom":
        c = a[1]
        if c[0] == "cond":
            return ("atom", negate(c))
        return ("not", a)
    if a[0] == "not":
        return a[1]
    if a[0] == "and":
        return _or(_not(a[1]), _not(a[2]))
    if a[0] == "or":
        return _and(_not(a[1]), _not(a[2]))
    return ("not", a)

def dnf(f):
    """Множество конъюнкций; каждая -- множество литералов."""
    if f == TRUE:
        return frozenset({frozenset()})
    if f == FALSE:
        return frozenset()
    if f[0] in ("atom", "not"):
        return frozenset({frozenset({_lit(f)})})
    if f[0] == "or":
        return dnf(f[1]) | dnf(f[2])
    if f[0] == "and":
        out = set()
        for x in dnf(f[1]):
            for y in dnf(f[2]):
                term = x | y
                if not _contradiction(term):
                    out.add(_thin(term))
        return frozenset(out)
    raise ValueError(f)

def _lit(f):
    if f[0] == "not":
        return ("!" + _lit(f[1])[0], _lit(f[1])[1])
    return ("", _atom_text(f[1]))


def _atom_text(c):
    """Текст условия; число всегда справа, иначе стороны упорядочены."""
    if isinstance(c, tuple) and c[0] == "cond" and c[1] in ("==", "!="):
        if _imm(c[3]):
            a, b = show(c[2]), show(c[3])
        elif _imm(c[2]):
            a, b = show(c[3]), show(c[2])
        else:
            a, b = sorted((show(c[2]), show(c[3])))
        return f"{a} {c[1]} {b}"
    return show(c)

def _thin(term):
    """`x == k` внутри конъюнкции делает лишним `x != j` при том же x.

    Сравниваются только пары «выражение против числа», и выражение обязано
    совпасть целиком: `x == 0` и `y != 0` -- не про одно и то же, а раньше
    ноль справа объявлял их родственными и глушил живое условие.
    """
    equal = {}
    for sign, body in term:
        if sign == "" and " == " in body:
            left, right = body.rsplit(" == ", 1)
            if _looks_number(right):
                equal.setdefault(left, set()).add(right)
    out = set()
    for lit in term:
        sign, body = lit
        if sign == "" and " != " in body:
            left, right = body.rsplit(" != ", 1)
            if _looks_number(right) and left in equal and equal[left] - {right}:
                continue
        out.add(lit)
    return frozenset(out)


def _looks_number(text):
    try:
        int(text, 0)
        return True
    except ValueError:
        return False


def _contradiction(term):
    for sign, body in term:
        for op in (" == ", " != "):
            if op in body:
                left, right = body.rsplit(op, 1)
                if _looks_number(left) and _looks_number(right):
                    holds = (int(left, 0) == int(right, 0)) == (op == " == ")
                    if holds == (sign == "!"):
                        return True
    seen = {}
    for sign, body in term:
        if body in seen and seen[body] != sign:
            return True
        seen[body] = sign
    return False

def _absorb(terms):
    out = []
    for t in sorted(terms, key=len):
        if not any(o <= t for o in out):
            out.append(t)
    return frozenset(out)

def canonical(e):
    """Текст, одинаковый у семантически одинаковых ответов."""
    e = simp(e)
    f = truth(e)
    if f is None:
        return "V:" + show(e)
    d = _absorb(dnf(f))
    if not d:
        return "B:ложь"
    body = " ИЛИ ".join("&".join(sorted(s + b for s, b in sorted(term)))
                        for term in sorted(d, key=lambda t: sorted(t)))
    return "B:" + body

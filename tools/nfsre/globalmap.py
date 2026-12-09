"""Границы и типы глобальных объектов: шаг 1 фазы 4.

Прежде чем выражать данные образа исходником, нужно знать, где объект
кончается и какие поля в нём какой ширины. Для полей объектов, живущих по
указателю, это держат `types`, `bounds` и `derefs`; для глобалей не держало
ничто. Здесь три вопроса.

**Карта объектов** по свидетельствам оригинала:

- прямое обращение `ds:A` -- поле шириной операнда (байт, слово, двойное
  слово, `QWORD`, `TBYTE`), с видом: целое, сопроцессор, SSE;
- индексное `[r*k+A]` -- массив с шагом k (без масштаба шаг неизвестен);
- адрес, отданный вызванной (`mov ecx,A` или последний `push A` перед
  `call`, а ещё `mov ecx,A; jmp X` -- хвостовой вызов, которым кончается
  почти всякий инициализатор из `_initterm`), -- как далеко от базы
  вызванная обращается (`bounds.extent`, поле `reach`: запись или чтение).
  Это нижняя граница размера, и потому незакрытый цикл или запись по
  индексу у вызванной её не отменяют -- отменяют только отсутствие
  обращений по базе;
- предел цикла (`предел цикла`): индекс `[r*k+A]`, который тело цикла
  двигает на единицу и сравнивает с числом, и указатель, который цикл
  двигает на шаг от `mov r,A0` до `cmp r,B`. Берётся только прямое тело
  цикла без переходов внутри, с единственной записью в регистр;
- строки, vtable и FuncInfo обвязки EH -- из базы.

Имя, чья протяжённость накрывает другое имя, -- один объект; пересекающиеся
интервалы сливаются. Размер без свидетеля -- «до соседа»: расстояние до
следующего имени, верхняя граница, а не доказательство.

**Ширина записи против оригинала.** Наша прямая запись по адресу, который
оригинал тоже трогает прямо, обязана иметь ширину, которую оригинал там
знает. Шире -- затирает соседа; уже -- оставляет старые старшие байты тому,
кто читает слово (как `bool` в `al` против `test eax`). Остаток пуст.
Чтения другой ширины -- не находка сами по себе: `movzx` байта против
`and edx,0xff` над словом равносильны, решает маска у оригинала; они
печатаются списком для глаз.

**Тип из мангли чужой карты** (`NFSMW_PCMAP`/`NFSMW_REF`, если есть):
`?Name@@3MA` -- глобаль типа `float`. Имя пришло из отладочных символов
других сборок, поэтому это подсказка: сверяется с шириной обращений
оригинала, и расхождение -- ошибка карты, пока тело не скажет иного
(`UnlockAllThings` там `int`, а лежит через байт от соседа и читается
байтом).
"""
from __future__ import annotations

import bisect
import collections
import hashlib
import json
import re
from dataclasses import dataclass, field

from . import bounds as boundsmod
from .datamap import Layout
from .disasm import disassemble, stream_text

SIZE = {"BYTE": 1, "WORD": 2, "DWORD": 4, "FWORD": 6, "QWORD": 8,
        "TBYTE": 10, "XMMWORD": 16}
_REG = {**{r: 4 for r in "eax ebx ecx edx esi edi ebp esp".split()},
        **{r: 2 for r in "ax bx cx dx si di bp sp".split()},
        **{r: 1 for r in "al ah bl bh cl ch dl dh".split()}}
_OPERAND = re.compile(
    r"^(?:(BYTE|WORD|DWORD|FWORD|QWORD|TBYTE|XMMWORD) PTR )?"
    r"(?:ds:0x([0-9a-f]+)|\[(.*?)\])$")
_TAIL = re.compile(r"0x([0-9a-f]{5,8})$")
_IMM = re.compile(r"^0x([0-9a-f]{5,8})$")
_SPLIT = re.compile(r",(?![^\[]*\])")
_ANNOT = re.compile(r"\s*<[^>]*>")

# These original readers call the x87 conversion helper at 0x007C4B80 from
# the listed machine PCs. Its backward conditional edge is acyclic. Keep the
# exception bound to the exact call instructions in the supported image.
_ACYCLIC_X87_CALLS = {
    0x0046F540: (0x0046F555,),
    0x0046F4A0: (0x0046F4B5,),
    0x004FCAC0: (0x004FCB3D, 0x004FCB4C),
}

# Four original descriptor buffers are written through a saved absolute
# pointer: the caller supplies count 16, the callee scales it to a 0x40-byte
# stride, and its eight fixed writer calls each touch 0x20 bytes. Keep this
# lower-bound proof tied to the four literal callsites and exact instruction
# windows that establish the setup, stride, and writer offsets.
_DESCRIPTOR_CALLS = {
    0x009BFE30: (0x007FB1A7, 0x007FB191,
                 "6a10750d59b830fe9b00e8affbffffeb246830fe9b00e80b04000059"),
    0x009BFE50: (0x007FB1EA, 0x007FB1D4,
                 "6a10750d59b850fe9b00e86cfbffffeb256850fe9b00e8c803000059"),
    0x009C0030: (0x007FB22E, 0x007FB218,
                 "6a10750d59b830009c00e828fbffffeb256830009c00e88403000059"),
    0x009C0050: (0x007FB272, 0x007FB25C,
                 "6a10750d59b850009c00e8e4faffffeb266850009c00e84003000059"),
}
_DESCRIPTOR_BODIES = (
    (0x007FB350, 0x15D,
     "aecae56d0c1d44e97a960630ff4eef53663fa26090d9ecc36b1b24bba7532b50"),
    (0x007FB4AD, 0x10A,
     "077166b880f2eab8e9cb5703a588561c81f81bf8e84e2e2a32b0f2d70d855808"),
    (0x007FB5B7, 0x18F,
     "ab0bc9ccd3c6509a571ff27f43c10bcaef3dbda3410befe7bcd8797a381eacc8"),
)

# These iterator calls pass a global address as `this`, but their exact
# callbacks never read or write it. The wrappers only copy that value to ECX
# for each callback; they do not dereference the base themselves. Keep this
# classification bound to every original call context, its literal argument
# setup, both wrapper bodies, and the callback entry bytes. It proves no base
# access for these pairs; it makes no claim about the implied array extent.
_NOOP_ITERATOR_CALLS = {
    (0x008EE540, 0x007C8F50): (
        ((0x0088E090, 0x0088E09E),),
        "6810ec48006a026a0c6840e58e00e8adaef3ff",
        (0x0048EC10,),
    ),
    (0x009B4250, 0x007C8F50): (
        ((0x0088EFC0, 0x0088EFCE),),
        "6800ec78006a036a1c6850429b00e87d9ff3ff",
        (0x0078EC00,),
    ),
    (0x009B3550, 0x007C8F50): (
        ((0x0088ED60, 0x0088ED71),),
        "68805f72006a0168a40000006850359b00e8daa1f3ff",
        (0x00725F80,),
    ),
    (0x009B3550, 0x007C90A0): (
        ((0x0088C5F0, 0x0088C606),),
        "68805f720068909e72006a0168a40000006850359b00e895caf3ff",
        (0x00725F80, 0x00729E90),
    ),
    (0x00916A78, 0x007C8F50): (
        ((0x0088E350, 0x0088E35E),),
        "68f02750006a326a3068786a9100e8edabf3ff",
        (0x005027F0,),
    ),
    (0x00916A78, 0x007C90A0): (
        ((0x008861E0, 0x008861F3),),
        "68f027500068e02750006a326a3068786a9100e8a82ef4ff",
        (0x005027F0, 0x005027E0),
    ),
}
_NOOP_ITERATOR_WRAPPERS = {
    # Full contiguous normal-path and EH funclet bytes through the final RET.
    0x007C8F50: bytes.fromhex(
        "558bec6aff68988a8b0068e4d57c0064a1000000005064892500000000"
        "83c4f4535657c745e4000000008b450c0faf4510034508894508c745fc"
        "000000008b4d1083e901894d1078118b55082b550c8955088b4d08ff55"
        "14ebe4c745e401000000c745fcffffffffe802000000eb1c837de400"
        "75158b4514508b4d10518b550c528b450850e816000000c38b4df064"
        "890d000000005f5e5b8be55dc21000"),
    0x007C90A0: bytes.fromhex(
        "558bec6aff68b88a8b0068e4d57c0064a1000000005064892500000000"
        "83c4f0535657c745e000000000c745fc00000000c745e400000000eb09"
        "8b45e483c0018945e48b4de43b4d107d118b4d08ff55148b550803550c"
        "895508ebdec745e001000000c745fcffffffffe802000000eb1c837de0"
        "0075158b4518508b4de4518b550c528b450850e8c4feffffc38b4df064"
        "890d000000005f5e5b8be55dc21400"),
}
_NOOP_ITERATOR_CALLBACKS = {
    0x0048EC10: bytes.fromhex("c3"),
    0x0078EC00: bytes.fromhex("c3"),
    0x00725F80: bytes.fromhex("c3"),
    0x00729E90: bytes.fromhex("8bc1c3"),
    0x005027F0: bytes.fromhex("c3"),
    0x005027E0: bytes.fromhex("8bc1c3"),
}

# Exact original pairs whose passed callee bodies are terminal returns. These
# remove only a false extent debt; they do not change owner liveness or type.
_EMPTY_CALLEE_ENTRIES = {
    (0x008EE320, 0x0046E750, "ecx"): ("c20400", (0x004FAF0A,)),
    (0x008F2F10, 0x00502810, "stack"): ("c3", (0x0073BB49,)),
    (0x00904FB8, 0x00733BD0, "ecx"): ("c20400", (0x005A36EF,)),
    (0x0090DAC4, 0x00447340, "ecx"): ("c3", (0x00733405, 0x007413EA)),
    (0x0090DAC4, 0x00447350, "ecx"): ("c3", (0x00733415, 0x0076130E)),
    (0x009145B8, 0x004B0670, "ecx"): ("c3", (0x0088E225,)),
    (0x009145F8, 0x004B0670, "ecx"): ("c3", (0x0088E235,)),
    (0x00914644, 0x004B0670, "ecx"): ("c3", (0x0088E255,)),
    (0x00914730, 0x004B0670, "ecx"): ("c3", (0x0088E295,)),
    (0x00914788, 0x004B0670, "ecx"): ("c3", (0x0088E265,)),
    (0x009148DC, 0x004B0670, "ecx"): ("c3", (0x0088E245,)),
    (0x00914900, 0x004B0670, "ecx"): ("c3", (0x0088E275,)),
    (0x009195E0, 0x006BE6D0, "ecx"): ("c20400", (0x00582C7E,)),
    (0x009195E0, 0x006BE740, "ecx"): ("c3", (0x00582CDC,)),
    (0x00919650, 0x00738860, "stack"): ("c3", (0x006DAFA1, 0x006DF364)),
    (0x00919650, 0x00744840, "stack"): ("c3", (0x006DAF96, 0x006DF34F)),
    (0x009197A0, 0x00744840, "stack"): ("c3", (0x006DE616,)),
    (0x00988F0C, 0x00627300, "ecx"): ("c3", (0x0088EAF5,)),
    (0x009922C8, 0x00700140, "ecx"): ("c3", (0x004D1350, 0x004D1447, 0x004D1480,
                                                   0x004D1621, 0x004D1650, 0x004D17CA,
                                                   0x004D186E)),
    (0x009AA9D0, 0x00730BE0, "ecx"): ("c3", (0x00664264,)),
    (0x009B0FA0, 0x00735750, "ecx"): ("c3", (0x00797592,)),
    (0x009B0FA0, 0x007358A0, "ecx"): ("c3", (0x00663DAD,)),
    (0x009B0FA0, 0x00735D10, "ecx"): ("c20400", (0x00792093,)),
    (0x009B0FA0, 0x00735F80, "ecx"): ("c20400", (0x0078EACA, 0x0079F7DD, 0x007A065B)),
    (0x009B0FA0, 0x007360C0, "ecx"): ("c20400", (0x0078EAEA,)),
    (0x009B0FA0, 0x007360D0, "ecx"): ("c20400", (0x0078EAFA,)),
}
_EMPTY_CALLEE_THUNKS = {
    0x00733400: bytes.fromhex("b9c4da9000e9363fd1ff"),
    0x00733410: bytes.fromhex("b9c4da9000e9363fd1ff"),
    0x0088E220: bytes.fromhex("b9b8459100e94624c2ff"),
    0x0088E230: bytes.fromhex("b9f8459100e93624c2ff"),
    0x0088E240: bytes.fromhex("b9dc489100e92624c2ff"),
    0x0088E250: bytes.fromhex("b944469100e91624c2ff"),
    0x0088E260: bytes.fromhex("b988479100e90624c2ff"),
    0x0088E270: bytes.fromhex("b900499100e9f623c2ff"),
    0x0088E290: bytes.fromhex("b930479100e9d623c2ff"),
    0x0088EAF0: bytes.fromhex("b90c8f9800e90688d9ff"),
}
_EMPTY_CALLEE_FUNCTION_POINTERS = {
    0x00885ACE: bytes.fromhex("6820e28800"),
    0x00885AFE: bytes.fromhex("6830e28800"),
    0x00885B2E: bytes.fromhex("6840e28800"),
    0x00885B7B: bytes.fromhex("6850e28800"),
    0x00885BAB: bytes.fromhex("6860e28800"),
    0x00885C7B: bytes.fromhex("6870e28800"),
    0x00885CC8: bytes.fromhex("6890e28800"),
}


def _audited_empty_callee(binary, orig: Side, address: int, callee: int,
                          seed: str) -> bool:
    """Prove this exact passed pair reaches only a terminal return body."""
    key = (address, callee, seed)
    spec = _EMPTY_CALLEE_ENTRIES.get(key)
    if spec is None:
        return False
    body_hex, sites = spec
    body = bytes.fromhex(body_hex)
    if binary.read(callee, len(body)) != body:
        return False
    if tuple(sorted(orig.passed_sites.get(key, ()))) != sites:
        return False
    for pc in sites:
        branch = binary.read(pc, 5)
        if branch is None or len(branch) != 5 or branch[0] not in (0xE8, 0xE9):
            return False
        if pc + 5 + int.from_bytes(branch[1:], "little", signed=True) != callee:
            return False

    # Several entries are reached through tiny absolute-this callback thunks.
    thunk_entries = {
        0x00447340: (0x00733400,),
        0x00447350: (0x00733410,),
        0x004B0670: (0x0088E220, 0x0088E230, 0x0088E240, 0x0088E250,
                     0x0088E260, 0x0088E270, 0x0088E290),
        0x00627300: (0x0088EAF0,),
    }
    for thunk in thunk_entries.get(callee, ()):
        expected = _EMPTY_CALLEE_THUNKS[thunk]
        if binary.read(thunk, len(expected)) != expected:
            return False
    if callee == 0x004B0670:
        for pc, expected in _EMPTY_CALLEE_FUNCTION_POINTERS.items():
            if binary.read(pc, len(expected)) != expected:
                return False
    return True


def _audited_descriptor_span(binary, address: int, callee: int,
                             seed: str) -> int | None:
    """Finite direct reach through this exact saved-pointer writer path."""
    site = _DESCRIPTOR_CALLS.get(address)
    if callee != 0x007FB5B7 or seed != "stack" or site is None:
        return None
    call_pc, setup_pc, setup_hex = site
    if binary.read(setup_pc, len(bytes.fromhex(setup_hex))) != bytes.fromhex(setup_hex):
        return None
    call = binary.read(call_pc, 5)
    if call is None or len(call) != 5 or call[0] != 0xE8:
        return None
    if call_pc + 5 + int.from_bytes(call[1:], "little", signed=True) != callee:
        return None
    for start, size, digest in _DESCRIPTOR_BODIES:
        body = binary.read(start, size)
        if body is None or hashlib.sha256(body).hexdigest() != digest:
            return None
    return 7 * 0x40 + 0x20


def _audited_noop_iterator(binary, orig: Side, address: int, callee: int,
                          seed: str) -> bool:
    """Prove every observed direct caller dispatches only no-op callbacks.

    This proves no dereference through the base, not the storage extent
    suggested by the iterator's count and stride arguments.
    """
    spec = _NOOP_ITERATOR_CALLS.get((address, callee))
    if seed != "stack" or spec is None:
        return False
    expected_contexts, setup_hex, callbacks = spec
    key = (address, callee, seed)
    if tuple(sorted(orig.iterator_sites.get(key, ()))) != expected_contexts:
        return False
    setup = bytes.fromhex(setup_hex)
    for caller, _site in expected_contexts:
        if binary.read(caller, len(setup)) != setup:
            return False
    wrapper = _NOOP_ITERATOR_WRAPPERS[callee]
    if binary.read(callee, len(wrapper)) != wrapper:
        return False
    for callback in callbacks:
        expected = _NOOP_ITERATOR_CALLBACKS[callback]
        if binary.read(callback, len(expected)) != expected:
            return False
    return True


def _has_audited_x87_calls(binary, callee: int) -> bool:
    pcs = _ACYCLIC_X87_CALLS.get(callee)
    if pcs is None:
        return False
    for pc in pcs:
        insn = binary.read(pc, 5)
        if insn is None or insn[0] != 0xE8:
            return False
        target = pc + 5 + int.from_bytes(insn[1:], "little", signed=True)
        if target != 0x007C4B80:
            return False
    return True

# Первый операнд только читается.
_READS = {"cmp", "test", "push", "bt", "call", "jmp", "fld", "fild", "fcom",
          "fcomp", "ficom", "ficomp", "fadd", "fsub", "fsubr", "fmul", "fdiv",
          "fdivr", "fiadd", "fisub", "fisubr", "fimul", "fidiv", "fidivr",
          "fldcw", "comiss", "ucomiss", "comisd", "ucomisd"}
# Первый операнд только пишется.
_WRITES = {"mov", "movss", "movsd", "movaps", "movups", "movq", "movd",
           "fst", "fstp", "fist", "fistp", "fnstsw", "fnstcw", "fstcw",
           "pop"}
_X87 = ("fld", "fst", "fadd", "fsub", "fmul", "fdiv", "fcom")
_X87INT = ("fild", "fist", "fiadd", "fisub", "fimul", "fidiv", "ficom")


@dataclass(frozen=True)
class Access:
    addr: int
    width: int | None
    rw: str          # "r", "w", "rw"
    kind: str        # "int", "x87", "x87int", "sse"
    indexed: bool
    scale: int | None


def accesses(mnem: str, ops: str, inside) -> list[Access]:
    """Обращения инструкции к адресам, для которых `inside(a)` истинно.

    `lea` адрес берёт, а не обращается по нему: `lea edx,[ecx*8+A]` --
    не чтение слова, и ширина регистра тут ничего не значит.
    """
    if mnem == "lea":
        return []
    parts = [p.strip() for p in _SPLIT.split(ops)] if ops else []
    out: list[Access] = []
    for i, p in enumerate(parts):
        m = _OPERAND.match(p)
        if m is None:
            continue
        scale = None
        if m[2]:
            a, indexed = int(m[2], 16), False
        else:
            t = _TAIL.search(m[3])
            if t is None:
                continue
            a, indexed = int(t[1], 16), True
            s = re.search(r"\*(\d)", m[3])
            scale = int(s[1]) if s else None
        if not inside(a):
            continue
        width = SIZE.get(m[1]) if m[1] else None
        if width is None:
            other = [q for j, q in enumerate(parts) if j != i]
            width = _REG.get(other[0]) if other else None
        if i > 0 or mnem in _READS:
            rw = "r"
        elif mnem in _WRITES or mnem.startswith(("set", "cmov")):
            rw = "w"
        else:
            rw = "rw"
        if mnem.startswith(_X87INT):
            kind = "x87int"
        elif mnem.startswith(_X87):
            kind = "x87"
        elif mnem.endswith(("ss", "sd", "ps", "pd")) and mnem != "movsd" \
                or mnem in ("movsd", "movq", "movd"):
            kind = "sse"
        else:
            kind = "int"
        out.append(Access(a, width, rw, kind, indexed, scale))
    return out


@dataclass
class Side:
    """Обращения одной стороны: адрес -> (ширина, чтение/запись, вид) -> где."""

    direct: dict = field(default_factory=lambda: collections.defaultdict(
        lambda: collections.defaultdict(set)))
    strides: dict = field(default_factory=lambda: collections.defaultdict(
        set))
    passed: dict = field(default_factory=lambda: collections.defaultdict(
        set))
    passed_sites: dict = field(default_factory=lambda: collections.defaultdict(
        set))
    # Контексты formatter: неизвестные site/format также сохраняются.
    call_sites: dict = field(default_factory=lambda: collections.defaultdict(set))
    # Конкретные direct stack callers of the two audited iterator wrappers.
    iterator_sites: dict = field(default_factory=lambda: collections.defaultdict(set))
    # Индексные обращения от той же базы: ширина элемента, а не поля.
    indexed: dict = field(default_factory=lambda: collections.defaultdict(
        lambda: collections.defaultdict(set)))
    # Начало -> самый дальний конец по пределу цикла.
    loops: dict = field(default_factory=dict)

    def widths(self, a: int, rw: str | None = None,
               table: str = "direct") -> set[int]:
        return {w for (w, r, _k) in getattr(self, table).get(a, ()) if w
                and (rw is None or rw in r)}


def _walk(side: Side, stream, lay: Layout, entries=frozenset()) -> None:
    """Проход по (ключ тела, мнемоника, операнды) одной стороны.

    `entries` -- начала тел: `jmp` на чужое начало с адресом в `ecx` -- тот
    же вызов, только хвостовой.
    """
    inside = lay.section
    cur = ecx = None
    pushes: list[int | None] = []
    for item in stream:
        key, mnem, ops = item[:3]
        pc = item[3] if len(item) == 4 else None
        if key != cur:
            cur, ecx, pushes = key, None, []
        if key is None:
            continue
        if mnem == "jmp" and ecx is not None:
            t = _IMM.match(ops)
            if t and int(t[1], 16) in entries and int(t[1], 16) != key:
                side.passed[ecx].add((int(t[1], 16), "ecx"))
                side.passed_sites[(ecx, int(t[1], 16), "ecx")].add(pc)
        for acc in accesses(mnem, ops, inside):
            if acc.indexed:
                side.strides[acc.addr].add(acc.scale)
                side.indexed[acc.addr][(acc.width, acc.rw, acc.kind)].add(key)
            else:
                side.direct[acc.addr][(acc.width, acc.rw, acc.kind)].add(key)
        if mnem == "call":
            t = _IMM.match(ops)
            if t:
                callee = int(t[1], 16)
                if ecx is not None:
                    side.passed[ecx].add((callee, "ecx"))
                    side.passed_sites[(ecx, callee, "ecx")].add(pc)
                if pushes and pushes[-1] is not None:
                    side.passed[pushes[-1]].add((callee, "stack"))
                    side.passed_sites[(pushes[-1], callee, "stack")].add(pc)
                    if (pushes[-1], callee) in _NOOP_ITERATOR_CALLS:
                        side.iterator_sites[(pushes[-1], callee, "stack")].add(
                            (key, pc))
                    if callee == 0x004647C0:
                        side.call_sites[(pushes[-1], callee, "stack")].add(
                            (key, pc, pushes[-2] if len(pushes) > 1 else None))
            ecx, pushes = None, []
            continue
        if mnem.startswith(("j", "ret")):
            ecx, pushes = None, []
            continue
        if mnem == "push":
            t = _IMM.match(ops)
            pushes.append(int(t[1], 16) if t and inside(int(t[1], 16))
                          else None)
            continue
        head = _SPLIT.split(ops)[0].strip() if ops else ""
        if head in ("ecx", "cx", "cl", "ch") or mnem == "xchg" and "ecx" in ops:
            ecx = None
            if mnem == "mov":
                t = _IMM.match(ops.split(",", 1)[1].strip())
                if t and inside(int(t[1], 16)):
                    ecx = int(t[1], 16)


def original(binary, con, lay: Layout, tail: bool = True,
             loops: bool = True) -> Side:
    funcs = con.execute(
        "SELECT va, end, seed FROM func ORDER BY va").fetchall()
    starts = [f[0] for f in funcs]

    def key(va: int) -> int | None:
        k = bisect.bisect_right(starts, va) - 1
        if k >= 0 and funcs[k][0] <= va < funcs[k][1] \
                and funcs[k][2] not in ("jump-table", "text-data"):
            return funcs[k][0]
        return None

    side = Side()
    bodies: dict[int, list] = collections.defaultdict(list)

    def feed():
        for i in stream_text(binary):
            k = key(i.va)
            if k is not None:
                bodies[k].append((i.va, i.mnem, i.ops))
            yield k, i.mnem, i.ops, i.va

    _walk(side, feed(), lay, frozenset(starts) if tail else frozenset())
    for insns in bodies.values() if loops else ():
        for a, end in loop_spans(insns, lay):
            side.loops[a] = max(side.loops.get(a, 0), end)
    return side


# -- предел цикла -------------------------------------------------------

_INDEX = re.compile(r"\[(e[a-z]{2})\*(\d)\+0x([0-9a-f]{5,8})\]")
_BASED = re.compile(r"\[(e[a-z]{2})(?:([-+])0x([0-9a-f]+))?\]")
_SUB = {"eax": ("ax", "al", "ah"), "ebx": ("bx", "bl", "bh"),
        "ecx": ("cx", "cl", "ch"), "edx": ("dx", "dl", "dh"),
        "esi": ("si",), "edi": ("di",), "ebp": ("bp",)}
# Условие, по которому цикл идёт на следующий виток: `cmp r,B` и переход назад.
_AGAIN = {"jl", "jb", "jne", "jle", "jbe"}
_STRING_OPS = {"rep", "repe", "repz", "repne", "repnz", "movs", "movsb",
               "movsw", "stos", "stosb", "stosw", "stosd", "lods", "lodsb",
               "lodsw", "lodsd", "scas", "scasb", "scasw", "scasd", "cmps",
               "cmpsb", "cmpsw", "cmpsd"}
# Больше витков -- уже не массив в образе, а счётчик чего-то другого.
_MAX_TRIPS = 0x10000


def _writes_reg(mnem: str, ops: str, reg: str) -> bool:
    """Пишет ли инструкция в регистр `reg` (или его часть)."""
    names = (reg,) + _SUB.get(reg, ())
    head = _SPLIT.split(ops)[0].strip() if ops else ""
    if mnem == "call":
        return reg in ("eax", "ecx", "edx")
    if mnem in ("cmp", "test", "push", "nop") or mnem.startswith("j"):
        return False
    if mnem in ("xchg", "cmpxchg", "xadd"):
        return any(re.search(rf"\b{n}\b", ops) for n in names)
    if mnem in ("cdq", "cwde", "mul", "div", "imul", "idiv") \
            and "," not in ops:
        return reg in ("eax", "edx")
    # Строковая операция: имя сверять целиком -- `movsx` и `movss` пишут
    # свой первый операнд, как все.
    if mnem in _STRING_OPS:
        return reg in ("ecx", "esi", "edi")
    if mnem == "lahf":
        return reg == "eax"
    return head in names


def _trips(a0: int, s: int, bound: int, cond: str) -> int | None:
    """Сколько витков сделает цикл, где r после n-го шага -- a0 + n*s и
    сравнивается с bound."""
    if s <= 0:
        return None
    if cond in ("jl", "jb"):
        return max(1, -(-(bound - a0) // s))
    if cond in ("jle", "jbe"):
        return max(1, (bound - a0) // s + 1)
    if (bound - a0) % s or bound <= a0:
        return None
    return (bound - a0) // s


def loop_spans(insns, lay: Layout):
    """Протяжённость массивов по пределу цикла в одном теле.

    Цикл -- `cmp r,B` и за ним условный переход назад на `t`. Тело цикла
    от `t` до `cmp` должно быть прямым (без переходов), а регистр `r` в нём
    должен меняться ровно раз: `inc r`, `add r,s` или `lea r,[r+s]`. Сколько
    витков будет, решают начало, шаг и условие, а последний виток видит `r`
    до шага или после -- смотря где в теле стоит обращение.
    """
    at = {va: k for k, (va, _m, _o) in enumerate(insns)}
    for j in range(len(insns) - 1):
        va, mnem, ops = insns[j]
        nva, nmnem, nops = insns[j + 1]
        if mnem != "cmp" or nmnem not in _AGAIN:
            continue
        parts = [p.strip() for p in _SPLIT.split(ops)]
        tgt = _IMM.match(nops.strip())
        num = re.fullmatch(r"0x([0-9a-f]+)|(\d+)", parts[1]) \
            if len(parts) == 2 else None
        if not (tgt and num and parts[0] in _SUB):
            continue
        reg, bound = parts[0], int(num[1] or num[2], 16 if num[1] else 10)
        t = int(tgt[1], 16)
        if t > va or t not in at:
            continue
        body = insns[at[t]:j]
        if any(m.startswith(("j", "ret", "loop")) for _v, m, _o in body):
            continue
        steps = [k for k, (_v, m, o) in enumerate(body)
                 if _writes_reg(m, o, reg)]
        if len(steps) != 1:
            continue
        _sv, sm, so = body[steps[0]]
        if sm == "inc" and so == reg:
            s = 1
        elif sm == "add" and re.fullmatch(rf"{reg},0x[0-9a-f]+|{reg},\d+", so):
            s = int(so.split(",")[1], 0)
        elif sm == "lea" and re.fullmatch(
                rf"{reg},\[{reg}\+0x[0-9a-f]+\]", so):
            s = int(so.split("+")[1].rstrip("]"), 16)
        else:
            continue
        if lay.section(bound):
            yield from _pointer_loop(insns, at[t], body, steps[0], reg, s,
                                     bound, nmnem, lay)
        elif s == 1:
            yield from _index_loop(body, steps[0], reg, bound, nmnem, lay)


def _index_loop(body, step: int, reg: str, bound: int, cond: str, lay):
    # Сравнивается r после шага: при `jl N` цикл выходит, когда он дошёл до
    # N, и последний виток видел N-1 до шага и N после.
    after = bound if cond in ("jl", "jb", "jne") else bound + 1
    if not 0 < after <= _MAX_TRIPS:
        return
    for k, (_v, m, o) in enumerate(body):
        if m == "lea":
            continue
        for mm in _INDEX.finditer(o):
            if mm[1] != reg or not lay.section(int(mm[3], 16)):
                continue
            last = after - 1 if k < step else after
            base, scale = int(mm[3], 16), int(mm[2])
            end = base + last * scale + _width(m, o)
            if lay.section(end - 1) == lay.section(base):
                yield base, end


def _pointer_loop(insns, start: int, body, step: int, reg: str, s: int,
                  bound: int, cond: str, lay):
    # Начало: последняя запись в r перед циклом -- `mov r,A0` на прямом
    # пути (без переходов между ней и головой цикла).
    a0 = None
    for _v, m, o in reversed(insns[max(0, start - 24):start]):
        if m.startswith(("j", "ret")):
            return
        if _writes_reg(m, o, reg):
            mm = re.fullmatch(rf"{reg},0x([0-9a-f]{{5,8}})", o)
            if m == "mov" and mm:
                a0 = int(mm[1], 16)
            break
    if a0 is None or lay.section(a0) != lay.section(bound) or a0 >= bound:
        return
    n = _trips(a0, s, bound, cond)
    if n is None or n > _MAX_TRIPS:
        return
    last = a0 + (n - 1) * s
    lo, hi = a0, last + 1
    for k, (_v, m, o) in enumerate(body):
        if m == "lea":
            continue
        for mm in _BASED.finditer(o):
            if mm[1] != reg:
                continue
            off = int(mm[3], 16) if mm[3] else 0
            if mm[2] == "-":
                off = -off
            shift = s if k > step else 0
            lo = min(lo, a0 + shift + off)
            hi = max(hi, last + shift + off + _width(m, o))
    if lay.section(lo) == lay.section(a0) == lay.section(hi - 1):
        yield lo, hi


def _width(mnem: str, ops: str) -> int:
    m = re.search(r"\b(BYTE|WORD|DWORD|FWORD|QWORD|TBYTE|XMMWORD) PTR", ops)
    if m:
        return SIZE[m[1]]
    parts = [p.strip() for p in _SPLIT.split(ops)]
    for p in parts:
        if p in _REG:
            return _REG[p]
    return 1


def module(bodies: dict, lay: Layout) -> Side:
    side = Side()
    _walk(side, ((name, m, _ANNOT.sub("", o)) for name, insns in
                 bodies.items() for _va, m, o in insns), lay)
    return side


# -- сверка ширины ------------------------------------------------------


@dataclass
class WidthReport:
    writes: int = 0            # наших прямых записей (адрес, ширина)
    checked: int = 0           # сверено с прямыми обращениями оригинала
    unseen: int = 0            # оригинал этот адрес прямо не трогает
    merged: int = 0            # склейка записей оригинала в одну широкую
    findings: list = field(default_factory=list)
    reads: list = field(default_factory=list)


def compare_widths(orig: Side, ours: Side,
                   table: str = "direct") -> WidthReport:
    """`table` -- `direct` (поле `ds:A`) или `indexed` (элемент от базы A)."""
    rep = WidthReport()
    for a, forms in getattr(ours, table).items():
        known = orig.widths(a, table=table)
        for (w, rw, _kind), where in forms.items():
            if not w:
                continue
            if "w" in rw:
                rep.writes += 1
                if not known:
                    rep.unseen += 1
                    continue
                rep.checked += 1
                if w in known:
                    continue
                if w > max(known) and _tiled(orig, table, a, w):
                    rep.merged += 1
                    continue
                rep.findings.append((a, w, sorted(known), sorted(where)))
            elif known and w not in known:
                rep.reads.append((a, w, sorted(known), sorted(where)))
    rep.findings.sort()
    rep.reads.sort()
    return rep


def _tiled(orig: Side, table: str, a: int, w: int) -> bool:
    """Накрывают ли записи оригинала все байты [a, a+w), не выходя за край.

    GCC склеивает соседние записи в одну: `[A+0x11]=0xff` и `[A+0x12]=0`
    у оригинала (`Bump_576410`) у нас -- `WORD [A+0x11]=0x00ff`. Байты те
    же; находка -- только запись, которая задевает то, чего оригинал в
    этом месте не пишет.
    """
    cover = set()
    for b in range(a, a + w):
        for wb in orig.widths(b, "w", table):
            if b + wb <= a + w:
                cover.update(range(b, b + wb))
    return cover >= set(range(a, a + w))


# -- карта объектов -----------------------------------------------------


@dataclass
class Obj:
    addr: int
    end: int                   # доказанный конец (не меньше addr+1)
    names: list[int]
    evidence: set[str]
    limit: int = 0             # начало следующего объекта или конец секции


def _stack_forwarder(body) -> bool:
    """Exact straight-line wrapper forwarding stack arg0, arg1 and va-list.

    This proves incoming ECX is overwritten before use and arg0 is passed
    onward. It does not prove a destination extent or a format bound.
    """
    if body is None or len(body.code) != 9:
        return False
    pcs = sorted(body.code)
    if pcs[0] != body.entry or any(body.code[a][2] != b
                                  for a, b in zip(pcs, pcs[1:])):
        return False
    insns = [(body.code[a][0], body.code[a][1]) for a in pcs]
    return (insns[:6] == [
        ("mov", "ecx,DWORD PTR [esp+0x8]"),
        ("mov", "edx,DWORD PTR [esp+0x4]"),
        ("lea", "eax,[esp+0xc]"),
        ("push", "eax"), ("push", "ecx"), ("push", "edx")]
        and insns[6][0] == "call" and bool(_IMM.fullmatch(insns[6][1]))
        and insns[7:] == [("add", "esp,0xc"), ("ret", "")])


# Audited original formatter ABI: wrapper -> descriptor (console=0,
# limit=INT_MAX) -> engine. State zero copies one byte, advances dest,
# and finally appends NUL. These regions certify that implementation;
# sites and strings are derived from instructions, not destination facts.
_FORMAT_CALLEE = 0x004647C0
_FORMAT_REGIONS = {
    0x004647C0: (24, "4079ab6b55c0f951f046eaea6babe4bd3efffe08dce74522e4b5ee4cc9065f51"),
    0x004643D0: (125, "54eb30068a47252a030e8f97228ef42fa4f175855063dc8bc15acf4152270a58"),
    0x00462A80: (3736, "784514e015b0b760bf8b8137b413945953e22db5f29b2c6e1aabcba89f99b100"),
}

# The only supported formatted conversion is a single plain `%d`. The
# dispatch cells below bind `%` and `d` to the original parser states and
# decimal conversion, while this helper is the engine's 64-bit divide used
# by its digit loop. The engine fingerprint above covers the loop itself.
_FORMAT_DECIMAL_CELLS = {
    0x00894140 + ord("%"): b"\x01",       # '%' class 1
    0x00894160 + 1 * 8: b"\x10",          # state 0 + '%' -> state 1
    0x00463918 + 1 * 4: bytes.fromhex("c02b4600"),  # state 1 parser
    0x00894140 + ord("d"): b"\x78",       # 'd' class 8
    0x00894160 + 1 + 8 * 8: b"\x70",      # state 1 + 'd' -> state 7
    0x00463918 + 7 * 4: bytes.fromhex("462d4600"),  # conversion dispatch
    0x004639DC + (ord("d") - 0x45): b"\x04",  # conversion id 4
    0x0046399C + 4 * 4: bytes.fromhex("ef2d4600"),  # base-10 case
}
_FORMAT_DECIMAL_DIVIDE = (
    0x007C8E90, 149,
    "106b501e819fc91bbe63e9d1399d58966a0ad64e9db30078334ccdf21f01fdf8",
)


def _literal_format_span(binary, fmt: int, lay: Layout) -> int | None:
    """Только конечный state0-путь: ни '%' ни variadic/runtime-переходов."""
    if lay.section(fmt) != "rdata":
        return None
    for offset in range(4096):
        if lay.section(fmt + offset) != "rdata":
            return None
        raw = binary.read(fmt + offset, 1)
        if not raw or len(raw) != 1:
            return None
        ch = raw[0]
        if ch == 0:
            return offset + 1
        # Only the audited printable ASCII path; control/locale paths stay debt.
        if not 0x20 <= ch <= 0x7A or ch == 0x25:
            return None
        kind = binary.read(0x00894140 + ch, 1)
        if not kind or len(kind) != 1:
            return None
        state = binary.read(0x00894160 + (kind[0] & 15) * 8, 1)
        if not state or len(state) != 1 or state[0] >> 4 != 0:
            return None
    return None


def _state0_literal(binary, start: int, data: bytes, lay: Layout) -> bool:
    """Whether literal bytes follow the audited one-byte state-zero path."""
    for offset, ch in enumerate(data):
        if (lay.section(start + offset) != "rdata"
                or not 0x20 <= ch <= 0x7A or ch == 0x25):
            return False
        kind = binary.read(0x00894140 + ch, 1)
        if not kind or len(kind) != 1:
            return False
        state = binary.read(0x00894160 + (kind[0] & 15) * 8, 1)
        if not state or len(state) != 1 or state[0] >> 4 != 0:
            return False
    return True


def _plain_decimal_format_span(binary, fmt: int, lay: Layout) -> int | None:
    """Finite span for literal text surrounding exactly one plain `%d`.

    The conversion consumes one signed 32-bit vararg and emits at most ten
    magnitude digits plus a sign, then the wrapper's terminating NUL.
    """
    if lay.section(fmt) != "rdata":
        return None
    raw = bytearray()
    for offset in range(4096):
        if lay.section(fmt + offset) != "rdata":
            return None
        ch = binary.read(fmt + offset, 1)
        if not ch or len(ch) != 1:
            return None
        if ch == b"\0":
            break
        raw.extend(ch)
    else:
        return None
    if raw.count(b"%") != 1:
        return None
    marker = raw.find(b"%")
    if raw[marker:marker + 2] != b"%d" or marker + 2 > len(raw):
        return None
    if not _state0_literal(binary, fmt, raw[:marker], lay):
        return None
    if not _state0_literal(binary, fmt + marker + 2, raw[marker + 2:], lay):
        return None
    return marker + 11 + len(raw) - marker - 2 + 1


def _constant_format_extents(binary, orig: Side, lay: Layout) -> dict:
    """Исходный reach, как bounds.extent; не свидетельство compiled-ABI."""
    if not getattr(orig, "call_sites", None):
        return {}
    for start, (size, digest) in _FORMAT_REGIONS.items():
        raw = binary.read(start, size)
        if raw is None or hashlib.sha256(raw).hexdigest() != digest:
            return {}
    helper_start, helper_size, helper_digest = _FORMAT_DECIMAL_DIVIDE
    helper = binary.read(helper_start, helper_size)
    decimal_helper_ok = (helper is not None
                         and hashlib.sha256(helper).hexdigest() == helper_digest)
    # The engine's state-zero dispatch must select the audited copy path.
    if binary.read(0x00463918, 4) != bytes.fromhex("232b4600"):
        return {}
    decimal_dispatch_ok = decimal_helper_ok and all(
        binary.read(address, len(expected)) == expected
        for address, expected in _FORMAT_DECIMAL_CELLS.items())
    proven = {}
    word = lambda value: value.to_bytes(4, "little")
    for key, contexts in orig.call_sites.items():
        dest, callee, seed = key
        if callee != _FORMAT_CALLEE or seed != "stack" or not contexts:
            continue
        spans = []
        for caller, site, fmt in contexts:
            if caller is None or site is None or fmt is None or not caller <= site:
                break
            # The source instruction bytes certify argument order, cdecl
            # destination and direct target, even if the collector lost ESP.
            setup = b"\x68" + word(fmt) + b"\x68" + word(dest)
            setup += b"\xe8" + word((callee - site - 5) & 0xFFFFFFFF)
            if binary.read(site - 10, 15) != setup:
                break
            span = _literal_format_span(binary, fmt, lay)
            if span is None and decimal_dispatch_ok:
                span = _plain_decimal_format_span(binary, fmt, lay)
            if (span is None or lay.section(dest) not in ("data", "bss")
                    or lay.section(dest + span - 1) != lay.section(dest)):
                break
            # A formatted buffer may not subsume a separately evidenced
            # direct field. In particular, an otherwise finite `%d` bound
            # can be wider than a small destination embedded among globals.
            if any(dest < address < dest + span for address in orig.direct):
                break
            spans.append(span)
        else:
            # Every observed call context must be finite; one unknown context
            # cannot be hidden by a different site's successfully proved span.
            proven[key] = max(spans)
    return proven


def extents(binary, con, orig: Side, lay: Layout, reach: bool = True,
            debt_rows: list[tuple[int, int, str, str]] | None = None):
    """Адрес -> самый дальний конец обращения у вызванных, и долг по причинам.

    Считается `reach` (запись или чтение), и не нужен весь `usable`: карте
    нужна нижняя граница, а не точный предел. Запись по неизвестному индексу
    и непрочитанная таблица `switch` её не портят -- прочие обращения всё
    равно настоящие. Портят незакрытый цикл и исчерпанный лимит: модель
    идёт дальше по витку, чей счётчик не знает, и смещения там сдвинуты на
    шаг, которого у оригинала могло не быть. `CarLoader::ServiceLoading`
    так «читала» `TheCarLoader` до `+0xe928` при массиве из 0x200 слов с
    `+0xb0`, а конструктор `EmitterGroup` на втором витке накрывал соседа
    `gEmitterSystem`. `reach=False` -- прежний счёт, только записи и только
    разобранные до конца, для контраста.
    """
    image = boundsmod.ImageSource(binary, con, disassemble)
    finite = _constant_format_extents(binary, orig, lay) if reach else {}
    if reach:
        for address, calls in orig.passed.items():
            for callee, seed in calls:
                span = _audited_descriptor_span(binary, address, callee, seed)
                if span is not None:
                    finite[(address, callee, seed)] = span
    cache: dict = {}
    far: dict[int, int] = {}
    debt: collections.Counter = collections.Counter()
    def mark_debt(a: int, callee: int, seed: str, reason: str) -> None:
        debt[reason] += 1
        if debt_rows is not None:
            debt_rows.append((a, callee, seed, reason))
    # Callee, который хоть где-то получает this в ecx: push перед таким
    # вызовом -- аргумент (callee снимет его своим `ret 0x4`), а не база.
    # Спрашивать с него протяжённость нельзя, и это не долг разбора.
    # Успешная пара при этом остаётся в `far`: callee может писать по
    # аргументу-указателю (`Get(this, out)`), и это честное свидетельство.
    this_callees = {callee for calls in orig.passed.values()
                    for (callee, seed) in calls if seed == "ecx"}
    forwarders: dict[int, bool] = {}
    empty: dict[int, bool] = {}
    for a, calls in orig.passed.items():
        if lay.section(a) == "rdata":
            continue
        for callee, seed in calls:
            if reach and _audited_empty_callee(binary, orig, a, callee, seed):
                continue
            if reach and _audited_noop_iterator(binary, orig, a, callee, seed):
                continue
            if (callee, seed) not in cache:
                # These audited readers call the x87 helper at 0x007C4B80.
                # Its backward JNE at 0x007C4BE9 targets a block that exits
                # without returning to the branch. Their read reaches are
                # +0x14 (Table::GetValue) and +0x140 (0x0078A700).
                cache[(callee, seed)] = boundsmod.extent(
                    image, callee, seed,
                    allow_acyclic_backedge=(
                        callee in (0x006533B0, 0x0078A700)
                        or _has_audited_x87_calls(binary, callee)))
            e = cache[(callee, seed)]
            if reach:
                got = None if e.loop or e.overflow else e.reach
            else:
                got = e.furthest if e.usable else None
            if got is None and not any((e.indexed, e.loop, e.overflow,
                                        e.indirect, e.tail)):
                got = finite.get((a, callee, seed))
            if got is not None:
                far[a] = max(far.get(a, 0), got)
                # Нижняя граница доказана, но за ней может быть ещё запись
                # после нераскрытого прямого продолжения. Пара получает
                # одну причину долга, как и все остальные строки реестра.
                if e.tail:
                    mark_debt(a, callee, seed, "прямой хвост")
            elif e.indexed:
                mark_debt(a, callee, seed, "запись по индексу")
            elif e.loop:
                mark_debt(a, callee, seed, "цикл")
            elif e.overflow:
                mark_debt(a, callee, seed, "предел шагов")
            elif e.indirect:
                mark_debt(a, callee, seed, "косвенный переход")
            elif e.tail:
                mark_debt(a, callee, seed, "прямой хвост")
            elif seed == "stack" and callee in this_callees:
                if callee not in forwarders:
                    forwarders[callee] = _stack_forwarder(image.body(callee))
                reason = "передача стекового аргумента" if forwarders[callee] \
                    else "аргумент this-вызова"
                mark_debt(a, callee, seed, reason)
            else:
                if callee not in empty:
                    body = image.body(callee)
                    if body is None:
                        empty[callee] = "нет"
                    elif all(m in ("ret", "nop")
                             for m, _o, _n in body.code.values()):
                        empty[callee] = "пустое"
                    else:
                        insns = body.code.values()
                        direct = any(m == "call" and _IMM.match(_o)
                                     for m, _o, _n in insns)
                        outside = any(m in ("call", "jmp") and "ds:" in _o
                                      for m, _o, _n in insns)
                        empty[callee] = "наружу" if outside and not direct \
                            else "иное"
                if empty[callee] == "пустое":
                    mark_debt(a, callee, seed, "пустое тело callee")
                elif empty[callee] == "наружу":
                    mark_debt(a, callee, seed, "уходит в чужой код")
                else:
                    mark_debt(a, callee, seed, "не обращается")
    return far, debt


def build(con, lay: Layout, orig: Side, far: dict[int, int],
          tables: dict[int, bool]) -> list[Obj]:
    spans: list[tuple[int, int, str]] = []
    for (va,) in con.execute("SELECT iat_va FROM imp"):
        spans.append((va, va + 4, "импорт"))
    for va, n in con.execute("SELECT va, len FROM str"):
        if lay.section(va):
            spans.append((va, va + n + 1, "строка"))
    for va, n in con.execute("SELECT va, n_entries FROM vtable"):
        if lay.section(va):
            spans.append((va, va + 4 * n, "vtable"))
    run = None
    for b in sorted(tables):
        if run and b == run[1]:
            run[1] += 1
        else:
            if run:
                spans.append((run[0], run[1], "обвязка EH"))
            run = [b, b + 1]
    if run:
        spans.append((run[0], run[1], "обвязка EH"))
    for a, forms in orig.direct.items():
        w = max([x[0] or 1 for x in forms] or [1])
        spans.append((a, a + w, "поле"))
    for a in orig.strides:
        spans.append((a, a + 1, "индекс"))
    for a, f in far.items():
        spans.append((a, a + max(f, 1), "протяжённость"))
    for a in orig.passed:
        spans.append((a, a + 1, "адрес отдан"))
    for a, e in orig.loops.items():
        spans.append((a, e, "предел цикла"))
    spans.sort()
    objs: list[Obj] = []
    for a, e, ev in spans:
        if objs and a < objs[-1].end and lay.section(a) == \
                lay.section(objs[-1].addr):
            o = objs[-1]
            o.end = max(o.end, e)
            if a != o.names[-1]:
                o.names.append(a)
            o.evidence.add(ev)
        else:
            objs.append(Obj(a, e, [a], {ev}))
    for i, o in enumerate(objs):
        sec = lay.section(o.addr)
        hi = getattr(lay, sec)[1]
        nxt = objs[i + 1].addr if i + 1 < len(objs) else hi
        o.limit = min(nxt, hi)
    return objs


def shape(o: Obj) -> str:
    # «Адрес отдан» вида не задаёт: строка, отданная `push` в `printf`,
    # остаётся строкой.
    ev = o.evidence - {"адрес отдан"}
    if not ev:
        return "адрес без обращений"
    if "импорт" in ev:
        return "импорт"
    for k in ("строка", "vtable", "обвязка EH"):
        if ev == {k}:
            return k
    if "протяжённость" in ev:
        return "объект"
    if "предел цикла" in ev:
        return "массив"
    if len(o.names) > 1:
        return "структура"
    if "индекс" in ev:
        return "массив"
    if "поле" in ev:
        return "скаляр"
    return "адрес без обращений"


# -- сверка с чужой картой ----------------------------------------------


def mangled_globals(root, lay: Layout) -> dict[int, str]:
    """Адрес -> мангленное имя данных (`@@0`..`@@3`) из чужой карты.

    Карта называет одно имя и по внутренним адресам объекта (IDA ставит его
    на всякую ссылку с добавкой), так что имя повторяется."""
    data = json.loads((root / "symbols.json").read_text())
    out: dict[int, str] = {}
    for n in data["names"]:
        if (not n["is_func"] and lay.section(n["addr"])
                and re.match(r"^\?[^?]", n["name"])
                and re.search(r"@@[0-3]", n["name"])):
            out.setdefault(n["addr"], n["name"])
    return out


def against_map(objs: list[Obj], names: dict[int, str]):
    """Два вопроса к карте объектов.

    Противоречие: наш объект накрывает адреса двух разных мангленных имён --
    двух глобалей в одном объекте не бывает, так что это либо ошибка
    свидетеля, либо ошибка карты (PDB других сборок). Полнота: у скольких
    имён, названных картой на нескольких адресах, наш объект накрывает все
    их адреса.
    """
    keys = sorted(names)
    clash = []
    for o in objs:
        i = bisect.bisect_left(keys, o.addr)
        j = bisect.bisect_left(keys, o.end)
        distinct = {names[a] for a in keys[i:j]}
        if len(distinct) > 1:
            clash.append((o, [(a, names[a]) for a in keys[i:j]]))
    spread = collections.defaultdict(list)
    for a in keys:
        spread[names[a]].append(a)
    starts = [o.addr for o in objs]
    multi = covered = 0
    for name, where in spread.items():
        if len(where) < 2 or where[-1] - where[0] > 0x100000:
            continue
        multi += 1
        k = bisect.bisect_right(starts, where[0]) - 1
        if k >= 0 and objs[k].addr <= where[0] and where[-1] < objs[k].end:
            covered += 1
    return clash, multi, covered


# -- тип из мангли ------------------------------------------------------

_PRIM = {"_N": (1, "bool"), "D": (1, "char"), "C": (1, "signed char"),
         "E": (1, "unsigned char"), "F": (2, "short"),
         "G": (2, "unsigned short"), "H": (4, "int"), "I": (4, "unsigned"),
         "J": (4, "long"), "K": (4, "unsigned long"), "M": (4, "float"),
         "N": (8, "double"), "_J": (8, "__int64"),
         "_K": (8, "unsigned __int64")}
_GLOBAL = re.compile(r"^\?[^@]+(?:@[^@]+)*@@[0-3](_N|_J|_K|[C-KMN])[AB]$")


def mangled_types(root, lay: Layout) -> dict[int, tuple[int, str, str]]:
    """Адрес -> (ширина, тип, имя) у глобалей простого типа из чужой карты."""
    data = json.loads((root / "symbols.json").read_text())
    out: dict[int, tuple[int, str, str]] = {}
    for n in data["names"]:
        if n["is_func"] or not lay.section(n["addr"]):
            continue
        m = _GLOBAL.match(n["name"])
        if m:
            w, t = _PRIM[m[1]]
            out[n["addr"]] = (w, t, n["name"])
    return out

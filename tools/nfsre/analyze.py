"""A single streaming pass over .text -> function map, xrefs, strings, vtables.

How function boundaries are recovered:
  1. Collect "seeds" — addresses known for certain to be the start of a
     function: the target of a direct call, the entry point, a vtable entry,
     the instruction right after int3 padding (MSVC 7.1 fills gaps with it),
     and the instruction right after a ret when it is 16-byte aligned and
     nothing branches to it.
  2. A function stretches from its seed to the next seed, with the trailing
     padding cut off.
The method is crude, but on an MSVC release build without relocations it gives
a very clean result, and it is refined by hand later via data/symbols.txt.

The last seeding rule exists because the others between them miss a whole
class. A function that nothing calls and that the linker did not pad away from
its neighbour produces no seed at all: it is not a call target, there is no
int3 before it, and it is in no vtable. It then disappears into the end of the
function in front of it, and that entry comes out twice its real length. There
are a couple of hundred of these, and one of them cost a round of work.

MSVC aligns every function to 16 bytes, so the alignment is what separates a
real function start from an early return in the middle of one. The branch-
target check is the other half: a loop head or switch case can be aligned too,
but something jumps to it, and a function start after a ret has no such
reference.
"""

from __future__ import annotations

import bisect
import re
import struct
from collections import defaultdict
from dataclasses import dataclass, field

from .binary import Binary
from .disasm import disassemble, hex_operands, stream_text

# Mnemonics after which control flow does not continue linearly.
_TERMINATORS = {"ret", "retf", "iret", "jmp", "ud2", "int3"}

# Of those, the ones that end a function rather than merely leaving the block.
# jmp is deliberately not here: a tail call does end a function, but so does
# every loop, and telling them apart needs more than the next instruction.
_RETURNS = {"ret", "retf", "iret"}

_BRANCH = re.compile(r"^(jmp|je|jne|jz|jnz|ja|jae|jb|jbe|jg|jge|jl|jle|js|jns|jo|jno|jp|jnp|jc|jnc|loop\w*)$")
_CONDITIONAL = re.compile(r"^(je|jne|jz|jnz|ja|jae|jb|jbe|jg|jge|jl|jle|js|jns|jo|jno|jp|jnp|jc|jnc|loop\w*)$")
_DIRECT_TARGET = re.compile(r"^0x([0-9a-fA-F]+)$")
_IAT_CALL = re.compile(r"^(?:DWORD PTR\s+)?ds:0x([0-9a-fA-F]+)$")

# `jmp DWORD PTR [eax*4+0x4278f0]` -- a switch dispatch. The operand is the
# jump table, which lives in .text right next to the function and is data,
# not code. Nothing else in the image looks like this.
_JUMP_TABLE = re.compile(r"^DWORD PTR \[e[a-z][a-z]\*4\+0x([0-9a-fA-F]+)\]$")
# `movzx ecx,BYTE PTR [eax+0x515440]` right in front of one: MSVC indexes a
# sparse switch through a byte array laid down behind the table itself.
_BYTE_TABLE = re.compile(r"BYTE PTR \[e[a-z][a-z]\+0x([0-9a-fA-F]+)\]")


@dataclass
class Function:
    va: int
    end: int
    seed: str                      # why this was taken to be a function start
    insns: int = 0
    calls_out: set[int] = field(default_factory=set)
    indirect_calls: int = 0
    string_refs: set[int] = field(default_factory=set)
    data_refs: set[int] = field(default_factory=set)
    imports_used: set[int] = field(default_factory=set)

    @property
    def size(self) -> int:
        return self.end - self.va


@dataclass
class Analysis:
    functions: dict[int, Function]
    xrefs: list[tuple[int, int, str]]
    strings: dict[int, tuple[str, str]]     # va -> (text, 'ascii'|'utf16')
    vtables: dict[int, list[int]]
    callers: dict[int, set[int]]
    data_names: list[int]                   # имена из symbols.txt вне кода


# --- strings --------------------------------------------------------------

_PRINTABLE = bytes(range(0x20, 0x7F)) + b"\t\r\n"


def scan_strings(binary: Binary, min_len: int = 4) -> dict[int, tuple[str, str]]:
    """ASCII and UTF-16LE strings in the non-executable sections."""
    out: dict[int, tuple[str, str]] = {}
    printable = set(_PRINTABLE)
    for sec in binary.sections:
        if sec.executable or sec.name == ".rsrc":
            continue
        blob = binary.data[sec.raw_off:sec.raw_off + min(sec.raw_size, sec.vsize)]
        # ASCII
        start = None
        for i, byte in enumerate(blob):
            if byte in printable:
                if start is None:
                    start = i
            else:
                if start is not None and byte == 0 and i - start >= min_len:
                    out[sec.va + start] = (blob[start:i].decode("ascii", "replace"), "ascii")
                start = None
        # UTF-16LE: the same scan over even positions with a zero high byte
        i = 0
        while i + 2 * min_len <= len(blob):
            if blob[i] in printable and blob[i + 1] == 0:
                j = i
                while j + 1 < len(blob) and blob[j] in printable and blob[j + 1] == 0:
                    j += 2
                if (j - i) // 2 >= min_len and blob[i:j:2].isascii():
                    va = sec.va + i
                    if va not in out:
                        out[va] = (blob[i:j:2].decode("ascii", "replace"), "utf16")
                i = j + 2
            else:
                i += 1
    return out


# --- vtables --------------------------------------------------------------

def scan_vtables(binary: Binary, min_entries: int = 4) -> dict[int, list[int]]:
    """Runs of dwords that point into .text without exception.

    RTTI is disabled in the release build, so there are no class names — but
    the tables themselves are visible, and they give us the virtual methods
    that do not appear among the call targets.

    A dword counts only where the image's own relocation table says an
    address lives. Without that, string bytes that happened to fall inside
    .text stretched tables by a word (`" %s"` at 0x008B7D38, `"%$d"` at
    0x0089C2D0) and put a function start into padding (0x0073252B).
    """
    pointers = set(binary.relocations())
    out: dict[int, list[int]] = {}
    for sec in binary.sections:
        if sec.executable or sec.name == ".rsrc":
            continue
        blob = binary.data[sec.raw_off:sec.raw_off + min(sec.raw_size, sec.vsize)]
        run: list[int] = []
        run_start = 0
        for off in range(0, len(blob) - 3, 4):
            ptr = int.from_bytes(blob[off:off + 4], "little")
            if binary.is_code(ptr) and sec.va + off in pointers:
                if not run:
                    run_start = off
                run.append(ptr)
            else:
                run_start, run = _trim_head(run_start, run)
                if _plausible_vtable(run, min_entries):
                    out[sec.va + run_start] = run
                run = []
        run_start, run = _trim_head(run_start, run)
        if _plausible_vtable(run, min_entries):
            out[sec.va + run_start] = run
    return out


def _trim_head(run_start: int, run: list[int]) -> tuple[int, list[int]]:
    """Drop unaligned dwords from the front of a run.

    A run begins wherever the first dword that happens to fall inside .text
    stands, and that is one dword too early ten times over: the word in front
    of a table — the tail of whatever data precedes it — lands in range by
    chance. It gives itself away by not being aligned on 16, which every
    function start in this build is. Seeded, it opened a function in the
    middle of a live body and left the rest of that body looking free.
    """
    cut = 0
    while cut < len(run) and run[cut] % 16:
        cut += 1
    return run_start + 4 * cut, run[cut:]


def _plausible_vtable(run: list[int], min_entries: int) -> bool:
    """Weed out random chains of dwords that merely look like pointers.

    MSVC 7.1 aligns functions on 16 bytes, so a real vtable consists almost
    entirely of aligned addresses. A random coincidence does not do that.
    """
    if len(run) < min_entries:
        return False
    # One address repeated the whole way is a data table, not a table of
    # methods: 0x00600060, 0x00700070 and 0x00800080 stand four in a row at
    # 0x0090B1C0 and further, and each of the three is 16-aligned by chance.
    if len(set(run)) < 2:
        return False
    aligned = sum(1 for p in run if p % 16 == 0)
    return aligned / len(run) >= 0.8


# --- data in .text ---------------------------------------------------------

def scan_text_data(binary: Binary) -> dict[int, int]:
    """Object tables of DirectInput data formats, linked into .text.

    dinput8.lib ships c_dfDIMouse, c_dfDIKeyboard and c_dfDIJoystick2 with
    their DIOBJECTDATAFORMAT arrays in the code section. The stream decodes
    them as instructions -- `add [eax],al`, conditional jumps, calls into
    nowhere -- and one such call, at 0x00861ED9, seeded 0x00869EDE and cut an
    unwind funclet in two. Each array is found through its DIDATAFORMAT in
    .rdata: {0x18, 0x10, flags, data size, count, rgodf}, sixteen bytes per
    object. Three of them: 0x007E7DB0 (164), 0x00860FA0 (11), 0x00861050
    (256), each ending exactly where the next record begins.
    """
    out: dict[int, int] = {}
    for sec in binary.sections:
        if sec.executable or sec.name == ".rsrc":
            continue
        size = min(sec.raw_size, sec.vsize)
        blob = binary.data[sec.raw_off:sec.raw_off + size]
        for off in range(0, len(blob) - 23, 4):
            size, obj, _, _, count, table = struct.unpack_from("<6I", blob, off)
            if size == 0x18 and obj == 0x10 and count and binary.is_code(table):
                out[table] = 16 * count
    # Восемь байт подписи 'VC20XC00', которую CRT кладёт перед
    # _except_handler3 (0x007CD5DC): поток читает их как `push esi; inc
    # ebx; ...`, а правило after-size сделало бы из них тело.
    for sec in binary.sections:
        if not sec.executable:
            continue
        blob = binary.data[sec.raw_off:sec.raw_off + min(sec.raw_size, sec.vsize)]
        for m in re.finditer(rb"VC20XC00", blob):
            out[sec.va + m.start()] = 8
    return out


# --- tails behind a hand-measured size ----------------------------------

# Набивка между телами: `lea esp,[esp+0]`, `lea esp,[esp]`, `lea ecx,[ecx+0]`,
# `mov edi,edi`, `nop`, `int3` и нули выравнивания.
_FILLERS = (b"\x8d\xa4\x24\x00\x00\x00\x00", b"\x8d\x64\x24\x00",
            b"\x8d\x49\x00", b"\x8b\xff", b"\x90", b"\xcc", b"\x00")
_ENDS = {"ret", "retf", "iret", "jmp", "int", "int3"}


def _after_size(binary: Binary, sizes: dict[int, int], seeds: dict[int, str],
                targets: set[int]) -> list[int]:
    ordered = sorted(seeds)
    text_end = max(s.end for s in binary.sections if s.executable)
    out: list[int] = []
    for va, size in sizes.items():
        if not size or not binary.is_code(va):
            continue
        pos = va + size
        i = bisect.bisect_right(ordered, va)
        stop = ordered[i] if i < len(ordered) else text_end
        while pos < stop:
            raw = binary.read(pos, min(8, stop - pos)) or b""
            filler = next((f for f in _FILLERS if raw.startswith(f)), None)
            if filler is not None:
                pos += len(filler)
                continue
            end = None
            body = disassemble(binary, pos, stop)
            for ins in body:
                nxt = ins.va + ins.size
                if ins.mnem in _ENDS and nxt not in targets:
                    end = nxt
                    break
            if end is None:
                # Прогон, не кончившийся передачей, телом становится, только
                # если он проваливается в следующую запись целой инструкцией
                # (кусок диспетчера x87 перед своим продолжением). Пять байт
                # за `ret` на 0x0040174A (`ac 6a 82 66 00`) целой инструкцией
                # в 0x00401750 не входят -- это мусор выравнивания.
                last = body[-1] if body else None
                if last is None or last.va + last.size != stop or any(
                        i.mnem.startswith(("(bad)", "data16")) for i in body):
                    print(f"  after-size: 0x{pos:08X}..0x{stop:08X} не тело")
                    break
                end = stop
            out.append(pos)
            pos = end
    return out


# --- main pass ------------------------------------------------------------

def analyze(binary: Binary, *, manual=frozenset(), sizes=None,
            progress=None) -> Analysis:
    strings = scan_strings(binary)
    vtables = scan_vtables(binary)

    iat = {addr for addr, _, _ in binary.imports()}
    text_data = scan_text_data(binary)
    data_starts = sorted(text_data)

    def in_text_data(va: int) -> bool:
        i = bisect.bisect_right(data_starts, va) - 1
        return i >= 0 and va < data_starts[i] + text_data[data_starts[i]]

    insn_addrs: list[int] = []
    insn_sizes: list[int] = []
    padding: set[int] = set()            # addresses of the int3 padding
    seeds: dict[int, str] = {binary.entry_point: "entry"}
    xrefs: list[tuple[int, int, str]] = []
    # temporary storage for references: (instruction address, target, kind)
    refs: list[tuple[int, int, str]] = []

    call_targets: set[int] = set()
    conditional_targets: set[int] = set()
    jump_tables: set[int] = set()
    byte_tables: set[int] = set()
    code_ptr_candidates: list[tuple[int, int, str]] = []
    # Confirmed only after the pass, once every branch target is known.
    after_ret_candidates: list[int] = []
    after_pad_candidates: list[int] = []
    # A prologue that follows a `ret` or a direct `jmp` at a real instruction
    # boundary. Above 0x00700000 MSVC packs bodies tight: no int3 padding and
    # no 16-byte alignment, so neither of the two rules below reaches them,
    # and the analysis glues the run into one record. 0x007D8900 is three
    # functions in the image and one in the database; the third of them,
    # 0x007D897B, is the target of a tail jump from 0x0085EAEC, and until it
    # had a body of its own that jump had nowhere to land.
    after_transfer_candidates: list[int] = []
    prev_was_pad = False
    prev_was_ret = False
    prev_was_transfer = False
    pending_prologue: int | None = None
    # Instructions the one before could not fall into: it was a return, any
    # jump, or padding. Read back by the code-pointer rule below.
    after_flow_break: set[int] = set()
    prev_breaks_flow = True
    count = 0
    for ins in stream_text(binary):
        insn_addrs.append(ins.va)
        insn_sizes.append(ins.size)
        if prev_breaks_flow:
            after_flow_break.add(ins.va)
        prev_breaks_flow = (ins.mnem in _RETURNS or ins.mnem == "jmp"
                            or ins.mnem == "int3")
        count += 1
        if progress and count % 250_000 == 0:
            progress(count)

        if ins.mnem == "int3" or in_text_data(ins.va):
            padding.add(ins.va)
            prev_was_pad = True
            prev_was_ret = False
            prev_was_transfer = False
            pending_prologue = None
            continue
        if prev_was_pad:
            # The linker aligns functions on 16 bytes; an unaligned address
            # after int3 is almost always garbage inside the padding itself.
            if ins.va % 16 == 0:
                after_pad_candidates.append(ins.va)
            prev_was_pad = False
        elif prev_was_ret and ins.va % 16 == 0:
            after_ret_candidates.append(ins.va)
        prev_was_ret = ins.mnem in _RETURNS

        # `push ebp; mov ebp,esp` is a frame prologue and nothing else: MSVC
        # never writes the pair in the middle of a body. Confirmed on the
        # instruction after, because one `push ebp` on its own is an argument.
        if pending_prologue is not None:
            if ins.mnem == "mov" and (ins.ops or "").strip() == "ebp,esp":
                after_transfer_candidates.append(pending_prologue)
            pending_prologue = None
        elif (prev_was_transfer and ins.mnem == "push"
                and (ins.ops or "").strip() == "ebp"):
            pending_prologue = ins.va
        prev_was_transfer = (ins.mnem in _RETURNS
                             or (ins.mnem == "jmp"
                                 and (ins.ops or "").startswith("0x")))

        ops = ins.ops
        if not ops:
            continue

        if ins.mnem == "call":
            m = _DIRECT_TARGET.match(ops)
            if m:
                target = int(m.group(1), 16)
                if binary.is_code(target):
                    call_targets.add(target)
                    seeds.setdefault(target, "call-target")
                    refs.append((ins.va, target, "call"))
                continue
            m = _IAT_CALL.search(ops)
            if m:
                slot = int(m.group(1), 16)
                if slot in iat:
                    refs.append((ins.va, slot, "import"))
                    continue
            refs.append((ins.va, 0, "indirect-call"))
            continue

        if _BRANCH.match(ins.mnem):
            m = _JUMP_TABLE.match(ops)
            if m:
                table = int(m.group(1), 16)
                if binary.is_code(table):
                    jump_tables.add(table)
                    refs.append((ins.va, table, "jump-table"))
                continue
            m = _DIRECT_TARGET.match(ops)
            if m:
                target = int(m.group(1), 16)
                refs.append((ins.va, target, "branch"))
                # Only the two-byte form. Its displacement is eight bits, so
                # it cannot reach further than 127 bytes and is necessarily
                # inside one body. The six-byte form reaches anywhere and does
                # cross bodies: 0x007C9887 jumps 0xF000 bytes ahead into the
                # SSE2 sister of ceil, which is a function of its own and has
                # its own prologue.
                if ins.size == 2 and _CONDITIONAL.match(ins.mnem):
                    conditional_targets.add(target)
                continue

        if ins.mnem in ("movzx", "movsx"):
            m = _BYTE_TABLE.search(ops)
            if m:
                table = int(m.group(1), 16)
                if binary.is_code(table):
                    byte_tables.add(table)
                    refs.append((ins.va, table, "jump-table"))
                continue

        # Everything else: immediate values that look like addresses.
        for value in hex_operands(ops):
            if value in strings:
                refs.append((ins.va, value, "string"))
            elif value in iat:
                refs.append((ins.va, value, "import"))
            elif binary.is_code(value):
                # A code pointer candidate. We can only confirm it after the
                # pass, once every call target is known: a 32-bit constant
                # lands inside 4.7 MB of .text by chance easily enough.
                code_ptr_candidates.append((ins.va, value, ins.mnem))
            elif binary.is_valid(value):
                refs.append((ins.va, value, "data"))

    # A switch table is data sitting in .text, and the address of one is the
    # operand of the dispatch that reads it -- indistinguishable, to the pass
    # above, from a pointer to code. 135 of them were entered in the database
    # as functions; 121 passed the free-leaf filter of the work queue, and a
    # replacement on any of them would have written an E9 into a live table and
    # sent the switch of the original into our code down whichever arm the
    # first four bytes happened to name. Seed them, so that the body in front
    # keeps its boundary, but seed them as what they are.
    #
    # Every dword of such a table is an arm of the switch, and an arm is a
    # point inside somebody's body, never the start of a function. Arms land
    # right behind the `jmp` that ends the previous one and on a 16-byte
    # boundary -- exactly what the after-return rule looks for. 40 of them
    # were entered as functions of their own, and the smallest passed the
    # free-leaf filter at 16 bytes and four instructions.
    switch_arms: set[int] = set()
    table_ends: set[int] = set()
    table_extent: dict[int, int] = {}
    for table in jump_tables:
        i = 0
        for i in range(256):
            raw = binary.read(table + 4 * i, 4)
            if not raw or len(raw) < 4:
                break
            value = int.from_bytes(raw, "little")
            if not binary.is_code(value):
                break
            switch_arms.add(value)
        table_ends.add(table + 4 * i)
        table_extent[table] = table + 4 * i
    # A body the linker shared between an arm and a real entry is called
    # directly as well; that one keeps its seed.
    switch_arms -= call_targets

    # `movzx r,BYTE PTR [r+0x...]` is not only the sparse-switch index; the
    # same shape reads an ordinary byte array whose address happens to land in
    # .text. An address something calls directly is a function whatever else
    # reads it, so it keeps the seed it earned.
    for table in (jump_tables | byte_tables) - call_targets:
        seeds[table] = "jump-table"

    # A 16-byte-aligned instruction right after a ret that nothing jumps to.
    # Anything reachable by a branch is an early return followed by more of the
    # same function, not a new one.
    branch_targets = {dst for _, dst, kind in refs if kind == "branch"}
    for va in after_ret_candidates:
        if va not in branch_targets and va not in switch_arms:
            seeds.setdefault(va, "after-return")

    # An address a SHORT conditional jump lands on is inside somebody's body:
    # eight bits of displacement do not reach out of one. The alignment after
    # int3 says nothing on its own — the debug CRT writes
    # `cmp eax,1; jne $+3; int3` after every `_CrtDbgReport`, where the `cc`
    # is a live breakpoint and the instruction behind it is aligned by luck.
    # Seeding there cut eleven bodies in two and left the tails looking like
    # free leaves for the next batch to overwrite; a twelfth, the epilogue of
    # strchr, the linker had moved in front of its own entry.
    for va in after_pad_candidates:
        if va not in conditional_targets and va not in switch_arms:
            seeds.setdefault(va, "after-padding")


    # An address is moved or pushed; a bit mask is anded, ored, tested and
    # compared. Four values that appear nowhere but as the immediate of such
    # an instruction were seeded as functions, and every one of the four cut a
    # live body in two: `and ebp,0x700000` split 0x006FFF90 at its middle, and
    # `or edi,0x808080`, `and eax,0x563000`, `cmp ecx,0x4F1A00` did the same
    # elsewhere. Being a call target overrules this -- a real function may well
    # be compared against.
    #
    # One mask site is enough to condemn the value, not all of them: a flag
    # word is also *stored* whole, and `mov DWORD PTR [edx],0x800000` looks
    # exactly like storing a function pointer. 0x00800000 is tested, anded,
    # ored and compared at sixteen places and moved at four, and the four
    # bought it a seed that cut 0x007FFFF9 off its own prologue -- the tail
    # ended `leave; ret` with ebp/ebx/esi/edi established below the seed, so a
    # replacement there would have put its `E9` inside a live body. It is the
    # only such value in the image; the other 138 code-pointer seeds are not
    # touched by any mask instruction at all.
    masks = {"and", "or", "xor", "test", "cmp"}
    carried: dict[int, set[str]] = {}
    for _, value, mnem in code_ptr_candidates:
        carried.setdefault(value, set()).add(mnem)

    # A constant stored whole can also be a size or a flag word that happens
    # to be aligned. `mov DWORD PTR [eax+0x40],0x7F0000` at 0x0081DE01 seeded
    # 0x007F0000, which is the fourth instruction of a copy loop that starts
    # at the branch target 0x007EFFFA: the seed cut 0x007EFF71 in two, and the
    # tail looked like a free leaf. The seed is dropped when a straight run
    # reaches it from a proven branch target with nothing in between that
    # could end a body. Being preceded by an ordinary instruction is not
    # enough on its own: 0x00522CF0 follows a switch table the stream decoded
    # as `sub`, and it is a real function.
    def falls_into(value: int) -> bool:
        i = bisect.bisect_left(insn_addrs, value)
        if i >= len(insn_addrs) or insn_addrs[i] != value:
            return False
        for j in range(i, max(i - 64, 0), -1):
            va = insn_addrs[j]
            if va in after_flow_break:
                return False
            if va in jump_tables or va in byte_tables:
                return False
            if j != i and (va in branch_targets or va in conditional_targets):
                return True
        return False

    for src, value, _ in code_ptr_candidates:
        if value in jump_tables or value in byte_tables or value in switch_arms:
            continue
        if value not in call_targets and (carried[value] & masks):
            continue
        if value not in call_targets and falls_into(value):
            continue
        if value % 16 == 0 or value in call_targets:
            seeds.setdefault(value, "code-pointer")
            refs.append((src, value, "funcptr"))

    # A dword in .rdata that lands in .text is a vtable entry only if it is a
    # function at all. Two of the twenty-seven sat in the middle of a live
    # instruction: 0x004C5453 inside `mov edi,[edx+0x8]` at 0x004C5452 and
    # 0x00642425 inside `call 0x63BA70` at 0x00642423. Each cut the tail off
    # the body in front -- 0x004C4DB0 was 1701 bytes where the image has 1848,
    # and 0x00642420 was 8 where its three twins next door are 38 -- and each
    # left that tail in the database as a body of its own, which `make next`
    # offers as a free leaf and a replacement would open with an `E9` written
    # into live code.
    #
    # The linear stream alone does not decide it: the stream itself derails on
    # data in .text, and thirty addresses something calls directly are absent
    # from it. So the seed is dropped only when all four say so at once --
    # absent from the stream, called by nobody, not a branch target, not
    # 16-byte aligned, and no padding byte in front of it. Removing any one of
    # the four brings back twelve real entries, among them a SEH frame and a
    # thunk whose whole body is one tail `jmp`.
    insn_starts = set(insn_addrs)
    for vt_va, entries in vtables.items():
        for i, target in enumerate(entries):
            if (target not in insn_starts
                    and target not in call_targets
                    and target not in branch_targets
                    and target % 16 != 0):
                prev = binary.read(target - 1, 1)
                if prev and prev[0] not in (0x00, 0xCC):
                    continue
                # Невыровненный вход, который сам лежит в набивке `int3`:
                # слово таблицы попало в середину выравнивания (0x0073252B
                # между `ret 4` и следующим телом), кода там нет.
                if binary.read(target, 1) == b"\xcc":
                    continue
            seeds.setdefault(target, "vtable")
            xrefs.append((vt_va + 4 * i, target, "vtable"))

    # Addresses from data/symbols.txt are starts somebody measured by hand.
    # The automatic rules cannot see a boundary that two ret-less bodies or a
    # thunk row glue over, and until this seed existed such an address simply
    # vanished from the database without a word.
    # An address from data/symbols.txt outside an executable section names a
    # table, a vtable or a global -- not a function. Seeding one puts a row
    # with no instructions into `func`, where it inflates the denominator of
    # `make stat`, turns up in `make next` as a free leaf, and is reported by
    # `make db` as a size conflict against an analysis that never looked
    # there. Sixty-five such rows lived in the base until 2 September 2026.
    data_names = sorted(va for va in manual if not binary.is_code(va))
    for va in manual:
        if binary.is_code(va):
            seeds.setdefault(va, "manual")

    # The prologues collected above, and last, so that a name from
    # data/symbols.txt keeps its own seed. A switch arm is a point inside
    # somebody's body and a SHORT conditional jump cannot leave one, so both
    # keep the record they already belong to. An unconditional `jmp` is no
    # objection at all: that is exactly how a tail call reaches an entry --
    # 0x0085EAEC jumps into 0x007D893E, and while the branch counted against
    # it the jump landed in the middle of a record and `make arity` had
    # nowhere to take its evidence from.
    for va in after_transfer_candidates:
        if va not in conditional_targets and va not in switch_arms:
            seeds.setdefault(va, "after-transfer")

    # Размер из data/symbols.txt режет запись анализа, и до 30 сентября
    # 2026 хвост за ручной границей не доставался никому: 49 дыр, 1 603
    # байта кода вне базы и вне знаменателя `make stat` -- мелкие тела,
    # которые MSVC пакует вплотную (0x0081DA2D и 0x0081DA5A за 0x0081DA00,
    # первое зовёт 0x00822420, и одно это держало ту живой), куски
    # диспетчера x87. Хвост режется на тела так: набивка (`int3`, `nop`,
    # нули, `lea r,[r+0]`, `mov edi,edi`) пропускается, тело кончается
    # передачей управления (`ret`, `jmp`, `int`), за которой следующая
    # инструкция не цель перехода; там начинается следующее.
    hand_seeds = _after_size(binary, sizes or {}, seeds,
                             conditional_targets | branch_targets)
    for va in hand_seeds:
        seeds.setdefault(va, "after-size")

    # The table ends where its dwords stop pointing into code, and what the
    # linker put behind it may be a function. The linear pass cannot see one
    # there: it decoded the table as instructions and came out of it in step
    # with nothing -- no `ret`, no padding -- so neither after-return nor
    # after-padding fires. Seventeen bodies sat inside records seeded
    # `jump-table`, out of the denominator and out of the work queue:
    # 0x00557CF0 behind 0x00557CD4 has a full EH frame (`push -1; push
    # 0x870C04`). Fifteen of them nothing in the image points at; 0x0054FC40
    # and 0x00622DA0 have one absolute reference each. Only a 16-byte
    # boundary reached over nothing but padding counts; a byte table directly
    # behind is seeded above as what it is. Last of all, after after-transfer,
    # so that every seed with evidence of its own keeps its name.
    for end in table_ends:
        va = end
        while va % 16:
            pad = binary.read(va, 1)
            if not pad or pad[0] not in (0xCC, 0x90):
                break
            va += 1
        if va % 16 or va in jump_tables or va in byte_tables:
            continue
        if va in switch_arms or va in conditional_targets:
            continue
        seeds.setdefault(va, "after-table")

    # Nor does anything start inside a switch table. Decoded as instructions,
    # its dwords come out as a `ret` now and then (0xC3 is the low byte of
    # 0x0054C3xx), and the after-return rule then cut the tail of the table
    # off as a body of its own: 0x0054C560, 0x0060C3C0 and 0x0068CB40 behind
    # their tables, and 0x007A65A0, which the dispatch names with an offset
    # and so looked like a code pointer. An arm the linker shared with a real
    # entry is called directly and keeps its seed, as above.
    for table, end in table_extent.items():
        for inner in [v for v in seeds if table < v < end]:
            if inner not in call_targets:
                del seeds[inner]

    # Data is data whatever the stream made of it, and nothing starts inside.
    for va, size in text_data.items():
        for inner in [v for v in seeds if va < v < va + size]:
            del seeds[inner]
        seeds[va] = "text-data"

    # --- function boundaries ---
    ordered = sorted(seeds)
    text_end = max(s.end for s in binary.sections if s.executable)
    functions: dict[int, Function] = {}
    for i, va in enumerate(ordered):
        stop = ordered[i + 1] if i + 1 < len(ordered) else text_end
        functions[va] = Function(va=va, end=stop, seed=seeds[va])

    # One pass: count the instructions and find the last non-padding one —
    # that is what sets the real end of the function, without trailing padding.
    starts = ordered
    real_end: dict[int, int] = {}
    for va, size in zip(insn_addrs, insn_sizes):
        if va in padding:
            continue
        idx = bisect.bisect_right(starts, va) - 1
        if idx < 0:
            continue
        owner = starts[idx]
        functions[owner].insns += 1
        real_end[owner] = va + size
    for va, fn in functions.items():
        fn.end = real_end.get(va, fn.va)
    for va, size in text_data.items():
        functions[va].end = va + size
        functions[va].insns = 0

    # The stream came out of a switch table out of step, and the instruction
    # it decoded across the table's end swallowed the first bytes of the body
    # behind it: 0x004AECA0 is a lone `ret` that the stream read as the tail
    # of an instruction starting inside the table, and its record came out
    # empty. Such a body is decoded from its own address, and the table in
    # front is cut where the body begins.
    known = set(insn_addrs)
    for i, va in enumerate(ordered):
        if seeds[va] != "after-table" or va in known:
            continue
        stop = ordered[i + 1] if i + 1 < len(ordered) else text_end
        body = [ins for ins in disassemble(binary, va, stop)
                if ins.mnem != "int3"]
        fn = functions[va]
        fn.insns = len(body)
        fn.end = body[-1].va + body[-1].size if body else va
        if i > 0 and functions[ordered[i - 1]].end > va:
            functions[ordered[i - 1]].end = va

    # --- distribute the references over the functions ---
    callers: dict[int, set[int]] = defaultdict(set)
    for src, dst, kind in refs:
        idx = bisect.bisect_right(starts, src) - 1
        owner = starts[idx] if idx >= 0 else None
        if owner is None:
            continue
        fn = functions[owner]
        if kind == "call":
            fn.calls_out.add(dst)
            callers[dst].add(owner)
            xrefs.append((src, dst, "call"))
        elif kind == "indirect-call":
            fn.indirect_calls += 1
        elif kind == "string":
            fn.string_refs.add(dst)
            xrefs.append((src, dst, "string"))
        elif kind == "import":
            fn.imports_used.add(dst)
            xrefs.append((src, dst, "import"))
        elif kind == "funcptr":
            callers[dst].add(owner)
            xrefs.append((src, dst, "funcptr"))
        elif kind == "data":
            fn.data_refs.add(dst)
            xrefs.append((src, dst, "data"))
        elif kind == "branch":
            pass

    return Analysis(
        functions=functions,
        xrefs=xrefs,
        strings=strings,
        vtables=vtables,
        callers=dict(callers),
        data_names=data_names,
    )

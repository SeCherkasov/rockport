"""An objdump wrapper: streaming parse of .text and selective disassembly.

Holding all 1.8M instructions in memory at once is expensive and unnecessary.
The analysis runs as a single streaming pass, and a particular function is
disassembled again on demand — over one range that is instantaneous.
"""

from __future__ import annotations

import re
import subprocess
from dataclasses import dataclass
from typing import Iterator

from .binary import Binary

# "  4c4040:\t00 00                \tadd    BYTE PTR [eax],al"
_LINE = re.compile(r"^\s*([0-9a-fA-F]+):\t([0-9a-fA-F ]+?)\s*(?:\t(.*))?$")

# Any hexadecimal literal that might turn out to be an address.
_HEX = re.compile(r"0x([0-9a-fA-F]{5,8})\b")

_OBJDUMP = "objdump"

# Окно образа игры: ImageBase 0x00400000 и конец резерва `.otext`, в котором
# лежит образ оригинала. Свой код в exe стоит выше (`.text` с 0x00A79000),
# поэтому прямой `call`/`jmp` с целью из этого окна в копии exe (make view)
# ссылается на адрес оригинала, а не на тело модуля.
GAME_LOW = 0x00400000
GAME_HIGH = 0x00A79000


@dataclass(slots=True)
class Insn:
    va: int
    size: int
    mnem: str
    ops: str
    raw: str

    @property
    def end(self) -> int:
        return self.va + self.size

    def __str__(self) -> str:
        return f"{self.va:08x}  {self.mnem:<7} {self.ops}"


def _parse(stream: Iterator[str]) -> Iterator[Insn]:
    pending: Insn | None = None
    for line in stream:
        m = _LINE.match(line)
        if m is None:
            continue
        va = int(m.group(1), 16)
        nbytes = len(m.group(2).split())
        text = (m.group(3) or "").strip()
        if not text:
            # Continuation bytes of the previous instruction — objdump wraps long ones.
            if pending is not None and pending.end == va:
                pending.size += nbytes
            continue
        if pending is not None:
            yield pending
        mnem, _, ops = text.partition(" ")
        # objdump appends comments like "# 0x892abc <...>" — they duplicate the operand.
        ops = ops.split("#", 1)[0].strip()
        pending = Insn(va=va, size=nbytes, mnem=mnem.strip(), ops=ops, raw=text)
    if pending is not None:
        yield pending


def disassemble(binary: Binary, start: int, end: int) -> list[Insn]:
    """Disassemble [start, end). For one function — fractions of a millisecond."""
    proc = subprocess.run(
        [_OBJDUMP, "-d", "-z", "-M", "intel",
         f"--start-address=0x{start:x}", f"--stop-address=0x{end:x}",
         str(binary.path)],
        capture_output=True, text=True, check=True,
    )
    return list(_parse(iter(proc.stdout.splitlines())))


def stream_text(binary: Binary) -> Iterator[Insn]:
    """Stream out every instruction of the executable sections."""
    for sec in binary.sections:
        if not sec.executable:
            continue
        proc = subprocess.Popen(
            [_OBJDUMP, "-d", "-z", "-M", "intel",
             f"--start-address=0x{sec.va:x}", f"--stop-address=0x{sec.end:x}",
             str(binary.path)],
            stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True, bufsize=1 << 20,
        )
        assert proc.stdout is not None
        try:
            yield from _parse(proc.stdout)
        finally:
            proc.stdout.close()
            proc.wait()


def hex_operands(ops: str) -> list[int]:
    """Every hexadecimal literal in the operands — address candidates."""
    return [int(h, 16) for h in _HEX.findall(ops)]

"""Name hashing, mirrored from the original at 0x004517C0.

The engine keeps no textual attribute names: a string is reduced to a 32-bit
hash and every Attrib lookup goes through it. This is Jenkins lookup2 (Bob
Jenkins, 1996) seeded with 0xABCDEF00.

The implementation was recovered from the disassembly and then confirmed
against 24 reference values measured inside the running game — twelve string
lengths times two seeds, which covers every branch of the tail switch.
"""

from __future__ import annotations

MASK = 0xFFFFFFFF

# Golden ratio, 2^32 / phi. The initial value of both a and b.
GOLDEN_RATIO = 0x9E3779B9

# The seed hardcoded into every wrapper around the core routine.
SEED = 0xABCDEF00


def _mix(a: int, b: int, c: int) -> tuple[int, int, int]:
    """The three-round avalanche step, identical to the original's unrolled form."""
    a = (a - b - c) & MASK; a ^= c >> 13
    b = (b - c - a) & MASK; b ^= (a << 8) & MASK
    c = (c - a - b) & MASK; c ^= b >> 13
    a = (a - b - c) & MASK; a ^= c >> 12
    b = (b - c - a) & MASK; b ^= (a << 16) & MASK
    c = (c - a - b) & MASK; c ^= b >> 5
    a = (a - b - c) & MASK; a ^= c >> 3
    b = (b - c - a) & MASK; b ^= (a << 10) & MASK
    c = (c - a - b) & MASK; c ^= b >> 15
    return a, b, c


def hash_bytes(data: bytes, seed: int = SEED) -> int:
    """Hash a byte buffer the way the original does."""
    a = b = GOLDEN_RATIO
    c = seed
    length = len(data)

    i = 0
    rest = length
    while rest >= 12:
        a = (a + int.from_bytes(data[i:i + 4], "little")) & MASK
        b = (b + int.from_bytes(data[i + 4:i + 8], "little")) & MASK
        c = (c + int.from_bytes(data[i + 8:i + 12], "little")) & MASK
        a, b, c = _mix(a, b, c)
        i += 12
        rest -= 12

    # The low byte of c is taken by the length, so the tail is shifted up.
    # The original implements this as a jump table at 0x004519A4 with no breaks.
    c = (c + length) & MASK
    if rest >= 11: c = (c + (data[i + 10] << 24)) & MASK
    if rest >= 10: c = (c + (data[i + 9] << 16)) & MASK
    if rest >= 9:  c = (c + (data[i + 8] << 8)) & MASK
    if rest >= 8:  b = (b + (data[i + 7] << 24)) & MASK
    if rest >= 7:  b = (b + (data[i + 6] << 16)) & MASK
    if rest >= 6:  b = (b + (data[i + 5] << 8)) & MASK
    if rest >= 5:  b = (b + data[i + 4]) & MASK
    if rest >= 4:  a = (a + (data[i + 3] << 24)) & MASK
    if rest >= 3:  a = (a + (data[i + 2] << 16)) & MASK
    if rest >= 2:  a = (a + (data[i + 1] << 8)) & MASK
    if rest >= 1:  a = (a + data[i]) & MASK
    return _mix(a, b, c)[2]


def hash_string(text: str, seed: int = SEED) -> int:
    """Hash a name. An empty string gives 0, matching the original's wrappers."""
    if not text:
        return 0
    return hash_bytes(text.encode("latin-1"), seed)

"""Recovering attribute names from their hashes.

Attribute names exist in the game only as 32-bit hashes: call sites push a
constant like 0x07A7A3E5 and nothing anywhere stores the string "transmission".
attributes.bin is no help either — its string table holds attribute *values*
(collection and effect names), not property names.

What does survive is incidental: some property names are left over as plain
strings elsewhere in the shipped files, mostly inside speed.exe. So the map is
rebuilt by hashing every plausible identifier found in the game files and
keeping the ones that land on a key actually used at a call site.

A match is evidence, not a guess. Roughly 2*10^5 candidates against 4*10^2 keys
in a 2^32 space put the expected number of accidental hits near 0.02, and the
names that come out are domain-coherent, which a collision would not be.

The shipped files are not the only vocabulary. Brawltendo/Most-Wanted-Vehicles-Decomp
is a matching decompilation of this same PC binary -- its addresses are ours,
its tree carries the EA file names, and its headers spell identifiers that were
never shipped as strings at all. Point NFSMW_VEHREF at a clone and those
identifiers join the pool. It is worth the line: `junkman_current` came out of
it, and the reference calls Attrib::StringHash32 on that very string in
PhysicsInfo.cpp -- the same call, in the same subsystem our seven call sites
sit in.
"""

from __future__ import annotations

import os
import re
from pathlib import Path

from .disasm import disassemble
from .hash import hash_string

DEFAULT_PATH = Path(__file__).resolve().parents[2] / "data" / "attrib_names.txt"

# Attrib entry points whose first stack argument is a property key. Taken from
# data/symbols.txt; keep the two lists in step when more of Attrib is restored.
KEY_CALLERS = {
    0x00453A20: "Attrib_HashIndex",
    0x00454030: "Attrib_FindEntry",
    0x00454190: "Attrib_GetValuePtrInCollection",
    0x00454810: "Attrib_GetValuePtr",
}

# How far back from a call to look for the pushed key.
_LOOKBACK = 48

# Data files worth scanning besides the executable, relative to the game root.
_EXTRA_FILES = (
    "GLOBAL/attributes.bin",
    "GLOBAL/FE_ATTRIB.bin",
    "GLOBAL/gameplay.bin",
    "GLOBAL/GlobalMemoryFile.bin",
    "GLOBAL/InGameMemoryFile.bin",
)

# A clone of Brawltendo/Most-Wanted-Vehicles-Decomp: a matching decompilation of
# this same binary. Its headers are a vocabulary the shipped files do not have.
_REF_ENV = "NFSMW_VEHREF"
_MAP_ENV = "NFSMW_REF"
_REF_SUFFIXES = (".h", ".hpp", ".cpp", ".c")

_PRINTABLE = re.compile(rb"[ -~]{2,80}")
_IDENT = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")
_WORD = re.compile(r"[A-Z]+(?![a-z])|[A-Z][a-z0-9]*|[a-z0-9]+")


def collect_keys(binary, con) -> dict[int, list[tuple[int, str]]]:
    """Constants pushed right before a call into Attrib, i.e. the property keys."""
    placeholders = ",".join(str(a) for a in KEY_CALLERS)
    rows = con.execute(
        f"SELECT src, dst FROM xref WHERE kind='call' AND dst IN ({placeholders})"
    ).fetchall()

    keys: dict[int, list[tuple[int, str]]] = {}
    for src, dst in rows:
        try:
            window = disassemble(binary, src - _LOOKBACK, src)
        except Exception:
            continue
        for ins in window:
            if ins.mnem != "push" or not ins.ops.startswith("0x"):
                continue
            value = int(ins.ops, 16)
            # Anything inside the image is an address being passed, not a key.
            if value <= 0xFFFF or binary.is_valid(value):
                continue
            keys.setdefault(value, []).append((src, KEY_CALLERS[dst]))
    return keys


def candidates(data: bytes) -> set[str]:
    """Every identifier a name could plausibly be, harvested from one file.

    Beyond whole strings this yields the identifiers inside them and the
    contiguous CamelCase joins, because names such as MilestoneName turn up
    embedded in longer text rather than standing alone.
    """
    out: set[str] = set()
    for match in _PRINTABLE.finditer(data):
        text = match.group().decode("latin-1")
        out.add(text)
        for ident in _IDENT.findall(text):
            out.add(ident)
            words = _WORD.findall(ident)
            out.update(words)
            for i in range(len(words)):
                for j in range(i + 2, len(words) + 1):
                    out.add("".join(words[i:j]))
    return out


def sources(exe: Path) -> list[Path]:
    """The executable plus whichever attribute files are present next to it."""
    root = Path(exe).parent
    found = [Path(exe)]
    found.extend(p for p in (root / name for name in _EXTRA_FILES) if p.exists())
    return found


def reference_pool() -> set[str]:
    """Identifiers out of the vehicle-physics reference tree, if one is at hand.

    STLport is skipped: it is a third-party library shipped inside that tree and
    its identifiers belong to no attribute of this game.
    """
    where = os.environ.get(_REF_ENV)
    if not where:
        return set()
    root = Path(where)
    if not root.is_dir():
        return set()
    out: set[str] = set()
    for path in root.rglob("*"):
        if path.suffix not in _REF_SUFFIXES or "STLport" in path.as_posix():
            continue
        out |= candidates(path.read_bytes())
    return out


def clone_pool() -> set[str]:
    """Identifiers out of the reference clone's own symbol dumps.

    `symbols/vlt.txt` in dbalatoni13/nfsmw lists 13 216 attribute keys as
    `0xHASH - Name`, and those hashes are Jenkins lookup2 seeded with
    0xABCDEF00 -- the very hash this module computes: 800 of 800 sampled pairs
    agree. So the names are not a guess carried over from another platform;
    each one proves itself by hashing back to the key the image holds.

    `symbols/hashes.txt` is read for its strings only. Its own hash column is
    some other function -- none of lookup2, CRC32 or FNV reproduces it -- and
    the values are not used at all; the 37 591 spellings are what matters,
    because the hash is recomputed here anyway.
    """
    where = os.environ.get(_MAP_ENV)
    if not where:
        return set()
    root = Path(where) / "symbols"
    if not root.is_dir():
        return set()
    out: set[str] = set()
    for path in sorted(root.glob("*.txt")):
        text = path.read_text(encoding="utf-8", errors="replace")
        # `0xHASH - Name` (vlt.txt) and `"Name" = 0xHASH` (hashes.txt); the
        # remaining dumps are read by the same two shapes or not at all.
        out |= set(re.findall(r'^\s*0x[0-9a-fA-F]+\s*-\s*(\S+)', text, re.M))
        out |= set(re.findall(r'"([^"\n]{2,96})"\s*=', text))
    return out


def resolve(keys, exe: Path) -> tuple[dict[int, str], dict[str, tuple[int, int]]]:
    """Map keys to names. Returns the map and a per-file (candidates, hits) tally."""
    wanted = set(keys)
    names: dict[int, str] = {}
    tally: dict[str, tuple[int, int]] = {}
    for path in sources(exe):
        found = 0
        pool = candidates(path.read_bytes())
        for text in pool:
            # Case is not recorded anywhere, so try the obvious spellings.
            for form in (text, text.lower(), text.upper()):
                digest = hash_string(form)
                if digest in wanted and digest not in names:
                    names[digest] = form
                    found += 1
        tally[path.name] = (len(pool), found)

    for label, pool in ((f"${_MAP_ENV}/symbols", clone_pool()),):
        if not pool:
            continue
        found = 0
        for text in pool:
            for form in (text, text.lower(), text.upper()):
                digest = hash_string(form)
                if digest in wanted and digest not in names:
                    names[digest] = form
                    found += 1
        tally[label] = (len(pool), found)

    pool = reference_pool()
    if pool:
        found = 0
        for text in pool:
            for form in (text, text.lower(), text.upper()):
                digest = hash_string(form)
                if digest in wanted and digest not in names:
                    names[digest] = form
                    found += 1
        tally[f"${_REF_ENV}"] = (len(pool), found)
    return names, tally


def load(path: str | Path = DEFAULT_PATH) -> dict[int, str]:
    path = Path(path)
    if not path.exists():
        return {}
    out: dict[int, str] = {}
    for line in path.read_text().splitlines():
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        digest, name = line.split(None, 1)
        out[int(digest, 16)] = name.strip()
    return out


def save(names: dict[int, str], total_keys: int,
         path: str | Path = DEFAULT_PATH) -> dict[int, str]:
    path = Path(path)
    # A rebuild run without NFSMW_VEHREF resolves fewer keys than one with it,
    # and the file is committed: overwriting it silently loses work nobody will
    # notice missing. Names are cheap to recover and expensive to miss, so the
    # ones already on disk are kept and the shortfall is reported.
    previous = load(path)
    dropped = {k: v for k, v in previous.items() if k not in names}
    if dropped:
        print(f"  сохранено из прежнего файла: {len(dropped)} имён, "
              f"которые этот прогон не воспроизвёл")
        for digest, name in sorted(dropped.items(), key=lambda kv: kv[1].lower()):
            print(f"    {digest:08X}  {name}")
        print(f"  (проверьте ${_REF_ENV}: без него чужой словарь не читается)")
        names = {**dropped, **names}
    header = [
        "# Attribute names recovered from their hashes.",
        "# Format: HASH  name        (hash = Jenkins lookup2, seed 0xABCDEF00)",
        "#",
        f"# {len(names)} of {total_keys} keys seen at Attrib call sites are named.",
        "# Regenerate with: python3 -m nfsre names",
        "",
    ]
    body = [f"{digest:08X}  {name}" for digest, name in sorted(names.items())]
    path.write_text("\n".join(header + body) + "\n")
    return names

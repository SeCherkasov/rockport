"""Bind code names to native ELF definitions and check data aliases."""
from __future__ import annotations

import subprocess
import sys
from pathlib import Path

from . import dataruns

def generate(archive: Path, data: Path, nm: str) -> str:
    symbols = subprocess.check_output([nm, "--format=posix", "--no-sort", str(archive)],
                                      text=True)
    pairs: dict[int, set[str]] = {}
    defined: set[str] = set()
    for line in symbols.splitlines():
        parts = line.split()
        if len(parts) < 2 or len(parts[1]) != 1:
            continue
        name, kind = parts[:2]
        if name.startswith("nfs_pair:"):
            address, body = name[len("nfs_pair:"):].split(":", 1)
            pairs.setdefault(int(address), set()).add(body)
        if kind.isupper() and kind != "U" and len(parts) >= 3:
            defined.add(name)

    lines = ["/* Generated native ELF aliases; no original executable is loaded. */"]
    for address, bodies in sorted(pairs.items()):
        targets = sorted(bodies & defined)
        if len(targets) > 1:
            raise ValueError(f"0x{address:08x}: multiple global replacement bodies: {targets}")
        if targets:
            lines.append(f'PROVIDE(nfs_code_{address} = "{targets[0]}");')

    lines += dataruns.layout_assertions(data)
    return "\n".join(lines) + "\n"


def main(argv: list[str]) -> int:
    if len(argv) != 5:
        print("usage: python3 -m nfsre.linuxnames LIB.a DATA_DIR OUT.ld NM",
              file=sys.stderr)
        return 2
    text = generate(Path(argv[1]), Path(argv[2]), argv[4])
    out = Path(argv[3])
    if not out.exists() or out.read_text() != text:
        out.write_text(text)
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))

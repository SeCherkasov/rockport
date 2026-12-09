"""data/symbols.txt — the single source of truth for names.

Line format:  0xADDRESS  SIZE  name        [# comment]
SIZE may be 0 — the size from the analysis is used then. Empty lines and
lines starting with '#' are ignored.

The file is sorted by address when written, so that git diffs stay readable
when several people work on it in parallel.

One address may appear once and only once. A second line for the same address
used to win silently, so a stale entry with a wrong SIZE could override a
correct one from the far side of a 700-line file and look like an analyzer
bug. Both loaders now refuse the file instead.
"""

from __future__ import annotations

from pathlib import Path

DEFAULT_PATH = Path(__file__).resolve().parents[2] / "data" / "symbols.txt"


def load(path: str | Path = DEFAULT_PATH) -> dict[int, str]:
    path = Path(path)
    if not path.exists():
        return {}
    out: dict[int, str] = {}
    for lineno, line in enumerate(path.read_text().splitlines(), 1):
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        parts = line.split()
        if len(parts) < 3:
            raise ValueError(f"{path}:{lineno}: ожидалось '0xADDR SIZE name', получено {line!r}")
        addr = int(parts[0], 16)
        if addr in out:
            raise ValueError(
                f"{path}:{lineno}: адрес 0x{addr:08x} уже объявлен выше "
                f"как {out[addr]}; вторая запись молча перекрыла бы первую"
            )
        out[addr] = parts[2]
    return out


def load_sized(path: str | Path = DEFAULT_PATH) -> dict[int, tuple[int, str]]:
    """Names together with the size recorded by hand.

    A size of zero means the one from the analysis is good enough. A non-zero
    size overrides it, which is how a boundary the analysis got wrong gets
    corrected without weakening the heuristics for everything else.
    """
    path = Path(path)
    if not path.exists():
        return {}
    out: dict[int, tuple[int, str]] = {}
    for lineno, line in enumerate(path.read_text().splitlines(), 1):
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        parts = line.split()
        if len(parts) < 3:
            raise ValueError(f"{path}:{lineno}: ожидалось '0xADDR SIZE name', получено {line!r}")
        try:
            addr, size = int(parts[0], 16), int(parts[1])
        except ValueError as exc:
            raise ValueError(
                f"{path}:{lineno}: не разобрать '{parts[0]} {parts[1]}' — адрес "
                f"шестнадцатеричный, размер десятичный, 0 означает «взять из "
                f"анализа»"
            ) from exc
        if addr in out:
            raise ValueError(
                f"{path}:{lineno}: адрес 0x{addr:08x} уже объявлен выше "
                f"как {out[addr][1]}; вторая запись молча перекрыла бы первую"
            )
        out[addr] = (size, parts[2])
    return out


def save(symbols: dict[int, tuple[int, str]], path: str | Path = DEFAULT_PATH) -> None:
    path = Path(path)
    lines = ["# Symbol map for NFS: Most Wanted (retail PC 1.3, sha256 80774c2e...)",
             "# Format: 0xADDRESS  SIZE  name",
             ""]
    for addr in sorted(symbols):
        size, name = symbols[addr]
        lines.append(f"0x{addr:08x}  {size:<6} {name}")
    path.write_text("\n".join(lines) + "\n")

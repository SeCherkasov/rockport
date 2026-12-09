"""Отпечаток объектника: доказать, что правка исходника не тронула код.

Пункты 2--5 (вызов по имени вместо CodeAt, классы вместо At<>, именованные
данные) переписывают исходник, не меняя того, что исполняется. Доказательство
-- не чтение, а сборка: файл компилируется теми же ключами, что в
build/exe, во временный объектник, и каждая его функция сравнивается с той
же функцией эталона build/objbase (снят с дерева до правок).

Нормализация: NOP выравнивания выброшены; адрес внутри секции -- номер
метки; символ релокации сведён к каноническому имени: всякое имя тела,
у которого в exe есть псевдоним nfs_code_N, -- `code:N`, всякое имя с
псевдонимом nfs_data_N -- `data:N`. Так `CodeAt<Fn>(0x…)(…)` и вызов того же
тела по имени дают одну строку, а смена цели, константы, порядка или
ширины -- разную.

    nfsre objprint src/game/a.cpp src/game/b.cpp ...
"""

from __future__ import annotations

import hashlib
import os
import re
import shlex
import subprocess
import tempfile
from functools import lru_cache
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
BUILD = ROOT / "build" / "exe"
BASE = ROOT / "build" / "objbase"
EXE = BUILD / "rockport.exe"
OBJDUMP = "i686-w64-mingw32-objdump"
NM = "i686-w64-mingw32-nm"

_PAD = re.compile(r"^(nop\w*|xchg %ax,%ax|mov %esi,%esi|mov %edi,%edi|"
                  r"lea (%cs:)?(0x0)?\(%e[sd]i(,%eiz,1)?\),%e[sd]i|"
                  r"(data16 )*cs nopw.*)$")
_HEAD = re.compile(r"^([0-9a-f]+) <(.+)>:$")
_INSN = re.compile(r"^\s*([0-9a-f]+):\t([^\t]*)(?:\t([0-9a-f]+): (\S+)\t(\S+))?")
_ALIAS = re.compile(r"^_?nfs_(code|data)_(\d+)$")


@lru_cache(maxsize=1)
def canonical() -> dict[str, str]:
    """Имя символа exe -> `code:N`/`data:N`, если у его адреса есть такой псевдоним."""
    out = subprocess.run([NM, str(EXE)], capture_output=True, text=True,
                         check=True).stdout
    by_addr: dict[str, list[str]] = {}
    tag: dict[str, str] = {}
    for line in out.splitlines():
        parts = line.split(None, 2)
        if len(parts) != 3:
            continue
        va, _, name = parts
        by_addr.setdefault(va, []).append(name)
        m = _ALIAS.match(name)
        if m:
            tag.setdefault(va, f"{m.group(1)}:{m.group(2)}")
    names = {}
    for va, t in tag.items():
        for n in by_addr[va]:
            names[n] = t
    return names


def fingerprint(obj: Path) -> dict[str, str]:
    names = canonical()
    text = subprocess.run([OBJDUMP, "-dr", "-w", "--no-show-raw-insn",
                           str(obj)], capture_output=True, text=True,
                          check=True).stdout
    bodies: dict[str, list[str]] = {}
    cur = None
    for line in text.splitlines():
        h = _HEAD.match(line)
        if h:
            cur = names.get(h.group(2), h.group(2))
            bodies[cur] = []
            continue
        if cur is None:
            continue
        m = _INSN.match(line)
        if not m:
            continue
        insn = re.sub(r"\s*<[^>]*>", "", m.group(2)).strip()
        insn = re.sub(r"\s+", " ", insn)
        if not insn or _PAD.match(insn):
            continue
        if m.group(4):
            sym = names.get(m.group(5), m.group(5))
            insn += f" @{m.group(4)}:{sym}"
        bodies[cur].append(insn)
    out = {}
    for name, lines in bodies.items():
        # Адрес перехода внутри секции -> номер метки в порядке появления.
        labels: dict[str, str] = {}
        norm = []
        for insn in lines:
            j = re.match(r"^(j\w+|call|loop\w*) (0x[0-9a-f]+|[0-9a-f]+)( @.*)?$", insn)
            if j and not j.group(3):
                t = labels.setdefault(j.group(2), f"L{len(labels)}")
                insn = f"{j.group(1)} {t}"
            norm.append(insn)
        out[name] = hashlib.sha1("\n".join(norm).encode()).hexdigest()[:16]
    return out


def compile_command(source: Path) -> list[str]:
    rel = source.resolve().relative_to(ROOT)
    target = f"CMakeFiles/nfsmw_decomp.dir/{rel}.obj"
    out = subprocess.run(["ninja", "-C", str(BUILD), "-t", "commands", target],
                         capture_output=True, text=True, check=True).stdout
    return shlex.split(out.strip().splitlines()[-1])


def check(sources: list[Path], quiet: bool = False) -> int:
    """`путь` -- файл дерева; `копия=путь` -- копия, собранная как тот файл."""
    bad = 0
    with tempfile.TemporaryDirectory() as tmp:
        for arg in sources:
            text = str(arg)
            edited, _, source = text.partition("=") if "=" in text else ("", "", text)
            source = Path(source)
            rel = source.resolve().relative_to(ROOT)
            base = BASE / f"{rel}.obj"
            cmd = compile_command(source)
            if edited:
                cmd = [str(Path(edited).resolve()) if a == str(source.resolve())
                       else a for a in cmd]
            # NFSRE_OVERLAY: копия src/, где идёт работа; компилируется она,
            # эталон -- тот же build/objbase.
            overlay = os.environ.get("NFSRE_OVERLAY")
            if overlay:
                cmd = [a.replace(str(ROOT / "src"), str(Path(overlay).resolve()))
                       for a in cmd]
            obj = Path(tmp) / "x.obj"
            args = []
            skip = False
            for a in cmd:
                if skip:
                    skip = False
                    continue
                if a in ("-MD",):
                    continue
                if a in ("-MT", "-MF", "-o"):
                    skip = True
                    continue
                args.append(a)
            args += ["-o", str(obj)]
            r = subprocess.run(args, cwd=BUILD, capture_output=True, text=True)
            if r.returncode != 0:
                print(f"НЕ СОБРАН {rel}\n{r.stderr[-3000:]}")
                bad += 1
                continue
            if not base.exists():
                print(f"нет эталона {rel} (новый файл?)")
                bad += 1
                continue
            old, new = fingerprint(base), fingerprint(obj)
            diff = sorted(n for n in set(old) | set(new) if old.get(n) != new.get(n))
            if diff:
                bad += 1
                print(f"ИЗМЕНЁН {rel}: {len(diff)} функций")
                for n in diff:
                    kind = ("ушла" if n not in new else
                            "пришла" if n not in old else "другая")
                    print(f"    {kind}\t{n}")
            elif not quiet:
                print(f"тот же  {rel} ({len(new)} функций)")
    print(f"файлов: {len(sources)}, с изменённым кодом или несобранных: {bad}")
    return 1 if bad else 0

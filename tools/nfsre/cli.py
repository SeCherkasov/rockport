"""The nfsre command line.

    python3 -m nfsre build            rebuild the database from speed.exe
    python3 -m nfsre stat             summary and decompilation progress
    python3 -m nfsre func 0x4c4040    function disassembly + all xrefs
    python3 -m nfsre next             what to pick up next
    python3 -m nfsre strings gameplay find strings and whoever uses them
    python3 -m nfsre names            attribute names recovered from hashes
    python3 -m nfsre vtables          virtual function tables
    python3 -m nfsre abi              calling conventions: ours vs the original
    python3 -m nfsre consts           game addresses we name but the original does not
    python3 -m nfsre regs             caller-saved registers we clobber and the original does not
    python3 -m nfsre livein           registers the original reads before writing, and who supplies them
    python3 -m nfsre refnames         EA names carried over from the GameCube decompilation
"""

from __future__ import annotations

import bisect
import collections
import argparse
import os
import re
import subprocess
import sys
from pathlib import Path

from collections import Counter

from . import abi as abimod
from . import bounds as boundsmod
from . import consts as constsmod
from . import alias as aliasmod
from . import twins as twinsmod
from . import shapes as shapesmod
from . import regs as regsmod
from . import livein as liveinmod
from . import retval as retvalmod
from . import arity as aritymod
from . import convs as convsmod
from . import guards as guardsmod
from . import derefs as derefsmod
from . import answers as answersmod
from . import replies as repliesmod
from . import width as widthmod
from . import calls as callsmod
from . import slots as slotsmod
from . import cppsrc
from . import refnames as refnamesmod
from . import refmap as refmapmod
from . import deadcode
from . import deaddata
from . import db as dbmod
from . import eh as ehmod
from . import datamap as datamod
from . import globalmap as globmod
from . import hashes as hashmod
from . import vehref as vehrefmod
from . import names as namemod
from . import symbols as symmod
from .analyze import analyze
from .binary import Binary
from .cppsrc import strip_comments
from .disasm import disassemble, stream_text

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_DB = ROOT / "build" / "speed.sqlite"


def _exe_path(args) -> Path:
    p = Path(args.exe or os.environ.get("NFSMW_EXE") or "")
    if not p.is_file():
        sys.exit(
            "Укажи путь через --exe или переменную NFSMW_EXE.\n"
            "Оригинальный бинарник в репозиторий не входит — используй свою копию игры."
        )
    return p


def _db(args):
    p = Path(args.db or DEFAULT_DB)
    if not p.exists():
        sys.exit(f"Нет базы {p}. Сначала: python3 -m nfsre build")
    return dbmod.connect(p)


# A function counts as done once there is an NFS_BIND_CODE for it in src/.
# There is deliberately no separate list: any separate list sooner or later
# drifts out of sync with the code.
_REPLACE = re.compile(r"NFS_BIND_CODE\(\s*(0[xX][0-9a-fA-F]+)")

# Тела короче пяти байт (`NFS_BIND_ENTRY`, core/hook.h): модуль их не ставит,
# свой exe зовёт их по имени адреса. В `replaced_addresses` не входят --
# `abi`, `regs` и прочие ищут у каждой подмены регистрацию в модуле.
_SHORT = re.compile(r"NFS_BIND_ENTRY\(\s*(0[xX][0-9a-fA-F]+)")

# Входы посреди наших голых копий (`NFS_ASM_ENTRY`, core/original.h):
# обработчики x87 CRT, фильтры и обработчики SEH, которые называют таблицы
# оригинала. Адрес десятичный -- препроцессор клеит его в имя.
_ENTRY = re.compile(r"NFS_ASM_ENTRY\(\s*([0-9]+)\s*\)")

# The same, with the name of our function alongside it, for the ABI check.
# The name class has to admit everything a template argument can be, `-` for a
# negative one included: `StepBy<-32>` fell outside it, and eight replacements
# were invisible to `abi` and `regs` while `stat` counted them. Which is why
# replaced_pairs() below compares its own count against _REPLACE and refuses to
# return a short list rather than quietly checking less than it says.
# Имя нашей функции. В классе символов есть `&` и `*`: шаблонным аргументом
# бывает УКАЗАТЕЛЬ НА ФУНКЦИЮ — так форма зовёт цель, которую мы уже подменили,
# по имени, а не через `OriginalAt` по адресу (иначе вызов вернулся бы к нам,
# см. секцию ORIGINALAT в `make abi`). Без `&` такая подмена не разбиралась бы
# вовсе, а значит была бы невидима abi, regs, livein и retval разом.
# Имя может стоять в скобках: список шаблонных аргументов с запятой макрос
# иначе разберёт как два своих аргумента, и `NFS_BIND_CODE(адрес,
# (Имя<a, b>))` — единственная форма, которой это лечится. Скобки внешние,
# на манглированный символ они не влияют.
_REPLACE_PAIR = re.compile(
    r"NFS_BIND_CODE\(\s*(0[xX][0-9a-fA-F]+)\s*,\s*\(?\s*"
    r"([A-Za-z_][\w:<>,&*\s-]*?)\s*\)?\s*\)\s*;")


# Calls into code we have not restored yet. An address that appears here AND
# in NFS_BIND_CODE is a trap: OriginalAt is a plain cast, so the call lands on
# our own replacement instead of the original.
# Разбирается текст целиком, а не строка за строкой: длинная сигнатура уносит
# адрес на следующую строку, и построчный поиск четырёх таких вызовов не видел
# вовсе — один из них звал наш же 0x0040e870 вместо оригинала.
# Обе записи, потому что все остальные проверки должны видеть их одинаково:
# для `livein` это вызов наружу с объявленным соглашением независимо от того,
# чьё тело лежит по адресу, а `twins` не подменяет цель ни того, ни другого.
# Различает их только `_check_original_at` ниже, и различает в обе стороны.
# Суффикс целого литерала входит в разбор: `0x005f81d0u` без него не сходился
# с закрывающей скобкой и вызов не находился вовсе. См. тот же разбор у
# `_ORIGINAL_AT` в `nfsre/livein.py`.
_ORIGINAL_AT = re.compile(
    r"(OriginalAt|CodeAt)\s*<[^<>]*(?:<[^<>]*>[^<>]*)*>"
    r"\s*\(\s*(0[xX][0-9a-fA-F]+)[uUlL]*\s*\)",
    re.S)

# Тот же вызов, но адрес назван именем. Это не редкость и не стиль одного
# файла: 239 мест на 6 сентября 2026, и девять из них звали `OriginalAt` по
# адресу, который мы сами подменили, -- то есть уходили не в оригинал, а
# обратно к нам. Проверка их не видела вовсе, ровно как не видела вызовов с
# суффиксом литерала до 3 сентября. Раскрывается только константа, объявленная
# в том же файле: этого хватает, потому что именно так они и пишутся --
# `constexpr unsigned kMeasure = 0x005e5330u;` рядом с местом вызова.
_ORIGINAL_AT_NAMED = re.compile(
    r"(OriginalAt|CodeAt)\s*<[^<>]*(?:<[^<>]*>[^<>]*)*>"
    r"\s*\(\s*([A-Za-z_]\w*)\s*\)",
    re.S)

# Раскрытие имени в адрес живёт в `nfsre/cppsrc.py` и общее для всех четырёх
# проверок границы. Родов у имени два: константа файла (`constexpr unsigned
# kMeasure = 0x005e5330u;`) и нетиповой параметр шаблона, чьи значения даёт
# `NFS_BIND_CODE(0x…, Tpl<0x…>)`. Второй род тут был слеп до 7 сентября 2026, и
# в слепой зоне лежало 122 вызова `OriginalAt` по подменённому адресу.


def original_at_addresses() -> list[tuple[int, Path, int, str]]:
    """(адрес, файл, строка, запись) для каждого вызова по адресу.

    Запись — `OriginalAt` или `CodeAt`; см. `src/core/original.h`.
    """
    src = ROOT / "src"
    out: list[tuple[int, Path, int, str]] = []
    if not src.is_dir():
        return out
    paths = sorted(list(src.rglob("*.cpp")) + list(src.rglob("*.h")))
    stripped = {path: strip_comments(path.read_text()) for path in paths}
    instantiations = cppsrc.template_instantiations(stripped.values())
    bodies = cppsrc.replaced_bodies(src)
    for path in paths:
        # Комментарий этого проекта полон тех же конструкций, что и код:
        # в нём разбирается, почему подмена стои́т здесь. Читать его как код
        # значит проверять вызовы, которых нет.
        text = stripped[path]
        for m in _ORIGINAL_AT.finditer(text):
            number = text.count("\n", 0, m.start()) + 1
            out.append((int(m.group(2), 16), path, number, m.group(1)))

        # Адрес, названный именем. Имя, которого разрешить не удалось, -- это
        # переменная времени выполнения (`self`, `record`, `node`), и адреса
        # у неё нет ни статически, ни по существу; такие места пропускаются
        # молча, а не считаются долгом. Параметр шаблона раскрывается во ВСЕ
        # значения, какие даёт ему `NFS_BIND_CODE`: инстанцирований у одного
        # тела бывает десяток, и вызов исполняется в каждом.
        resolve = cppsrc.name_resolver(text, instantiations)
        for m in _ORIGINAL_AT_NAMED.finditer(text):
            number = text.count("\n", 0, m.start()) + 1
            for address in resolve(m.group(2), m.start()):
                out.append((address, path, number, m.group(1)))

        # Вызов по имени, `Named<Fn>(&Тело)`: тот же вызов, что `CodeAt` по
        # адресу тела в `NFS_BIND_CODE` (`cppsrc.NAMED_CALL`). Запись у него
        # своя, `Named`: `_check_original_at` считает его отдельно от
        # `CodeAt`, а `twins` и SEH получают адрес, как прежде получали его
        # от `CodeAt`, которым это место было написано до пункта 2.
        named = cppsrc.named_resolver(text, bodies)
        for m in cppsrc.NAMED_CALL.finditer(text):
            number = text.count("\n", 0, m.start()) + 1
            for address in named(m.group(2), m.start()):
                out.append((address, path, number, "Named"))
    return out


def replaced_pairs() -> list[tuple[int, str, Path]]:
    """(адрес оригинала, имя нашей функции, файл) для каждой подмены."""
    src = ROOT / "src"
    out: list[tuple[int, str, Path]] = []
    if not src.is_dir():
        return out
    lost: list[tuple[int, Path]] = []
    for path in sorted(src.rglob("*.cpp")):
        text = strip_comments(path.read_text())
        named = set()
        for va, name in _REPLACE_PAIR.findall(text):
            # Схлопнуть пробелы, а не только обрезать по краям: перенос
            # внутри списка шаблонных аргументов оставляет в имени перевод
            # строки, и всё, что режет его по `<.*`, отрежет не там.
            out.append((int(va, 16), " ".join(name.split()), path))
            named.add(int(va, 16))
        for va in _REPLACE.findall(text):
            if int(va, 16) not in named:
                lost.append((int(va, 16), path))
    if lost:
        lines = "\n".join(f"  0x{va:08x}  {path}" for va, path in sorted(lost))
        raise ValueError(
            "У этих подмен не разобрано имя нашей функции, а значит проверки "
            f"abi и regs их не видят:\n{lines}\n"
            "Расширить _REPLACE_PAIR в tools/nfsre/cli.py, а не молчать."
        )
    return out


def twin_homes() -> dict[int, int]:
    """Адрес каждого близнеца -> наименьший адрес его имени подмены.

    У подменённого тела бывает несколько адресов оригинала: копии-близнецы
    MSVC подменяет одна наша функция. Наш прямой вызов (пункт 2, Named)
    несёт адрес этого единственного тела, а оригинал в том же месте зовёт
    любую из своих копий -- поэтому обе стороны сессии сверяются по
    наименьшему адресу имени. Заведено 1 октября 2026: без сведения
    polarity, consts и calls считали близнецов находками.
    """
    by_name: dict[str, list[int]] = {}
    for va, name, _ in replaced_pairs():
        by_name.setdefault(name, []).append(va)
    return {va: min(vas) for vas in by_name.values() for va in vas}


def replaced_addresses() -> set[int]:
    src = ROOT / "src"
    if not src.is_dir():
        return set()
    out: set[int] = set()
    for path in src.rglob("*.cpp"):
        # Комментарии гасить обязательно. Комментарий в этом проекте длиннее
        # кода и полон тех же конструкций: `world/recordrebuild.cpp` держал
        # закомментированный `NFS_BIND_CODE` с объяснением, почему подмена ещё
        # не включена, — и этот адрес числился подменённым. Отсюда ложная
        # жалоба `make abi` «OriginalAt указывает на подменённый адрес» и
        # выпадение адреса из очереди `make next` как уже сделанного.
        # `replaced_pairs` рядом гасит их с самого начала; здесь не гасила.
        # This scan only reads literal registration keys. Do not unwrap
        # unrelated data accesses through srcview's Path.read_text hook.
        with path.open() as source:
            out.update(int(m, 16)
                       for m in _REPLACE.findall(strip_comments(source.read())))
    return out


def short_addresses() -> set[int]:
    """Адреса `NFS_BIND_ENTRY` в src/, комментарии погашены, как у подмен."""
    out: set[int] = set()
    for path in (ROOT / "src").rglob("*.cpp"):
        out.update(int(m, 16)
                   for m in _SHORT.findall(strip_comments(path.read_text())))
    return out


def entry_addresses() -> dict[int, list[str]]:
    """Адреса `NFS_ASM_ENTRY` в src/ -> файлы, где они стоят."""
    out: dict[int, list[str]] = {}
    for path in (ROOT / "src").rglob("*.cpp"):
        for m in _ENTRY.findall(strip_comments(path.read_text())):
            out.setdefault(int(m), []).append(str(path.relative_to(ROOT)))
    return out


def _plural(n: int, one: str, few: str, many: str) -> str:
    if 11 <= n % 100 <= 14:
        return many
    last = n % 10
    if last == 1:
        return one
    if 2 <= last <= 4:
        return few
    return many


def _name(con, va: int) -> str:
    """Имя тела для печати; у безымянного — подсказка из чужой карты.

    Наше имя из `data/symbols.txt` идёт как есть. У тела без имени печатается
    `sub_XXXXXXXX (ref Имя)`: подсказка сошлась по границам и операнду `ret`,
    но тела за неё никто не читал, поэтому она помечена и никогда не выглядит
    проверенным именем. `sub_XXXXXXXX` честнее выдуманного — а помеченная
    подсказка честнее молчания.
    """
    row = con.execute("SELECT name FROM func WHERE va=?", (va,)).fetchone()
    if row and row["name"]:
        return row["name"]
    guess = refmapmod.hint(va)
    if guess:
        return f"sub_{va:08x} (ref {guess})"
    return f"sub_{va:08x}"


# --- commands -------------------------------------------------------------

def cmd_build(args):
    binary = Binary(_exe_path(args))
    print(f"Бинарник : {binary.path.name}  ({binary.build})")
    print(f"sha256   : {binary.sha256}")
    print("Анализ...", flush=True)

    def progress(n):
        print(f"  {n:>9,} инструкций", flush=True)

    sized = symmod.load_sized()
    result = analyze(binary, manual=set(sized),
                     sizes={va: size for va, (size, _) in sized.items()},
                     progress=progress)
    names = {va: name for va, (_, name) in sized.items()}
    sizes = {va: size for va, (size, _) in sized.items() if size}
    out = dbmod.build(binary, result, args.db or DEFAULT_DB, names=names, sizes=sizes)

    print()
    print(f"Функций       : {len(result.functions):,}")
    print(f"xref'ов       : {len(result.xrefs):,}")
    print(f"Строк         : {len(result.strings):,}")
    print(f"vtable'ов     : {len(result.vtables):,}")
    print(f"Именованных   : {len(names):,}")
    print(f"База          : {out}  ({out.stat().st_size / 1e6:.1f} МБ)")


def _seh_records(con, binary, done):
    """Куски SEH-кадров с видом и живостью (eh.seh_records)."""
    called = {va for va, *_ in original_at_addresses()}
    return ehmod.seh_records(con, ehmod.seh_scan(binary, con), done, called)


def cmd_stat(args):
    con = _db(args)
    # `jump-table` is data that sits in .text: the switch tables MSVC lays
    # down next to the function that reads them. Counting them as code
    # inflated the denominator by their whole size and, worse, let them into
    # the work queue as free leaves. `text-data` is the same for the
    # DirectInput format tables dinput8.lib links into .text (analyze.py).
    # `sub_XXXXXXXX` is not a name -- it is what a body is called while nobody
    # knows what it is. Such a line goes into data/symbols.txt for its *size*:
    # a boundary the analysis got wrong, corrected by hand. There are hundreds
    # of them and counting them as named said we had read three times more of
    # EA's names than we had.
    row = con.execute("""
        SELECT COUNT(*) n, SUM(size) bytes, SUM(insns) insns,
               SUM(name IS NOT NULL AND name NOT LIKE 'sub|_%' ESCAPE '|') named
        FROM func WHERE seed NOT IN ('jump-table', 'text-data')
    """).fetchone()
    total = row["bytes"] or 1

    shorts = short_addresses()
    done = replaced_addresses() | shorts
    done_bytes = 0
    unknown = []
    tables = []
    for va in done:
        r = con.execute("SELECT size, seed FROM func WHERE va=?", (va,)).fetchone()
        if r is None:
            unknown.append(va)
        else:
            done_bytes += r["size"]
            if r["seed"] in ("jump-table", "text-data"):
                tables.append(va)

    print("=== speed.exe ===")
    for k, v in con.execute("SELECT key, value FROM meta"):
        print(f"  {k:<12} {v}")
    print()
    print(f"Функций          {row['n']:,}")
    print(f"Кода             {total:,} байт, {row['insns']:,} инструкций")
    print(f"Именовано        {row['named']:,}  ({100 * row['named'] / row['n']:.2f}%)")
    word = _plural(len(done), "функция", "функции", "функций")
    print(f"Заменено         {len(done):,} {word}, {done_bytes:,} байт "
          f"({100 * done_bytes / total:.3f}% кода)")
    print(f"  из них короче перехода (NFS_BIND_ENTRY) {len(shorts):,}")
    # The C++ EH scaffolding of a replaced parent never runs: our E9 stands
    # where its prologue would have built the frame the FuncInfo belongs to.
    # It has no source form to write, so the share of the rest is shown
    # beside the plain one rather than instead of it (eh.py).
    # The same holds for the pieces of a CRT SEH frame that read the
    # parent's ebp: the filter, the __except block and the rest of the
    # parent after its __finally block (eh.seh_scan).
    if args.exe or os.environ.get("NFSMW_EXE"):
        binary = Binary(_exe_path(args))
        state = ehmod.classify(ehmod.scan(binary, con), done)
        dead = {va: size
                for va, (size, kind) in ehmod.records(con, state).items()
                if kind.endswith("-dead")}
        seh = {va: size
               for va, (size, kind) in _seh_records(con, binary, done).items()
               if kind.endswith("-dead")}
        dead_bytes = sum(dead.values())
        dead_done = sum(size for va, size in dead.items() if va in done)
        seh_bytes = sum(seh.values())
        seh_done = sum(size for va, size in seh.items() if va in done)
        share = (100 * (done_bytes - dead_done - seh_done)
                 / (total - dead_bytes - seh_bytes))
        print(f"Обвязка EH       {len(dead):,} тел, {dead_bytes:,} байт "
              f"мертвы: родитель подменён (подменено из них "
              f"{dead_done:,} байт)")
        print(f"Куски SEH        {len(seh):,} тел, {seh_bytes:,} байт "
              f"мертвы: читают кадр подменённого родителя")
        print(f"Без обвязки      {share:.3f}% кода")
        # Остаток, до байта. Вход посреди нашей голой копии (NFS_ASM_ENTRY)
        # — наше тело, если с него начинается запись базы. Прочее доказано
        # мёртвым: в самом оригинале (deadcode.dead_bodies, `make dead`) или
        # сиротой подмен (deadcode.orphaned). Что не вошло никуда —
        # перечислено поимённо: это работа, а не погрешность.
        funcs = {r["va"]: r["size"] for r in con.execute(
            "SELECT va, size FROM func "
            "WHERE seed NOT IN ('jump-table', 'text-data')")}
        entries = {va for va in entry_addresses() if va in funcs} - done
        ours = done | entries
        gone = ours | set(dead) | set(seh)
        orig_dead = deadcode.dead_bodies(con, _exe_path(args)) - gone
        gone |= orig_dead
        orphans = funcs.keys() & deadcode.orphaned(con, binary, gone,
                                    deaddata.removed()) - gone
        rest = sorted(va for va in funcs
                      if va not in gone and va not in orphans)

        def total_of(vas):
            return sum(funcs.get(va, 0) for va in vas)
        print(f"Входы голых тел  {len(entries):,} тел, {total_of(entries):,} "
              f"байт (NFS_ASM_ENTRY)")
        print(f"Мертвы сами      {len(orig_dead):,} тел, "
              f"{total_of(orig_dead):,} байт: ссылок нет и в оригинале")
        print(f"Сироты подмен    {len(orphans):,} тел, "
              f"{total_of(orphans):,} байт: ссылаются только подменённые "
              f"и мёртвые")
        closed = total_of(set(funcs) - set(rest))
        print(f"Не закрыто       {len(rest):,} тел, {total_of(rest):,} байт")
        print(f"Закрыто          {100 * closed / total:.3f}% кода "
              f"({closed:,} из {total:,} байт)")
        for va in rest:
            print(f"  0x{va:08x} {funcs[va]:6} байт")
    for va in unknown:
        print(f"  ВНИМАНИЕ: 0x{va:08x} заменяется в src/, но такой функции нет в базе")
    for va in tables:
        print(f"  ВНИМАНИЕ: 0x{va:08x} — данные в .text, а не функция; "
              f"переход встанет в живую таблицу")
    print()
    print("Затравки:")
    for r in con.execute("SELECT seed, COUNT(*) n FROM func GROUP BY seed ORDER BY n DESC"):
        print(f"  {r['seed']:<16} {r['n']:>7,}")


def cmd_data(args):
    """Фаза 4: из чего состоят данные образа, кто к ним обращается и чьи они."""
    con = _db(args)
    binary = Binary(_exe_path(args))
    lay = datamod.Layout(con)
    done = replaced_addresses()
    scaffold = ehmod.scan(binary, con)
    recs = ehmod.records(con, ehmod.classify(scaffold, done))
    dead = {va for va, (_, k) in recs.items() if k.endswith("-dead")}
    live_eh = {va for va, (_, k) in recs.items() if k.endswith("-live")}
    tables = datamod.eh_tables(binary, scaffold, done)

    print("Байты секций по видам:")
    for name, tally in datamod.byte_map(con, binary, lay, tables).items():
        lo, hi = getattr(lay, name)
        print(f"  .{name:<5} {hi - lo:>9,}: " + ", ".join(
            f"{k} {v:,}" for k, v in tally.most_common()))
    lo, hi = lay.bss
    print(f"  bss    {hi - lo:>9,}: в файле не лежит, заполняется нулями")
    print(f"  FuncInfo и карты обвязки: {len(tables):,} байт, из них мёртвых "
          f"{sum(tables.values()):,}")

    refs, loose = datamod.accessors(con, lay)
    addrs = set(refs) | set(loose)
    by = collections.Counter()
    for a in addrs:
        by[(lay.section(a), datamod.access_class(
            refs.get(a, set()), loose.get(a, 0), done, dead, live_eh))] += 1
    print()
    print(f"Адресов данных, которые называет код оригинала: {len(addrs):,}")
    order = ["только наше", "живая обвязка", "наше и чужое", "только чужое",
             "ссылка вне тел"]
    for sec in ("rdata", "data", "bss"):
        row = {c: n for (s, c), n in by.items() if s == sec}
        print(f"  {sec:<5} {sum(row.values()):>7,}: " + ", ".join(
            f"{c} {row[c]:,}" for c in order if row.get(c)))

    own = datamod.owners(ROOT, lay)
    klass = collections.Counter(datamod.owner_class(s) for s in own.values())
    print()
    print(f"Адресов данных в наших исходниках: {len(own):,}; из них названы "
          f"и кодом оригинала {len(set(own) & addrs):,}")
    for c in ("одна подсистема", "несколько подсистем", "только хабы",
              "только dead", "только unknown"):
        print(f"  {c:<20} {klass[c]:>7,}")

    if args.foreign:
        print()
        print("Адреса, которые называет живой чужой код:")
        for a in sorted(addrs):
            fs = refs.get(a, set()) - done - dead - live_eh
            if fs or loose.get(a):
                who = " ".join(f"0x{f:08x}" for f in sorted(fs))
                extra = f" вне тел {loose[a]}" if loose.get(a) else ""
                print(f"  0x{a:08x} {lay.section(a):<5} {who}{extra}")
    return 0


def _validate_globals_debt_rows(debt_rows, debt):
    if collections.Counter(row[3] for row in debt_rows) != debt:
        raise RuntimeError("реестр долга не совпал со сводными счётчиками")
    if len({row[:3] for row in debt_rows}) != len(debt_rows):
        raise RuntimeError("одна пара адрес-вызванная-затравка записана дважды")


def cmd_globals(args):
    """Фаза 4, шаг 1: границы и типы глобальных объектов."""
    con = _db(args)
    binary = Binary(_exe_path(args))
    lay = datamod.Layout(con)
    asi = Path(args.asi or DEFAULT_ASI)
    off = set(filter(None, (args.without or "").split(",")))
    if off - {"reach", "tail", "loops"}:
        raise SystemExit("--without: reach, tail, loops")
    orig = globmod.original(binary, con, lay, tail="tail" not in off,
                            loops="loops" not in off)
    ours = globmod.module(boundsmod.module_bodies_intel(asi), lay)

    reps = {t: globmod.compare_widths(orig, ours, t)
            for t in ("direct", "indexed")}
    print("Ширина наших записей в данные игры против оригинала:")
    for table, what in (("direct", "поле ds:A"), ("indexed", "элемент от базы A")):
        rep = reps[table]
        print(f"  {what}: записей (адрес, ширина) {rep.writes:,}, сверено "
              f"{rep.checked:,}, у оригинала такой формы нет {rep.unseen:,}, "
              f"склейка записей оригинала {rep.merged}; "
              f"расхождений {len(rep.findings)}")
        for a, w, known, where in rep.findings:
            print(f"    0x{a:08x} мы пишем {w}, оригинал знает {known}: "
                  + ", ".join(where[:3]))
    for table in ("direct", "indexed"):
        rep = reps[table]
        print(f"  чтений другой ширины, {table} (не находка, решает маска "
              f"оригинала): {len(rep.reads)}")
        for a, w, known, where in rep.reads:
            print(f"    0x{a:08x} мы читаем {w}, оригинал {known}: "
                  + ", ".join(where[:2]))

    done = replaced_addresses()
    tables = datamod.eh_tables(binary, ehmod.scan(binary, con), done)
    debt_rows: list[tuple[int, int, str, str]] | None = [] if args.ledger else None
    far, debt = globmod.extents(binary, con, orig, lay,
                                reach="reach" not in off,
                                debt_rows=debt_rows)
    objs = globmod.build(con, lay, orig, far, tables)
    print()
    if off:
        print("Свидетели выключены (контраст): " + ", ".join(sorted(off)))
    print(f"Объектов в карте: {len(objs):,}; протяжённость по вызванной "
          f"доказана у {len(far):,} адресов, предел цикла -- у "
          f"{len(orig.loops):,}")
    print("  долг протяжённости (.data и bss, пар адрес-вызванная): "
          + ", ".join(f"{k} {v:,}" for k, v in debt.most_common()))
    if debt_rows is not None:
        _validate_globals_debt_rows(debt_rows, debt)
        with open(args.ledger, "w") as f:
            f.write("address\tcallee\tseed\treason\n")
            for a, callee, seed, reason in sorted(debt_rows):
                f.write(f"0x{a:08X}\t0x{callee:08X}\t{seed}\t{reason}\n")
        print(f"  адресный реестр: {args.ledger} ({len(debt_rows):,} пар)")
    tally = collections.Counter()
    size = collections.Counter()
    for o in objs:
        k = (lay.section(o.addr), globmod.shape(o))
        tally[k] += 1
        size[k] += o.end - o.addr
    for sec in ("rdata", "data", "bss"):
        lo, hi = getattr(lay, sec)
        covered = sum(v for (s, _), v in size.items() if s == sec)
        print(f"  {sec:<5} {hi - lo:>9,} байт, доказано {covered:>9,}:")
        for (s, k), n in sorted(tally.items(), key=lambda x: -x[1]):
            if s == sec:
                print(f"    {k:<20} {n:>7,} объектов, {size[(s, k)]:>9,} байт")

    try:
        types = globmod.mangled_types(refmapmod.map_root(), lay)
        names = globmod.mangled_globals(refmapmod.map_root(), lay)
    except SystemExit:
        types, names = {}, {}
    if names:
        clash, multi, covered = globmod.against_map(objs, names)
        print()
        print(f"Сверка с именами данных чужой карты ({len(names):,} адресов): "
              f"объектов с двумя разными именами {len(clash)}; имён на "
              f"нескольких адресах {multi}, из них наш объект накрывает все "
              f"адреса у {covered}")
        for o, inside in clash:
            print(f"    0x{o.addr:08x} +0x{o.end - o.addr:x} "
                  f"{','.join(sorted(o.evidence))}: " + ", ".join(
                      f"0x{a:08x} {n}" for a, n in inside[:4]))
    if types:
        verdict = collections.Counter()
        disputes = []
        for a, (w, t, name) in sorted(types.items()):
            known = orig.widths(a)
            if not known:
                verdict["оригинал прямо не трогает"] += 1
            elif max(known) == w:
                verdict["ширина сходится"] += 1
            else:
                verdict["ширина не сходится"] += 1
                disputes.append((a, t, sorted(known), name))
        print()
        print(f"Тип из мангли чужой карты (подсказка): простых глобалей "
              f"{len(types)}; " + ", ".join(
                  f"{k} {v}" for k, v in verdict.most_common()))
        for a, t, known, name in disputes:
            print(f"    0x{a:08x} карта {t}, оригинал ширины {known}  {name}")

    if args.out:
        with open(args.out, "w") as f:
            for o in objs:
                f.write(f"0x{o.addr:08x} 0x{o.end - o.addr:x} "
                        f"0x{o.limit - o.addr:x} {lay.section(o.addr)} "
                        f"{globmod.shape(o)} "
                        + ",".join(sorted(o.evidence)).replace(" ", "_")
                        + "\n")
        print(f"\nКарта: {args.out} (адрес, доказанный размер, до соседа, "
              "секция, вид, свидетели)")
    return 1 if any(r.findings for r in reps.values()) else 0


def cmd_eh(args):
    """Остаток: обвязка C++ EH, чья она и жива ли, и что остаётся без неё."""
    con = _db(args)
    done = replaced_addresses()
    scaffold = ehmod.scan(Binary(_exe_path(args)), con)
    state = ehmod.classify(scaffold, done)
    recs = ehmod.records(con, state)

    kinds = collections.Counter(scaffold.kind.values())
    print(f"Обработчиков кадра {len(scaffold.stubs):,}, родитель найден у "
          f"{len(scaffold.parent):,}")
    print(f"Функций размотки   {kinds['unwind']:,}, блоков catch "
          f"{kinds['catch']:,}")
    print()
    print("Записи базы, начинающиеся с обвязки:")
    tally = collections.Counter()
    sizes = collections.Counter()
    for va, (size, kind) in recs.items():
        key = ("подменено " if va in done else "не подменено ") + kind
        tally[key] += 1
        sizes[key] += size
    for key in sorted(tally):
        print(f"  {key:<28} {tally[key]:>6,} тел {sizes[key]:>9,} байт")

    live = sorted(va for va, (_, kind) in recs.items()
                  if kind.endswith("-live") and va not in done)
    if live:
        print()
        print("Живая обвязка: родитель не подменён, писать надо его")
        for va in live:
            stubs = ({va} if va in scaffold.stubs
                     else scaffold.pieces.get(va, set()))
            parents = sorted({scaffold.parent.get(s) for s in stubs} - {None})
            names = ", ".join(f"0x{p:08x}" for p in parents) or "не найден"
            print(f"  0x{va:08x} {recs[va][1]:<12} родитель {names}")

    seh = _seh_records(con, Binary(_exe_path(args)), done)
    print()
    print("Куски SEH-кадров рантайма (блоки __finally, фильтры, __except, "
          "остаток родителя):")
    tally = collections.Counter()
    sizes = collections.Counter()
    for va, (size, kind) in seh.items():
        key = ("подменено " if va in done else "не подменено ") + kind
        tally[key] += 1
        sizes[key] += size
    for key in sorted(tally):
        print(f"  {key:<36} {tally[key]:>6,} тел {sizes[key]:>9,} байт")
    recs = {**recs, **{va: rec for va, rec in seh.items()
                       if rec[1].endswith("-dead")}}

    # What is left once the scaffolding is set aside. A body that names a
    # CRT source file (`strftime.c`, from the debug asserts) is the MSVC
    # runtime; the address range alone does not say so -- EA's own
    # THREAD_yield sits at 0x007EC298 in the middle of it.
    crt = {r[0] for r in con.execute(
        "SELECT DISTINCT f.va FROM func f JOIN xref x "
        "ON x.src >= f.va AND x.src < f.end JOIN str s ON s.va = x.dst "
        "WHERE x.kind = 'string' AND s.text GLOB '*[a-z_].c'")}
    rest = [(va, size, seed) for va, size, seed in con.execute(
                "SELECT va, size, seed FROM func "
                "WHERE seed NOT IN ('jump-table', 'text-data')")
            if va not in done and va not in recs]
    in_crt = [r for r in rest if r[0] in crt]
    print()
    print(f"Остаток без обвязки: {len(rest):,} тел, "
          f"{sum(r[1] for r in rest):,} байт")
    print(f"  называют исходник CRT: {len(in_crt):,} тел, "
          f"{sum(r[1] for r in in_crt):,} байт")
    bands = collections.Counter()
    counts = collections.Counter()
    for va, size, _ in rest:
        band = va & ~0xFFFFF
        bands[band] += size
        counts[band] += 1
    for band in sorted(bands):
        print(f"  0x{band:08x}+  {counts[band]:>5,} тел {bands[band]:>8,} байт")
    print()
    print(f"Крупнейшие {args.limit}:")
    for va, size, seed in sorted(rest, key=lambda r: -r[1])[:args.limit]:
        mark = " CRT" if va in crt else ""
        print(f"  0x{va:08x} {size:>6} {seed:<14}{mark}")


def cmd_codeptrs(args):
    """Самозагрузка, шаг 1: адреса кода в данных оригинала и чем их решить."""
    from . import codeptrs as codeptrsmod

    con = _db(args)
    done = replaced_addresses()
    binary = Binary(_exe_path(args))
    from . import trampolines as trampolinesmod
    placed = short_addresses()
    data, errors = trampolinesmod.read_textdata(
        trampolinesmod.TEXTDATA_SOURCE)
    if errors:
        sys.exit("\n".join(errors))
    code = set(entry_addresses())
    asi = Path(args.asi or DEFAULT_ASI)
    if not asi.exists():
        sys.exit(f"Нет собранного модуля {asi}. Сначала: make view")
    ours = sorted(set().union(*constsmod.module_addresses(asi).values()))
    from .datasrc import removed_objects
    rep = codeptrsmod.scan(binary, con, done, set(placed), data, code,
                           set(ours), removed_objects())

    into = sum(rep.tally.values())
    print(f"Релокаций в образе {rep.sites:,}; из данных в .text {into:,}")
    print()
    print("Ячейки по виду и цели (решает область переходников -- "
          f"«{codeptrsmod.START_DONE}», «{codeptrsmod.TINY_PLACED}», "
          f"«{codeptrsmod.CODE_PLACED}» и «{codeptrsmod.DATA_PLACED}»):")
    for (sec, kind, target), n in sorted(rep.tally.items()):
        print(f"  {sec:<7} {kind:<22} {target:<28} {n:>7,}")

    print()
    print(f"Ячейки vtable базы без релокации: {len(rep.unrelocated_vtable)}"
          " -- таблица в базе шире настоящей, это слово не указатель")
    for vt, idx, value in rep.unrelocated_vtable:
        print(f"  0x{vt:08x}[{idx}] = 0x{value:08x}")

    debt = sorted(rep.debt)
    print()
    print(f"Долг: {len(debt):,} ячеек, область переходников их не решает")
    by = collections.Counter((k, t) for _, k, t in rep.debt.values())
    for (kind, target), n in sorted(by.items()):
        print(f"  {kind:<22} {target:<28} {n:>7,}")
    who = codeptrsmod.readers(con, debt)
    groups: dict[str, list[int]] = collections.defaultdict(list)
    for r in debt:
        head, readers = who[r]
        groups[codeptrsmod.verdict(head, readers, r, done, ours)].append(r)
    for verdict in (codeptrsmod.NAMED_BY_US, codeptrsmod.LIVE_READER,
                    codeptrsmod.NO_READER, codeptrsmod.ORPHANED):
        cells = groups.get(verdict, [])
        print()
        print(f"{verdict}: {len(cells):,}")
        shown = cells if args.limit == 0 else cells[:args.limit]
        for r in shown:
            value, kind, target = rep.debt[r]
            own = target in (codeptrsmod.START_FREE, codeptrsmod.TINY)
            body = value if own else _body_at(con, value)
            where = _name(con, body) if body is not None else "зазор"
            if target == codeptrsmod.INSIDE:
                where += f"+0x{value - body:x}"
            head, readers = who[r]
            names = ", ".join(f"0x{w:08x}{'' if w in done else '*'}"
                              for w in sorted(readers))
            print(f"  0x{r:08x} -> 0x{value:08x} {where}")
            if head is not None:
                print(f"      голова 0x{head:08x}, читатели: "
                      f"{names or '-'}")
        if len(shown) < len(cells):
            print(f"  ... ещё {len(cells) - len(shown):,} (--limit 0)")
    print()
    print("(* -- читатель не подменён)")

    # The second source: our own module naming the original's .text.
    by_name: dict[str, list[int]] = {}
    for va, name, _ in replaced_pairs():
        by_name.setdefault(name, []).append(va)
    module = constsmod.module_addresses(asi)
    refs = codeptrsmod.module_refs(binary, con, module, by_name,
                                   abimod.find_symbol, done, set(placed),
                                   data, code)
    print()
    print(f"Адреса .text в нашем модуле, кроме начал подменённых: "
          f"{len(refs)}")
    kinds = collections.Counter((r.verdict, r.target) for r in refs)
    for (verdict, target), n in sorted(kinds.items()):
        print(f"  {verdict:<46} {target:<28} {n:>4}")
    solved = (codeptrsmod.TINY_PLACED, codeptrsmod.CODE_PLACED,
              codeptrsmod.DATA_PLACED)
    for verdict, target in sorted(kinds):
        if verdict != codeptrsmod.POINTER or target in solved:
            if args.limit != 0:
                continue
        print()
        print(f"{verdict}{' -> ' + target if target else ''}:")
        for r in refs:
            if (r.verdict, r.target) != (verdict, target):
                continue
            body = _body_at(con, r.value)
            where = ("зазор" if body is None else _name(con, body)
                     + (f"+0x{r.value - body:x}" if body != r.value else ""))
            users = ", ".join(sorted(r.users)[:2])
            more = f" и ещё {len(r.users) - 2}" if len(r.users) > 2 else ""
            print(f"  0x{r.value:08x} {where}")
            print(f"      у нас: {users}{more}")

    # Both debts reached zero on 29 September 2026; from then on either
    # one is an int3 the self-boot executable will run into.
    loose = [r for r in refs
             if r.verdict == codeptrsmod.POINTER and r.target not in solved]
    print()
    if debt or loose:
        print(f"ДОЛГ: ячеек {len(debt)}, указателей модуля {len(loose)} -- "
              "свой exe упрётся в int3 области")
        return 1
    print("Долга нет: каждая ячейка и каждый указатель модуля решены")
    return 0


DATA_SOURCE = ROOT / "src"


def cmd_datasrc(args):
    """Сверка скопированных данных оригинала."""
    from . import datasrc as datasrcmod

    if args.limit is not None and args.limit < 0:
        sys.exit("--limit должен быть неотрицательным")
    binary = Binary(_exe_path(args))
    built = Path(args.built)
    if not built.exists():
        sys.exit(f"Нет собранного exe {built}. Сначала: make exe")
    files = sorted(DATA_SOURCE.glob("**/original_data/**/*.cpp"))
    print(f"Файлов данных в src/**/original_data/: {len(files)}")
    errors, objects, layout = datasrcmod.compare(
        Binary(built, require_known_build=False), binary,
        datasrcmod.symbols(built), DATA_SOURCE, limit=args.limit)
    print(f"Объектов данных оригинала в exe: {objects:,}")
    if layout:
        print("\n".join(layout))
    if errors:
        print("\n".join(errors))
        return 1
    print("Объекты .rdata, .data и bss, .rsrc своего exe совпадают с "
          "образом побайтно (указатели -- по цели); объявленные слоты "
          "import_slots.txt совпадают с каталогом импорта оригинала")
    return 0


def cmd_deaddata(args):
    """Отчёт о мёртвых объектах копии данных с явными свидетельствами."""
    from . import datanames as datanamesmod
    from . import datasrc as datasrcmod
    from . import deaddata as deaddatamod

    built = Path(args.built)
    library = built.with_name("libnfsmw_decomp.a")
    if not built.exists() or not library.exists():
        sys.exit(f"Нет собранного exe {built} или {library}. Сначала: make exe")
    from . import codeptrs as codeptrsmod
    from . import trampolines as trampolinesmod
    asi = Path(args.asi or DEFAULT_ASI)
    if not asi.exists():
        sys.exit(f"Нет собранного модуля {asi}. Сначала: make view")
    data, errors = trampolinesmod.read_textdata(
        trampolinesmod.TEXTDATA_SOURCE)
    if errors:
        sys.exit("\n".join(errors))
    ours = set().union(*constsmod.module_addresses(asi).values())
    rep = codeptrsmod.scan(Binary(_exe_path(args)), _db(args),
                           replaced_addresses(), set(short_addresses()),
                           data, set(entry_addresses()), ours,
                           datasrcmod.removed_objects())
    syms = datasrcmod.symbols(built)
    names = set(datasrcmod.code_labels(syms))
    # Вставки asm используют имена `nfs_data_N`; остальной код —
    # прямые метки. Чтение COFF сохраняет совместимость с архивом прогонов.
    from . import dataruns as datarunsmod
    wanted = (datanamesmod.wanted(library)
              | datarunsmod.referenced(library))
    slots = set(datanamesmod.imports(datasrcmod.IMPORTS))
    objs = deaddatamod.objects()
    original = Binary(_exe_path(args))
    read_points, proof_status = deaddatamod.verified_read_points(
        original, objs, names, wanted, built, asi, library)
    print(proof_status)
    v = deaddatamod.classify(original, objs, names, wanted | read_points,
                             slots, rep.dead_tables)
    by_addr = {o.addr: o for o in objs}
    print(f"Объектов копии: {len(objs):,}; живых {len(v.live):,}; снято "
          f"раньше {len(deaddatamod.removed()):,}")
    kinds = collections.Counter()
    size = collections.Counter()
    for a, why in v.dead.items():
        kinds[why.split(":")[0]] += 1
        size[why.split(":")[0]] += by_addr[a].size
    print(f"Мёртвых по свидетельству: {len(v.dead):,}, "
          f"{sum(size.values()):,} байт")
    for k, n in kinds.most_common():
        print(f"  {k:<12} {n:>6,} объектов {size[k]:>9,} байт")
    print(f"Неживых без свидетельства (остаются): {len(v.unproven):,}, "
          f"{sum(by_addr[a].size for a in v.unproven):,} байт")
    if args.ledger:
        count = deaddatamod.write_unproven_ledger(Path(args.ledger), v, objs)
        print(f"  адресный реестр сохранённых объектов: {args.ledger} "
              f"({count:,} объектов)")
    print(f"Неживых с указателями на код и с именем, и без: {len(v.mixed)}")
    for a in v.mixed[:args.limit or None]:
        print(f"  {by_addr[a].kind}_{a:08X}")
    if v.records:
        print("Записи архивного textdata.S, которые называет только "
              "мёртвое: " + ", ".join(f"0x{r:08x}" for r in v.records))
    return 0


def cmd_exeview(args):
    """Копия своего exe с адресами оригинала для механических проверок."""
    from . import exeview

    built = Path(args.built)
    mapfile = built.with_name("nfsmw_decomp.map")
    for f in (built, mapfile):
        if not f.exists():
            sys.exit(f"Нет {f}. Сначала: make view")
    return exeview.main(built, Path(args.out), mapfile)


def cmd_unbound(args):
    """Отвязка: ведёт ли что-нибудь в своём exe на место образа оригинала."""
    import pefile

    from . import unbound as unboundmod

    built = Path(args.built)
    if not built.exists():
        sys.exit(f"Нет собранного exe {built}. Сначала: make exe")
    con = _db(args)
    starts = {va for (va,) in con.execute("SELECT va FROM func")}
    rep = unboundmod.check(built, pefile.PE(str(built), fast_load=True),
                           Binary(_exe_path(args)), starts,
                           replaced_addresses(),
                           built.with_name("nfsmw_decomp.map"))
    print(f"Имён nfs_code_N в exe: {rep.names:,}")
    print(f"Операндов нашего кода на адрес оригинала: {len(rep.code)}")
    for func, at, text in rep.code:
        print(f"  0x{at:08x} {func[:70]} | {text}")
    print(f"Ячеек данных оригинала с релокацией в резерв, у адреса есть "
          f"имя или это данные: {len(rep.named_cells)}")
    for cell, value in rep.named_cells[:args.limit or None]:
        print(f"  0x{cell:08x} = 0x{value:08x}")
    print(f"Ячеек данных оригинала с релокацией в резерв кода, без имени "
          f"(мертвы по построению): {rep.dead_cells:,}")
    print(f"Слов своих .rdata/.data вне копии, равных адресу оригинала: "
          f"{len(rep.own_words)}")
    for cell in rep.own_words[:args.limit or None]:
        print(f"  0x{cell:08x}")
    failed = bool(rep.code or rep.named_cells or rep.own_words)
    print("В резерв не ведёт ничто живое" if not failed
          else "В резерв ВЕДЁТ живой адрес")
    return 1 if failed else 0


def cmd_trampolines(args):
    """Самозагрузка, шаг 2: область переходников на месте .text оригинала."""
    from . import trampolines as trampolinesmod

    asi = Path(args.asi or DEFAULT_ASI)
    if not asi.exists():
        sys.exit(f"Нет собранного модуля {asi}. Сначала: make view")
    area = trampolinesmod.scan(asi)
    done = replaced_addresses()
    print(f"Регистраций в модуле {area.registrations:,}, переходов "
          f"{len(area.jumps):,}, подмен в исходниках {len(done):,}")
    failed = False
    for at, why in area.unparsed:
        print(f"  не разобрано: вызов 0x{at:08x} -- {why}")
        failed = True
    for label, missing in (("в исходниках, но не в модуле",
                            done - set(area.jumps)),
                           ("в модуле, но не в исходниках",
                            set(area.jumps) - done)):
        for va in sorted(missing):
            print(f"  {label}: 0x{va:08x}")
            failed = True
    area.shorts = short_addresses()
    area.data_blocks, errors = trampolinesmod.areasrc.read_textdata()
    area.data = {va: end - va
                 for va, (end, _) in area.data_blocks.items()}
    source_entries = entry_addresses()
    built = Path(args.built)
    if not built.exists():
        sys.exit(f"Нет своего exe {built}. Сначала: make")
    entries, marker_errors = trampolinesmod.built_entries(built)
    errors += marker_errors
    for va in sorted(set(source_entries) - entries):
        errors.append(f"0x{va:08x}: исходный NFS_ASM_ENTRY без маркера в exe")
    print(f"Тел короче пяти байт (NFS_BIND_ENTRY): {len(area.shorts)}")
    for va in sorted(area.shorts & set(area.jumps)):
        errors.append(f"0x{va:08x}: и NFS_BIND_CODE, и NFS_BIND_ENTRY")
    if trampolinesmod.TEXTDATA_SOURCE.exists():
        print(f"Записей данных в {trampolinesmod.TEXTDATA_SOURCE}: "
              f"{len(area.data)}, байт {sum(area.data.values()):,}")
    else:
        print("Данных в .text оригинала нет: textdata.S снят "
              "(src/core/original_data/removed.txt)")
    print(f"Входов посреди голых тел (NFS_ASM_ENTRY): {len(entries)} "
          f"(литеральных в исходниках {len(source_entries)}, "
          f"раскрытых сборкой {len(entries - set(source_entries))})")
    for va in sorted(entries):
        where = source_entries.get(va, [])
        if not trampolinesmod.TEXT_START <= va < trampolinesmod.TEXT_END:
            errors.append(f"0x{va:08x}: NFS_ASM_ENTRY вне .text оригинала")
        if len(where) > 1:
            errors.append(f"0x{va:08x}: NFS_ASM_ENTRY дважды: "
                          + ", ".join(where))
        if va in area.jumps or va in area.shorts or va in area.data:
            errors.append(f"0x{va:08x}: NFS_ASM_ENTRY на месте, у которого "
                          "уже есть тело или запись")
    for why in errors:
        print(f"  {why}")
    if errors:
        print("Область НЕ сходится с адресными входами собранного модуля")
        return 1

    out = Path(args.out)
    binary = Binary(_exe_path(args))
    trampolinesmod.write_source(area, out)
    try:
        got = trampolinesmod.assemble(out, out.with_suffix(".o"))
    except subprocess.CalledProcessError:
        print("Область НЕ сходится с модулем: ассемблер её отверг "
              "(место длиннее промежутка до следующего -- .org назад)")
        return 1
    ours = Binary(built, require_known_build=False)
    names = trampolinesmod.built_names(built)
    sizes, wrong_tiny = trampolinesmod.check_short(
        binary, ours, area.shorts, names)
    for why in wrong_tiny:
        print(f"  тело {why}")
        failed = True
    # Every name the exe defines is one of four kinds; a fifth is a label
    # nobody checks.
    known = set(area.jumps) | area.shorts | set(area.data) | set(entries)
    for va in sorted(set(names) - known):
        print(f"  имя nfs_code_{va} (0x{va:08x}) в exe ничьё: не подмена, "
              "не NFS_BIND_ENTRY, не запись textdata.S, не NFS_ASM_ENTRY")
        failed = True
    for va in sorted(set(entries) - set(names)):
        print(f"  вход 0x{va:08x}: в exe нет nfs_code_{va}")
        failed = True
    from . import datasrc as datasrcmod
    from . import pieces as piecesmod
    # Data of the original is the copy's since step 1 of phase 4: an
    # operand is compared at the copy's address, found by object label.
    built_symbols = datasrcmod.symbols(built)
    where = datasrcmod.Where(datasrcmod.placed(built_symbols), {})
    import_slots, import_errors = trampolinesmod.mapped_import_slots(
        binary, built_symbols, datasrcmod.IMPORTS)
    for why in import_errors:
        print(f"  вход {why}")
        failed = True
    rep = piecesmod.check_entries(binary, ours, names,
                                  set(entries) & set(names), where,
                                  import_slots=import_slots)
    through = ", ".join(f"{r} {n}" for r, n in sorted(rep.through.items()))
    print(f"Входы сверены бисимуляцией: {rep.entries}, шагов {rep.steps:,}; "
          f"вызовов и переходов через регистр: {through or 'нет'}")
    for why in rep.wrong:
        print(f"  вход {why}")
        failed = True
    for original_at, built_at, count in sorted(rep.tables):
        print(f"  локальная таблица 0x{original_at:08x} → "
              f"0x{built_at:08x}: сверено {count} ячеек и ветви переходов")
    for why in trampolinesmod.check_data(binary, area,
                                         out.with_suffix(".o")):
        print(f"  данные {why}")
        failed = True
    for a, b in trampolinesmod.overlaps(area, sizes):
        print(f"  места ближе своей длины: 0x{a:08x} и 0x{b:08x}")
        failed = True
    wrong = sorted(va for va, name in area.jumps.items()
                   if got.get(va) != name)
    extra = sorted(set(got) - set(area.jumps))
    print(f"Собрано: {out.with_suffix('.o')}, переходов с релокацией "
          f"{len(got):,}")
    for va in wrong + extra:
        print(f"  переход 0x{va:08x}: в объекте {got.get(va)}, "
              f"ждали {area.jumps.get(va)}")
        failed = True
    print("Область сходится с модулем" if not failed
          else "Область НЕ сходится с модулем")
    return 1 if failed else 0


def _body_at(con, va: int) -> int | None:
    row = con.execute("SELECT va FROM func WHERE va <= ? AND ? < end "
                      "ORDER BY va DESC LIMIT 1", (va, va)).fetchone()
    return row[0] if row else None


def cmd_func(args):
    con = _db(args)
    va = _resolve(con, args.target)
    fn = con.execute("SELECT * FROM func WHERE va=?", (va,)).fetchone()
    if fn is None:
        sys.exit(f"Нет функции с адресом 0x{va:08x}")

    print(f"=== {_name(con, va)}  0x{va:08x}..0x{fn['end']:08x} "
          f"({fn['size']} байт, {fn['insns']} инстр., статус {fn['status']}) ===")
    print(f"    затравка: {fn['seed']}, вызовов внутрь: {fn['calls_in']}, "
          f"наружу: {fn['calls_out']}, косвенных: {fn['indirect_calls']}")
    found = refmapmod.hints().get(va)
    if found and found[1]:
        print(f"    единица трансляции EA: {found[1]} (подсказка чужой карты)")

    callers = con.execute(
        "SELECT DISTINCT f.va, f.name FROM xref x JOIN func f "
        "ON x.src >= f.va AND x.src < f.end WHERE x.dst=? AND x.kind IN ('call','funcptr') "
        "ORDER BY f.va LIMIT 40", (va,)).fetchall()
    if callers:
        print("\n--- вызывают ---")
        for c in callers:
            print(f"  {_name(con, c['va'])}  (0x{c['va']:08x})")

    vt = con.execute("SELECT vtable_va, idx FROM vtable_entry WHERE target=?", (va,)).fetchall()
    if vt:
        print("\n--- в vtable ---")
        for v in vt:
            print(f"  vtable_{v['vtable_va']:08x}[{v['idx']}]")

    strs = con.execute(
        "SELECT s.va, s.text FROM xref x JOIN str s ON s.va = x.dst "
        "WHERE x.kind='string' AND x.src >= ? AND x.src < ?", (va, fn["end"])).fetchall()
    if strs:
        print("\n--- строки ---")
        for s in strs:
            print(f"  0x{s['va']:08x}  {s['text']!r}")

    if args.asm:
        print("\n--- дизассемблер ---")
        binary = Binary(_exe_path(args))
        for ins in disassemble(binary, va, fn["end"]):
            note = ""
            # Дальний вызов (`call 0x9a:0xc000000`) тоже начинается с `0x`, но
            # адресом не является: так дизассемблер читает данные, ошибочно
            # принятые за код. Внутри `0x00860fa0` таких мест хватает, и без
            # этой проверки команда падала на них с ValueError.
            if ins.mnem == "call" and ins.ops.startswith("0x") and ":" not in ins.ops:
                note = "   ; " + _name(con, int(ins.ops, 16))
            print(f"  {ins.va:08x}  {ins.mnem:<8} {ins.ops}{note}")


def cmd_next(args):
    """Worklist: what to start with.

    A good first target is a small leaf function that is called often: it is
    easy to recover in full and it gets verified in the game right away.
    """
    con = _db(args)
    print(f"=== кандидаты: листовые, {args.max_size} байт и меньше, по числу вызовов ===")

    # Колонка status застывает в момент `make db`, а подмены появляются в src
    # после него, так что очередь по ней одной выдавала уже сделанное первым
    # же экраном. Готовое считается там же, где и в `stat`, — по NFS_BIND_CODE
    # в исходниках, — и запрос берётся с запасом, потому что вычитание идёт
    # уже здесь.
    done = replaced_addresses()
    rows = con.execute("""
        SELECT va, size, insns, calls_in, n_strings, name FROM func
        WHERE status='todo' AND calls_out = 0 AND indirect_calls = 0
          AND seed NOT IN ('jump-table', 'text-data')
          AND size BETWEEN 8 AND ? AND insns > 2
        ORDER BY calls_in DESC LIMIT ?
    """, (args.max_size, args.limit * 20)).fetchall()
    rows = [r for r in rows if r["va"] not in done][:args.limit]
    print(f"{'адрес':<12}{'байт':>6}{'инстр':>7}{'вызовов':>9}  имя")
    for r in rows:
        shown = r["name"] or ""
        if not shown:
            guess = refmapmod.hint(r["va"])
            shown = f"(ref {guess})" if guess else ""
        print(f"0x{r['va']:08x}{r['size']:>6}{r['insns']:>7}{r['calls_in']:>9}  "
              f"{shown}")


def cmd_strings(args):
    con = _db(args)
    rows = con.execute(
        "SELECT va, text FROM str WHERE text LIKE ? ORDER BY va LIMIT ?",
        (f"%{args.pattern}%", args.limit)).fetchall()
    for r in rows:
        users = con.execute(
            "SELECT DISTINCT f.va, f.name FROM xref x JOIN func f "
            "ON x.src >= f.va AND x.src < f.end WHERE x.dst=? AND x.kind='string'",
            (r["va"],)).fetchall()
        who = ", ".join((u["name"] or f"sub_{u['va']:08x}") for u in users[:4]) or "—"
        print(f"0x{r['va']:08x}  {r['text']!r}\n              <- {who}")


def cmd_vtables(args):
    con = _db(args)
    rows = con.execute(
        "SELECT va, n_entries FROM vtable ORDER BY n_entries DESC LIMIT ?",
        (args.limit,)).fetchall()
    print(f"{'адрес':<12}{'методов':>9}")
    for r in rows:
        print(f"0x{r['va']:08x}{r['n_entries']:>9}")


def cmd_names(args):
    """Rebuild the key-to-name map, or answer a single lookup."""
    if args.hash is not None:
        print(f"{namemod.hash_string(args.hash):08X}  {args.hash}")
        return

    known = namemod.load()
    if args.key is not None:
        key = int(args.key, 16)
        print(f"{key:08X}  {known.get(key, '—')}")
        return

    binary = Binary(_exe_path(args))
    keys = namemod.collect_keys(binary, _db(args))
    found, tally = namemod.resolve(keys, _exe_path(args))
    for name, (pool, hits) in tally.items():
        print(f"  {name:<24}{pool:>8,} кандидатов{hits:>5} имён")
    found = namemod.save(found, len(keys))
    share = 100 * len(found) / len(keys) if keys else 0.0
    print(f"\nКлючей у мест вызова  {len(keys):,}")
    print(f"Имя восстановлено     {len(found):,}  ({share:.1f}%)")
    print(f"Записано              {namemod.DEFAULT_PATH}")


def cmd_hashes(args):
    """Раскрыть хеши, найденные где угодно в образе, а не только у Attrib."""
    exe = _exe_path(args)
    named, total_sites, book = hashmod.resolve(exe)
    expected = total_sites * book / 2 ** 32
    print(f"  мест-кандидатов   {total_sites:>8,}")
    print(f"  хешей в словаре   {book:>8,}")
    print(f"  ожидание случайных{expected:>8.1f}")
    print(f"\nРаскрыто          {len(named):,}")
    hashmod.save(named, total_sites, book)
    print(f"Записано          {hashmod.DEFAULT_PATH}")


def cmd_vehnames(args):
    """Имена физики из чужой декомпиляции того же бинарника."""
    con = _db(args)
    named = {va for (va,) in con.execute(
        "SELECT va FROM func WHERE name IS NOT NULL AND name != ''")}
    rows, globals_found, theirs = vehrefmod.propose(con, _exe_path(args))
    print(f"  глобалей с доказанным адресом: {globals_found}")
    print(f"  их функций с константами:      {theirs}")

    strong = [r for r in rows if r["proven"]]
    weak = [r for r in rows if not r["proven"] and r["weight"] >= 15.0]
    print(f"\n=== подтверждено адресом глобали ({len(strong)}) ===")
    for r in strong:
        mark = "уже названа" if r["va"] in named else ""
        print(f"  {r['va']:08X}  {r['their']:<44} {r['verdict']:<26} {mark}")
        print(f"            по адресам: {', '.join(r['proven'])}"
              + (f"   НЕ НАЙДЕНО: {', '.join(r['missing'])}" if r["missing"] else ""))
    print(f"\n=== только по набору констант, вес >= 15 ({len(weak)}) ===")
    for r in weak:
        mark = "уже названа" if r["va"] in named else ""
        print(f"  {r['weight']:6.2f}  {r['va']:08X}  {r['their']:<40} "
              f"{r['verdict']:<26} {mark}")
        print(f"            общие: {r['shared'][:8]}")
    print("\nНи одно имя отсюда не идёт в data/symbols.txt само: чужая работа —")
    print("такое же восстановление по байтам. Проверять по дизассемблеру.")


def _resolve(con, target: str) -> int:
    if target.lower().startswith("0x"):
        return int(target, 16)
    row = con.execute("SELECT va FROM func WHERE name=?", (target,)).fetchone()
    if row is not None:
        return row["va"]
    # Имя-подсказка из чужой карты: тела, которые мы ещё не назвали сами,
    # искать больше нечем, а искать по ним приходится каждый круг — «где
    # лежит AIVehicle::Update» спрашивается чаще, чем помнится адрес. Полное
    # совпадение предпочитается частичному; неоднозначность не выбирается за
    # человека, а печатается списком.
    table = refmapmod.hints()
    exact = [va for va, (name, _) in table.items() if name == target]
    if len(exact) == 1:
        return exact[0]
    near = sorted(va for va, (name, _) in table.items() if target.lower() in name.lower())
    if len(exact) > 1:
        near = sorted(exact)
    if len(near) == 1:
        return near[0]
    if near:
        print(f"подходит {len(near)} тел — уточни адресом:", file=sys.stderr)
        for va in near[:15]:
            print(f"  0x{va:08x}  {table[va][0]}", file=sys.stderr)
        sys.exit(1)
    sys.exit(f"Неизвестное имя: {target}")


# Собранный код, который читают механические проверки. NFSMW_MODULE
# подставляет другой (копию своего exe, make view).
DEFAULT_ASI = Path(os.environ.get("NFSMW_MODULE")
                   or ROOT / "build" / "exe" / "rockport.view.exe")


def _files_in_build() -> set[str]:
    """Пути, которые сборка действительно компилирует.

    Заведено 17 сентября 2026. `abi` объясняла отсутствие символа одним
    способом — «заинлайнен или свёрнут линкером», — и одиннадцать строк из
    одиннадцати означали другое: файла нет ни в `CMakeLists.txt`, ни в
    `cmake/modules/*.cmake`, то есть он не компилируется вовсе. Ложное
    объяснение здесь хуже отсутствия строки: оно читается как разобранное, и
    следующий круг проходит мимо написанного, но не поставленного тела.
    Глобов в сборке нет намеренно (см. docs/CHECKS.md), поэтому список берётся
    чтением самих файлов сборки.
    """
    out: set[str] = set()
    sources = [ROOT / "CMakeLists.txt"]
    sources += sorted((ROOT / "cmake").glob("*.cmake"))
    sources += sorted((ROOT / "cmake" / "modules").glob("*.cmake"))
    for path in sources:
        if not path.exists():
            continue
        for hit in re.findall(r"src/[\w./-]+\.cpp",
                              path.read_text(encoding="utf-8", errors="replace")):
            out.add(hit)
    return out


def cmd_abi(args):
    asi = Path(args.asi or DEFAULT_ASI)
    if not asi.exists():
        sys.exit(f"Нет собранного модуля {asi}. Сначала: make view")

    con = _db(args)
    binary = Binary(_exe_path(args))
    symbols = abimod.module_symbols(asi)
    tails = abimod.module_tails(asi)

    def bounds(address: int) -> int | None:
        row = con.execute("SELECT end FROM func WHERE va=?", (address,)).fetchone()
        return row["end"] if row is not None else None

    def symbol_ret(symbol: str, depth: int = 3) -> set[int]:
        """Операнды `ret` одного символа модуля, с прослеживанием хвоста.

        Функция без своего `ret` кончается переходом: в другую нашу (тогда
        операнд там) или в оригинал парой `mov $0xIMM,%eax; jmp *%eax` (тогда
        он у оригинала). Без этого каждая двенадцатая подмена выпадала из
        проверки с пометкой «соглашение задаёт цель перехода».
        """
        answer = set(symbols.get(symbol, set()))
        if answer or depth <= 0:
            return answer
        tail = tails.get(symbol)
        if tail is None:
            return answer
        kind, where = tail
        if kind == "game":
            end = bounds(int(where))
            if end is not None:
                answer |= abimod.original_ret(binary, int(where), end, bounds)
        else:
            answer |= symbol_ret(str(where), depth - 1)
        return answer

    def our_ret(name: str) -> set[int]:
        answer: set[int] = set()
        for symbol in abimod.find_symbol(symbols, name):
            answer |= symbol_ret(symbol)
        return answer

    mismatched: list[str] = []
    missing: list[str] = []
    # Тело, из которого управление не возвращается, — не долг разбора, а
    # отсутствие вопроса: кадр вызывающего разбирает раскрутка, а не `ret`.
    # Держать его в одной куче с непрослеженным хвостом значит сделать
    # остаток нечитаемым — та же ошибка, что чинилась у `arity` 6 сентября.
    noreturn: list[str] = []
    ambiguous: list[str] = []
    checked = 0

    # Имя из `NFS_BIND_CODE` обязано называть ровно одно тело. Подпись оно не
    # несёт, а GCC несёт её в манглинге, поэтому две перегрузки под одним
    # полным именем неразличимы: `symbols[0]` достаётся той, что раньше легла
    # в словарь. Так `make bounds` объявил 0x004AB000 пишущей до `+0x40`,
    # сверив её со вторым `nfs::unknown::MakeRequest` из другого файла.
    # Развести их можно только именем, и потому это находка, а не долг.
    seen_names: set[str] = set()
    for _va, name, _path in replaced_pairs():
        if name in seen_names:
            continue
        seen_names.add(name)
        bodies_of = abimod.find_symbol(symbols, name)
        if len(bodies_of) > 1:
            ambiguous.append(f"  {name}\n      "
                             + "\n      ".join(sorted(bodies_of)))

    in_build = _files_in_build()
    for va, name, path in replaced_pairs():
        row = con.execute("SELECT end FROM func WHERE va=?", (va,)).fetchone()
        if row is None:
            missing.append(f"  0x{va:08x} {name}: такой функции нет в базе")
            continue

        ours = abimod.find_symbol(symbols, name)
        if not ours:
            # Два разных ответа под одним симптомом, и различает их сборка, а
            # не модуль: тела нет в объектных файлах либо потому, что GCC
            # свернул его в вызывающего, либо потому, что файл не
            # компилируется вовсе. Второе — не долг разбора, а забытая строка
            # в CMakeLists.txt, и `make stat` такое тело при этом считает.
            relative = str(path.relative_to(ROOT)) if path.is_absolute() \
                else str(path)
            if relative not in in_build:
                missing.append(f"  0x{va:08x} {name}: файла нет в сборке — "
                               f"{relative} не назван ни в CMakeLists.txt, "
                               f"ни в cmake/modules/*.cmake")
            else:
                missing.append(f"  0x{va:08x} {name}: символа нет в модуле "
                               f"(заинлайнен или свёрнут линкером)")
            continue

        theirs = abimod.original_ret(binary, va, row["end"], bounds)
        mine = our_ret(name)

        # No `ret` at all means the function ends on a tail jump into another
        # one. Then the operand lives there, not here, and two empty sets
        # comparing equal would be a vacuous pass — say so instead.
        if not theirs or not mine:
            # Причина называется, а не подразумевается: пустое множество у
            # оригинала — это и законный переход в импорт, и непрослеженная
            # цепочка, и разница между ними — разница между исключением и
            # долгом. Семнадцать таких строк оказались пятью дефектами
            # разбора и шестью законными хвостами.
            why = (abimod.tail_reason(binary, va, row["end"], bounds)
                   if not theirs else "у нашей подмены нет своего `ret`")
            if why.startswith("управление не возвращается"):
                noreturn.append(f"  0x{va:08x} {name}")
            else:
                missing.append(f"  0x{va:08x} {name}: {why}")
            continue

        checked += 1
        if theirs != mine:
            rel = path.relative_to(ROOT)
            mismatched.append(
                f"  0x{va:08x} {name}\n"
                f"      оригинал снимает {sorted(theirs)}, мы снимаем {sorted(mine)}\n"
                f"      {rel}")

    print(f"Сверено подмен: {checked}")
    if ambiguous:
        print()
        print("ИМЯ, РАЗРЕШАЮЩЕЕСЯ В НЕСКОЛЬКО ТЕЛ:")
        for line in ambiguous:
            print(line)
        print()
        print("`NFS_BIND_CODE` называет тело полным именем без подписи, и две")
        print("перегрузки под одним именем неразличимы для `abi`, `regs`,")
        print("`retval`, `width`, `calls` и `bounds` — они берут первое из")
        print("двух. Развести их надо именем.")
    if mismatched:
        print()
        print("РАСХОЖДЕНИЯ соглашения о вызове:")
        for line in mismatched:
            print(line)
        print()
        print("Каждое из них — утечка или недобор байт на стеке вызывающего.")
        print("Падение придёт позже и в другом месте, обычно как переход по")
        print("бессмысленному адресу. Чинится атрибутом из src/core/original.h.")
    else:
        print("Расхождений нет: каждая подмена снимает со стека столько же,")
        print("сколько снимал оригинал.")

    if noreturn:
        print()
        print(f"Сравнивать нечего — управление не возвращается: {len(noreturn)}")
        print("Тело кончается на `call` и своего `ret` не имеет: бросок")
        print("исключения либо `abort`. Кадр вызывающего разбирает раскрутка,")
        print("а не `ret`, поэтому вопроса об операнде здесь нет вовсе.")

    if missing:
        print()
        print(f"Не проверено: {len(missing)}")
        for line in missing:
            print(line)

    trouble = bool(mismatched) or bool(ambiguous)
    trouble |= _check_duplicate_addresses()
    trouble |= _check_prologues(con, binary)
    trouble |= _check_original_at()
    trouble |= _check_import_slot_calls(binary)
    trouble |= _check_dead_bodies(asi)
    if trouble:
        sys.exit(1)


def _check_dead_bodies(asi: Path) -> bool:
    """Отличить стёртый зарегистрированный вход от дополнительных `ud2`.

    Проверяется адрес тела, на которое указывает linker alias
    `nfs_code_<адрес>`. Совпадение демангленного имени недостаточно: GCC
    выносит явные trap-ветки в `.cold`-клоны с той же сигнатурой.
    """
    from . import trampolines as trampolinesmod
    from .binary import Binary as PEBinary

    replacements = replaced_pairs()
    raw = _registration_image(asi)
    raw_symbols = _symbol_address_sets(raw)
    registrations = trampolinesmod.scan(raw)
    targets, map_errors, missing_aliases = _registration_targets(
        replacements, raw_symbols, registrations)
    image = PEBinary(asi, require_known_build=False)
    raw_image = PEBinary(raw, require_known_build=False)
    if raw != asi and not _same_pe_code_layout(raw_image, image):
        map_errors.append((0, "<view>",
                           "raw/view PE code layout does not match"))
        targets = {}
    dead_entries = abimod.module_ud2_entries(asi)
    broken, additional, unresolved = _classify_dead_bodies(
        replacements, targets, image, dead_entries)
    unresolved.extend(map_errors)
    if raw != asi and targets:
        for va, _name, _path in replacements:
            target = targets.get(va)
            if target is None:
                continue
            raw_bytes = raw_image.read(target, 2)
            view_bytes = image.read(target, 2)
            # A view re-encodes relative/immediate operands while preserving
            # the instruction opcode at the registered entry. Compare the
            # opcode byte for address-map validation; the actual UD2 decision
            # below always uses both bytes from the requested PE.
            if (raw_bytes is None or view_bytes is None
                    or raw_bytes[:1] != view_bytes[:1]):
                unresolved.append((va, "<view>",
                                   f"raw/view opcode differs at 0x{target:08x}"))

    if broken:
        print()
        print("ЗАРЕГИСТРИРОВАННЫЙ ВХОД НАЧИНАЕТСЯ С `ud2`")
        for va, name, path, target, _dead_name in broken:
            print(f"  0x{va:08x} {name}\n      "
                  f"nfs_code_ указывает на 0x{target:08x}; "
                  f"{path.relative_to(ROOT)}")

    if additional:
        print()
        print("Дополнительные блоки, начинающиеся с `ud2`: поведение и")
        print("условия выполнения здесь не анализируются.")
        for address, name in additional:
            print(f"  0x{address:08x} {name}")

    if unresolved:
        print()
        print("Не удалось прочитать точные адреса регистрации для:")
        for va, name, why in unresolved:
            print(f"  0x{va:08x} {name}: {why}")

    if missing_aliases:
        print(f"\n{missing_aliases} зарегистрированных входов не имеют "
              "символа nfs_code_<VA>; адрес взят из HookRegistration.")

    return bool(broken or unresolved)


def _registration_image(asi: Path) -> Path:
    """Use the symbol-rich linked PE beside the mapped `*.view.exe`."""
    if asi.name.endswith(".view.exe"):
        built = asi.with_name(asi.name[:-len(".view.exe")] + ".exe")
        if built.exists():
            return built
    return asi


def _same_pe_code_layout(raw, view) -> bool:
    """Require stable VAs and raw-backed executable PE sections."""
    if raw.image_base != view.image_base:
        return False
    shape = lambda image: sorted(
        (s.va, s.vsize, s.raw_off, s.raw_size, s.executable)
        for s in image.sections if s.executable)
    return shape(raw) == shape(view)


def _registration_targets(replacements, code_symbols, registrations):
    """Resolve every scoped VA to its exact constructor/short alias pointer."""
    targets = {}
    errors = []
    short_addresses = set()
    for source in sorted((ROOT / "src").rglob("*.cpp")):
        text = strip_comments(source.read_text())
        short_addresses.update(int(value, 16) for value in _SHORT.findall(text))

    for va, name, _path in replacements:
        alias_name = f"nfs_code_{va}"
        alias_set = code_symbols.get(alias_name, set())
        alias = next(iter(alias_set)) if len(alias_set) == 1 else None
        if len(alias_set) > 1:
            errors.append((va, name,
                           f"ambiguous {alias_name} addresses: "
                           + ", ".join(f"0x{x:08x}" for x in sorted(alias_set))))
        body_symbol = registrations.jumps.get(va)
        registered_set = code_symbols.get(body_symbol, set()) if body_symbol else set()
        registered = (next(iter(registered_set))
                      if len(registered_set) == 1 else None)
        if len(registered_set) > 1:
            errors.append((va, name,
                           f"ambiguous HookRegistration symbol {body_symbol}: "
                           + ", ".join(f"0x{x:08x}"
                                        for x in sorted(registered_set))))
        if va in short_addresses:
            target = alias
            if target is None:
                errors.append((va, name, "NFS_BIND_ENTRY lacks exact nfs_code alias"))
        elif body_symbol is None or registered is None:
            target = None
            errors.append((va, name, "HookRegistration target unresolved"))
        elif alias is None:
            target = registered
        elif registered != alias:
            target = None
            errors.append((va, name,
                           f"constructor target 0x{registered:08x} differs from "
                           f"nfs_code alias 0x{alias:08x}"))
        else:
            target = registered
        if target is not None:
            targets[va] = target

    # Validate the full source-to-link registration map without confusing
    # scoped ABI entries (which may be only a subset) with all replacements.
    # The passed list may be an ABI/retval scoped subset. Compare the complete
    # linked registration scan only with the independent full source set.
    full_replacements = replaced_pairs()
    expected_hooks = {va for va, _name, _path in full_replacements
                      if va not in short_addresses}
    if registrations.unparsed:
        errors.append((0, "<registration scan>",
                       f"{len(registrations.unparsed)} constructor records unparsed"))
    if set(registrations.jumps) != expected_hooks:
        errors.append((0, "<registration scan>",
                       f"source/link hook address sets differ: "
                       f"{len(expected_hooks)} expected, "
                       f"{len(registrations.jumps)} parsed"))
    return targets, errors, sum(
        1 for va, _name, _path in full_replacements
        if va not in short_addresses
        and not code_symbols.get(f"nfs_code_{va}"))


def _symbol_address_sets(exe: Path) -> dict[str, set[int]]:
    """Keep duplicate symbol definitions visible instead of choosing one."""
    text = subprocess.run(
        ["i686-w64-mingw32-nm", str(exe)],
        capture_output=True, text=True, check=True).stdout
    out: dict[str, set[int]] = collections.defaultdict(set)
    for line in text.splitlines():
        parts = line.split(maxsplit=2)
        if len(parts) != 3:
            continue
        try:
            address = int(parts[0], 16)
        except ValueError:
            continue
        out[parts[2]].add(address)
    return dict(out)


def _classify_dead_bodies(replacements, targets, image, dead_entries):
    """Check actual bytes at registered pointers; list symbol-head ud2 blocks."""
    broken = []
    unresolved = []
    registered_targets = set(targets.values())
    for va, name, path in replacements:
        target = targets.get(va)
        if target is None:
            unresolved.append((va, name, "нет точного указателя регистрации"))
            continue
        first = image.read(target, 2)
        if first is None:
            unresolved.append((va, name, f"адрес 0x{target:08x} вне PE"))
        elif first == b"\x0f\x0b":
            symbol = next((label for address, label in dead_entries
                           if address == target), "<символ на входе отсутствует>")
            broken.append((va, name, path, target, symbol))

    additional = [(address, name) for address, name in dead_entries
                  if address not in registered_targets]
    return broken, additional, unresolved


# Length of the jump the installer writes over the prologue: E9 rel32.
_DETOUR = 5


def _check_duplicate_addresses() -> bool:
    """Один адрес, две подмены.

    Заведена 2 сентября. `0x00741F20` был восстановлен дважды — в
    `frontend/straight.cpp` и в тогдашнем `unknown/sweep19.cpp` (теперь тело
    в `world/renderconnpktcarservicepktcarservice.cpp`), — и оба тела верны:
    это одна и та же функция, разобранная в двух партиях. Собирается и
    компонуется такое молча, потому что имена разные, а `NFS_BIND_CODE` строит
    имя объекта по номеру строки.

    В игре обе регистрации становятся в список, и вторая пишет свой `E9`
    поверх первой. Исполняется при этом одно из двух тел — какое, решает
    порядок компоновки, — а сторож из `core/hook.cpp` видит тело, изменившееся
    после того, как он его запомнил, и уступает адрес несуществующему соседу.
    Три недели `0x00741F20` числился чужой правкой в `nfsmw_decomp.yield`.

    Ни одна другая проверка этого не видит: операнд `ret` у обоих тел один,
    адреса одни, регистры одни. Считает `make stat` при этом две функции
    вместо одной.
    """
    seen: dict[int, list[tuple[str, Path]]] = {}
    for va, name, path in replaced_pairs():
        seen.setdefault(va, []).append((name, path))
    duplicates = {va: rows for va, rows in seen.items() if len(rows) > 1}
    if not duplicates:
        return False

    print()
    print("ОДИН АДРЕС, НЕСКОЛЬКО ПОДМЕН:")
    for va in sorted(duplicates):
        print(f"  0x{va:08x}")
        for name, path in duplicates[va]:
            print(f"      {name}  ({path.relative_to(ROOT)})")
    print()
    print("Вторая регистрация пишет свой переход поверх первой, и какое из тел")
    print("исполняется — решает порядок компоновки. Сторож в core/hook.cpp")
    print("видит тело изменившимся после установки и уступает адрес соседу,")
    print("которого нет. Оставить одну подмену, вторую убрать.")
    return True


def _check_prologues(con, binary) -> bool:
    """Подмена затирает пять байт. Если функция короче, надо знать, во что
    именно заходит хвост перехода: в паддинг это безвредно, в начало соседней
    функции — нет."""
    addresses = sorted(replaced_addresses())
    problems: list[str] = []

    for va in addresses:
        row = con.execute("SELECT size FROM func WHERE va=?", (va,)).fetchone()
        if row is None or row["size"] >= _DETOUR:
            continue
        spill = _DETOUR - row["size"]
        tail = binary.read(va + row["size"], spill)
        if tail is None:
            problems.append(f"  0x{va:08x}: {row['size']} байт, хвост перехода "
                            f"не читается из образа")
        elif set(tail) != {0xcc}:
            problems.append(f"  0x{va:08x}: {row['size']} байт, переход заходит "
                            f"на {spill} байт в {tail.hex()} — это не паддинг")

    for first, second in zip(addresses, addresses[1:]):
        if second - first < _DETOUR:
            problems.append(f"  0x{first:08x} и 0x{second:08x} ближе {_DETOUR} "
                            f"байт друг к другу: первая подмена затрёт вторую")

    if problems:
        print()
        print("ПРОЛОГ: переход не помещается")
        for line in problems:
            print(line)
    return bool(problems)


def _check_import_slot_calls(binary) -> bool:
    """Вызов по адресу, по которому кода нет.

    `CodeAt`/`OriginalAt` говорят «тело, лежащее по адресу», и адрес обязан
    попадать в исполняемую секцию образа. Слот таблицы импорта им не является:
    там лежит адрес функции, а не она сама, и оригинал такое место читает
    (`mov esi,DWORD PTR ds:0x890004`, потом `call esi`), а не зовёт. Написанное
    вызовом, оно уводит управление исполнять `.rdata`.

    Зеркальная запись — `Global<Fn*>` по адресу внутри `.text` — разбирается
    отдельным проходом; здесь спрашивается только эта сторона, та, что 15
    сентября 2026 стоила девяти шагов бисекта на `ReadInstallSettings_6cb680`.

    Различить это не может ни одна другая проверка: тип, соглашение, число
    аргументов и операнд `ret` у цели сходятся — расходится лишь то, чем
    считается сам адрес.
    """
    problems = []
    for va, path, number, spelling in original_at_addresses():
        if binary.is_code(va):
            continue
        section = binary.section_of(va)
        where = section.name if section is not None else "вне образа"
        problems.append(
            f"  0x{va:08x} в {path.relative_to(ROOT)}:{number} — {spelling} "
            f"по адресу в `{where}`, кода там нет"
        )
    if not problems:
        return False
    print()
    print("ВЫЗОВ ПО АДРЕСУ, ГДЕ КОДА НЕТ:")
    for line in problems:
        print(line)
    print()
    print("Слот таблицы импорта содержит адрес функции, а не её тело: оригинал")
    print("читает ячейку и зовёт по её содержимому. Записывается это")
    print("`Global<Fn*>(адрес)`, а не `CodeAt`. Итог смотреть в objdump:")
    print("`ff 15 …` (call *0xАДРЕС) — чтение слота, `b8 … ff d0` — прыжок")
    print("на саму таблицу.")
    return True


def _check_original_at() -> bool:
    """`OriginalAt` по адресу, который мы сами и подменили. Это не оригинал:
    вызов уйдёт в нашу же реализацию.

    Вторая запись, `CodeAt`, спрашивается иначе. Она говорит «то тело, что
    лежит по адресу», и зеркальной ошибки у неё нет: адрес, ещё не наш,
    станет нашим, и вызов от этого не поменяет смысла. Проверить её
    утверждение — что наше тело стои́т за оригинал верно — можно только
    чтением, поэтому здесь она не проверяется, а считается: число печатается
    всегда, и выросшее без разбора видно.
    """
    replaced = replaced_addresses()
    sites = original_at_addresses()

    problems = [f"  0x{va:08x} в {path.relative_to(ROOT)}:{number} — "
                f"этот адрес подменён нами, вызов уйдёт не в оригинал"
                for va, path, number, spelling in sites
                if spelling == "OriginalAt" and va in replaced]
    if problems:
        print()
        print("ORIGINALAT указывает на подменённый адрес:")
        for line in problems:
            print(line)
        return True

    total = sum(1 for _, _, _, s in sites if s == "CodeAt")
    ours = sum(1 for va, _, _, s in sites if s == "CodeAt" and va in replaced)
    if total:
        print()
        print(f"Обращений `CodeAt`: {total}, из них по нашим же адресам "
              f"{ours}. Это не долг — так")
        print("записан вызов, который делал сам оригинал, — но каждое из них "
              "разобрано по")
        print("одному, и новое здесь стоит прочитать, а не досчитать.")
    # Вызов по имени (`Named<Fn>(&Тело)`) идёт в наше тело по построению:
    # вопроса «оригинал или мы» у него нет. Число печатается рядом, чтобы
    # сумма с `CodeAt` сверялась с прежним знаменателем.
    by_name = sum(1 for _, _, _, s in sites if s == "Named")
    if by_name:
        print(f"Вызовов по имени `Named`: {by_name} — все по нашим же "
              f"адресам, по построению.")
    return False


BASELINE = ROOT / "data" / "consts-baseline.txt"


def cmd_consts(args):
    """Адреса игры, на которые ссылаемся мы и не ссылается оригинал.

    Смотри `nfsre/consts.py`: смещённая на четыре байта база глобального
    объекта не видна ни компилятору, ни `abi`, а в игре она — запись в
    `.rdata`.
    """
    asi = Path(args.asi or DEFAULT_ASI)
    if not asi.exists():
        sys.exit(f"Нет собранного модуля {asi}. Сначала: make view")

    con = _db(args)
    binary = Binary(_exe_path(args))
    module = constsmod.module_addresses(asi)
    baseline = constsmod.load_baseline(BASELINE)

    checked = 0
    unknown = 0
    problems: list[str] = []
    known = 0

    by_name: dict[str, list[int]] = {}
    for va, name, _ in replaced_pairs():
        by_name.setdefault(name, []).append(va)

    # Адреса-близнецы одного подменённого тела равноправны: оригинал зовёт
    # любую из своих копий, а наш прямой вызов (пункт 2, Named) -- адрес
    # единственного тела. Не сводя оба множества к наименьшему адресу
    # имени, треть находок на копии с пунктом 2 были близнецами: наш
    # 0x004519d0 против оригинального 0x005cc240 (1 октября 2026).
    homes = twin_homes()

    for name, addresses in sorted(by_name.items()):
        ours = abimod.find_symbol(module, name)
        if not ours:
            continue
        mine: set[int] = set()
        for symbol in ours:
            mine |= module[symbol]
        if not mine:
            continue

        theirs: set[int] = set()
        for va in addresses:
            theirs |= constsmod.original_addresses(binary, con, va)
        if not theirs:
            unknown += 1
            continue

        checked += 1
        mine = {homes.get(a, a) for a in mine}
        theirs = {homes.get(a, a) for a in theirs}
        for extra in sorted(mine - theirs):
            if all((va, extra) in baseline for va in addresses):
                known += 1
                continue
            where = ", ".join(f"0x{va:08x}" for va in addresses)
            problems.append(f"  {name}\n"
                            f"      оригинал {where}: 0x{extra:08x} "
                            f"не встречается ни в нём, ни в том, что он зовёт")

    print(f"сверено функций: {checked}, "
          f"границы оригинала неизвестны у {unknown}, "
          f"известный остаток: {known}")
    if not problems:
        print("посторонних адресов нет")
        return
    print()
    print("АДРЕСА, КОТОРЫХ У ОРИГИНАЛА НЕТ:")
    for line in problems:
        print(line)
    sys.exit(2)


REGS_BASELINE = ROOT / "data" / "regs-baseline.txt"


def cmd_regs(args):
    """Ничьи регистры, которые портим мы и не портит оригинал.

    Смотри `nfsre/regs.py`: MSVC позволял вызывающим протаскивать живое
    значение через вызов функции, которая по случаю не писала edx. Ни `abi`,
    ни `consts` этого не видят — операнд `ret` и адреса сходятся, — а в игре
    это чёрный экран или порча по указателю.
    """
    asi = Path(args.asi or DEFAULT_ASI)
    if not asi.exists():
        sys.exit(f"Нет собранного модуля {asi}. Сначала: make view")

    con = _db(args)
    binary = Binary(_exe_path(args))
    bodies = regsmod.module_bodies(asi)
    symbols = abimod.module_symbols(asi)
    baseline = regsmod.load_baseline(REGS_BASELINE)

    # Живое значение вызывающий несёт через нашу подмену затем, чтобы отдать
    # его следующему вызову. Чтобы это увидеть, нужен тот же разбор «читает,
    # не записав», которым живёт `livein`.
    bounds = {row["va"]: row["end"]
              for row in con.execute("SELECT va,end FROM func")}
    live_analysis = liveinmod.Analysis(binary, bounds)

    def livein_of(target: int) -> frozenset[str]:
        return live_analysis.of(target)

    checked = 0
    skipped = 0
    extras = 0
    known = 0
    cache: dict[int, list] = {}
    problems: list[str] = []

    for va, name, path in replaced_pairs():
        row = con.execute("SELECT end FROM func WHERE va=?", (va,)).fetchone()
        if row is None:
            skipped += 1
            continue
        ours = abimod.find_symbol(symbols, name)
        if not ours:
            skipped += 1
            continue

        checked += 1
        theirs = regsmod.original_written(
            list(disassemble(binary, va, row["end"])), va, row["end"])
        mine: set[str] = set()
        for symbol in ours:
            mine |= regsmod.ours_written(symbol, bodies)

        extra = (mine - theirs) & set(regsmod.VOL)
        extra -= {reg for reg in extra if (va, reg) in baseline}
        if not extra:
            continue
        extras += 1

        # Излишек сам по себе не беда: он есть у большинства подмен и никому
        # не мешает. Бедой он становится, когда вызывающий на него смотрит.
        depends = regsmod.caller_depends(binary, con, va, extra,
                                         disassemble, cache,
                                         livein_of=livein_of)
        if not depends:
            known += 1
            continue

        where = str(Path(path).relative_to(ROOT))
        lines = [f"  0x{va:08x} {name}   [{where}]"]
        for fva, src, at, reg, text in depends[:4]:
            lines.append(f"      вызывающий 0x{fva:08x}: вызов на 0x{src:08x}, "
                         f"затем 0x{at:08x} {text}  -> читает {reg}")
        problems.append("\n".join(lines))

    print(f"сверено подмен: {checked}, пропущено: {skipped}")
    print(f"лишние регистры у: {extras}, из них никем не читаются: {known}")
    if not problems:
        print("регистров, на которые рассчитывает вызывающий, нет")
        return
    print()
    print("РЕГИСТРЫ, НА КОТОРЫЕ РАССЧИТЫВАЕТ ВЫЗЫВАЮЩИЙ:")
    for line in problems:
        print(line)
    sys.exit(2)


RETVAL_BASELINE = ROOT / "data" / "retval-baseline.txt"
ARITY_BASELINE = ROOT / "data" / "arity-baseline.txt"
CONVS_BASELINE = ROOT / "data" / "convs-baseline.txt"
WIDTH_BASELINE = ROOT / "data" / "width-baseline.txt"
CALLS_BASELINE = ROOT / "data" / "calls-baseline.txt"
GUARDS_BASELINE = ROOT / "data" / "guards-baseline.txt"
DEREFS_BASELINE = ROOT / "data" / "derefs-baseline.txt"
ANSWERS_BASELINE = ROOT / "data" / "answers-baseline.txt"
REPLIES_BASELINE = ROOT / "data" / "replies-baseline.txt"
POLARITY_BASELINE = ROOT / "data" / "polarity-baseline.txt"
TYPES_BASELINE = ROOT / "data" / "types-baseline.txt"
SLOTS_BASELINE = ROOT / "data" / "slots-baseline.txt"
ASI = DEFAULT_ASI


BOUNDS_BASELINE = ROOT / "data" / "bounds-baseline.txt"


def cmd_bounds(args):
    """Запись за границу объекта: мы пишем дальше от `this`, чем оригинал.

    Смотри `nfsre/bounds.py`. Порча кучи не оставляет улик на месте падения:
    падает менеджер кучи, а испортил блок кто-то раньше и в другом месте.
    Единственная улика, которую она оставляет заранее, — лишняя запись, и
    свидетельство о размере объекта у нас одно: сам оригинал.

    Обе стороны считаются одним и тем же исполнителем: тело не читается
    подряд, а прокручивается — счётный цикл до конца, `rep` как запись,
    прямой `call` с базой в `ecx` вглубь. Что модель не осилила, уходит в
    счётчики и печатается числом: это долг, а не примечание.
    """
    asi = Path(args.asi or DEFAULT_ASI)
    if not asi.exists():
        sys.exit(f"Нет собранного модуля {asi}. Сначала: make view")

    con = _db(args)
    binary = Binary(_exe_path(args))
    bodies = boundsmod.module_bodies_intel(asi)
    symbols = abimod.module_symbols(asi)
    baseline = boundsmod.load_baseline(BOUNDS_BASELINE)

    image = boundsmod.ImageSource(binary, con, disassemble)
    module = boundsmod.ModuleSource(bodies, image)

    checked = 0
    skipped = 0
    silent = 0
    # Отложенное считается порознь по берегам: дыра у оригинала и дыра у нас
    # лечится разным, и складывать их в одно число — терять адрес причины.
    stuck = {"их индекс": 0, "их цикл": 0, "их предел": 0, "их косвенный": 0,
             "их мимо базы": 0,
             "наш индекс": 0, "наш цикл": 0, "наш предел": 0,
             "наш косвенный": 0, "наш мимо базы": 0,
             "их прямой хвост": 0, "наш прямой хвост": 0}
    idle = 0   # оригинал не пишет в память вовсе — проверять нечего
    framed = 0  # пишет только в свой кадр — про объект это не говорит ничего
    problems: list[str] = []
    # Долг до сих пор был только числом по видам; адреса нужны затем, чтобы
    # его можно было разбирать по одному месту, а не верить счётчику.
    owed: list[tuple[int, str, str]] = []
    want = getattr(args, "debt", "")

    def _blame(side: str, ext) -> str | None:
        if ext.overflow:
            return side + " предел"
        if ext.indexed:
            return side + " индекс"
        if ext.loop:
            return side + " цикл"
        if ext.indirect:
            return side + " косвенный"
        if ext.tail:
            return side + " прямой хвост"
        if ext.furthest is None:
            return side + " мимо базы"
        return None

    for va, name, path in replaced_pairs():
        row = con.execute("SELECT end FROM func WHERE va=?", (va,)).fetchone()
        if row is None:
            skipped += 1
            continue
        ours = abimod.find_symbol(symbols, name)
        if not ours:
            skipped += 1
            continue

        # Сперва как у члена класса — база в ecx. Не нашлось ни одной записи
        # по ней, значит функция не член: объект приходит аргументом. Какой
        # именно аргумент им является, наперёд неизвестно, и раньше пробовался
        # только нулевой; 8 сентября 2026 разбор счётчика «их мимо базы»
        # показал, что у 325 тел из 2 926 запись идёт через `[esp+0x8]` или
        # `[esp+0xc]`. Берётся первая затравка, давшая записи; та же самая
        # уходит на нашу сторону, иначе сравнивались бы разные величины.
        seed = "ecx"
        theirs = boundsmod.extent(image, va)
        if theirs.furthest is None and not (theirs.indexed or theirs.loop
                                            or theirs.overflow
                                            or theirs.indirect or theirs.tail):
            for index in range(4):
                seed = f"stack{index}"
                theirs = boundsmod.extent(image, va, seed)
                if theirs.furthest is not None or theirs.indexed \
                        or theirs.loop or theirs.overflow or theirs.indirect \
                        or theirs.tail:
                    break
        blame = _blame("их", theirs)
        # Неувиденная запись не доказывает её отсутствие за неизвестным
        # хвостом/ветвью. Все неизвестные эффекты считаем до idle/framed.
        if blame is not None and (theirs.touched or blame != "их мимо базы"):
            stuck[blame] += 1
            if want and (want == "*" or want in blame):
                owed.append((va, name, blame))
            continue
        if not theirs.touched:
            # Геттер, сравнение, возврат константы: писать не во что. Отдельно
            # от них — тело, которое пишет только в свой кадр: временный слот
            # объектом не является, и предела записи по нему не измерить.
            if theirs.framed:
                framed += 1
            else:
                idle += 1
            continue
        # У имени в модуле может быть несколько тел (перегрузки, копии
        # шаблона): берём самое дальнее — нам нужна верхняя оценка.
        mine = None
        mine_blame = None
        for symbol in ours:
            entry = boundsmod.module_entry(bodies, symbol)
            if entry is None:
                continue
            far = boundsmod.extent(module, entry, seed)
            spot = _blame("наш", far)
            if spot is not None:
                mine_blame = mine_blame or spot
                continue
            if mine is None or far.furthest > mine:
                mine = far.furthest
        if mine is None:
            if mine_blame is not None:
                stuck[mine_blame] += 1
                if want and (want == "*" or want in mine_blame):
                    owed.append((va, name, mine_blame))
            else:
                skipped += 1
            continue

        checked += 1
        if mine <= theirs.furthest or va in baseline:
            silent += 1
            continue

        where = str(Path(path).relative_to(ROOT))
        problems.append(f"  0x{va:08x} {name}   [{where}]\n"
                        f"      оригинал пишет до +0x{theirs.furthest:x}, "
                        f"мы до +0x{mine:x}")

    print(f"сверено подмен: {checked}, пропущено: {skipped}")
    print(f"оригинал в память не пишет (проверять нечего): {idle}")
    print(f"оригинал пишет только в свой кадр (объекта не касается): {framed}")
    print("не разобрано: "
          + ", ".join(f"{k} {v}" for k, v in stuck.items() if v))
    if owed:
        print()
        print(f"долг с причиной «{want}»: {len(owed)} тел")
        for va, oname, reason in owed:
            print(f"  0x{va:08x} {oname}  --  {reason}")
        print()
    if not problems:
        print("записей дальше оригинала нет")
        return
    print()
    print("ПИШЕМ ДАЛЬШЕ ОРИГИНАЛА:")
    for line in problems:
        print(line)
    sys.exit(2)

def cmd_polarity(args):
    """Полярность ветвей: тот же ли ответ у оригинала и у нашей подмены.

    Смотри `nfsre/polarity.py`: единственная проверка, которая заходит внутрь
    тела, а не сверяет его границу. Перевёрнутый тернарник даёт то же
    выражение с переставленными ветвями.
    """
    from . import polarity as polmod
    from . import symeval

    asi = Path(args.asi) if getattr(args, "asi", None) else ASI
    if not asi.is_file():
        raise SystemExit(f"нет собранного модуля: {asi}")
    con = _db(args)
    binary = Binary(_exe_path(args))
    ends = {va: end for va, end in con.execute("SELECT va, end FROM func")}
    mods = polmod.module_bodies(asi)
    keys = {name: set() for name in mods}
    callmap = {}
    pairs = replaced_pairs()
    for va, cpp, _ in pairs:
        for name in abimod.find_symbol(keys, cpp):
            callmap[name] = va

    canon = twinsmod.canon(con, binary)
    # Хвостовой `jmp` в модуле идёт по адресу самого модуля, а не по имени:
    # `call sym:` сводится через callmap, а переход -- нет, и сто восемь тел
    # расходились только адресом одного и того же `FastMem_Alloc`.
    for name, body in mods.items():
        if body and name in callmap:
            canon[body[0][0]] = callmap[name]
    # Адреса-близнецы одного имени: оригинал в этом месте зовёт любую из
    # своих копий, а наш прямой вызов (пункт 2, Named) -- канонический
    # адрес единственного тела. Не сводя их, `вызов0x5cc240` расходился с
    # `вызов0x4519d0` при одном и том же ответе (StartSupportGoal_4234e0
    # и ещё десять тел, 1 октября 2026).
    for va, home in twin_homes().items():
        canon.setdefault(va, home)
    symeval.set_twins(canon)
    symeval.set_noreturn(twinsmod.noreturn(con, binary))
    # Начала тел -- и оригинала, и модуля: хвостовой `jmp` встречается на
    # обеих сторонах, и разбор обрывался то там, то там.
    starts = set(ends)
    for body in mods.values():
        if body:
            starts.add(body[0][0])
    symeval.set_bodies(starts)

    # Возвращает ли функция значение -- спрашивается у её вызывающих, ровно
    # как в `make retval`. `0x453690` (`rotate` без вырожденных случаев) внутри
    # себя eax пишет постоянно, но все три её вызывающих сразу за `call`
    # снимают аргументы и уходят: ответа у неё нет. Шестнадцать `Rotate_*`
    # расходились только потому, что этот мусор сравнивался с нашим `middle`.
    live = liveinmod.Analysis(binary, ends)
    callers: dict[int, list[int]] = {}
    for src_va, dst in con.execute(
            "SELECT src, dst FROM xref WHERE kind = 'call'"):
        callers.setdefault(dst, []).append(src_va)

    def _returns_eax(va: int) -> bool:
        sites = callers.get(va)
        if not sites:
            return True          # спросить некого -- считаем, что возвращает
        for site in sites:
            insn = live.insns.get(site)
            if insn is not None and "eax" in live.of(insn.end):
                return True
        return False

    rows = polmod.candidates(ROOT, everything=args.all)
    # Адреса-близнецы одного имени -- одна пара сравнения, не две. Тело в
    # модуле одно, оригиналы-копии байт в байт равны, и без сведения каждый
    # новый REPLACE близнеца удваивал строку одного и того же расхождения
    # (ForwardThenClear_81da00: 0x0081da5a считался отдельным телом).
    homes = twin_homes()
    for r in rows:
        merged: dict[int, tuple] = {}
        for va, full in r["addrs"]:
            merged.setdefault(homes.get(va, va), (va, full))
        r["addrs"] = list(merged.values())

    def _tick(seen, total, same_n, diff_n, skip_n):
        print(f"\r  {seen}/{total}  сошлось {same_n}, расхождений {diff_n}, "
              f"не разобрано {skip_n}", end="", file=sys.stderr, flush=True)

    same, diff, skip, undefined = polmod.compare(
        binary, ends, mods, rows, callmap, progress=_tick,
        returns_eax=_returns_eax, narrow=polmod.narrow_returns(ROOT),
        voids=retvalmod.read_returns(retvalmod.sources(ROOT)))
    print(file=sys.stderr)
    baseline = polmod.load_baseline(POLARITY_BASELINE)

    problems = []
    excused = 0
    for va, full, r, a, c in diff:
        if va in baseline:
            excused += 1
            continue
        lines = [f"0x{va:08x}  {full}", f"  {r['file']}:{r['line']}"]
        for key in sorted(set(a) | set(c)):
            if a.get(key) == c.get(key):
                continue
            lines.append(f"  слот {key}")
            lines.append(f"    оригинал: {a.get(key, '-- не пишет --')}")
            lines.append(f"    наша:     {c.get(key, '-- не пишет --')}")
        problems.append("\n".join(lines))

    print(f"сошлось:      {len(same)}")
    print(f"разобрано как мнимое: {excused}")
    print(f"не разобрано: {len(skip)}")
    if skip:
        # Счётчик неразобранного -- это долг, а не примечание: зелёная
        # проверка при нём смотрит не на всё. Печатается разбивка, чтобы
        # видно было, что именно чинить.
        why = Counter(reason for *_, reason in skip)
        for reason, n in why.most_common(6):
            print(f"    {n:5}  {reason}")
    if undefined:
        # Не долг: у этих функций оригинал ответа не задаёт вовсе, и слот eax
        # сравнивать не с чем. Печатается, чтобы число было на виду.
        print(f"ответ оригинала не определён: {undefined}")
    # Лишние строки основания печатаются всегда, а не только при полном
    # схождении: правило в `exprnorm.py` чинит целый класс разом, и строка,
    # написанная под один случай, переживает свою причину молча.
    stale = set(baseline) - {va for va, *_ in diff}
    if stale:
        names = ", ".join(f"0x{va:08x}" for va in sorted(stale))
        print(f"\nв основании лишние строки (расхождения больше нет): {names}")
    if problems:
        print()
        print("\n\n".join(problems))
        print(f"\nРасхождений: {len(problems)}. Каждое -- либо перевёрнутая "
              "ветвь, либо дыра в приведении выражений. Разбирать по "
              "дизассемблеру, а не дописывать в data/polarity-baseline.txt "
              "не глядя.")
    mark = polmod.frontier(POLARITY_BASELINE)
    if mark is None:
        if problems:
            sys.exit(2)
    elif len(problems) > mark:
        print()
        print(f"РУБЕЖ ПРОЙДЕН: тел с расхождением {len(problems)} против "
              f"записанных {mark} — прирост {len(problems) - mark}. Разобрать "
              f"новые тела и поправить строку «рубеж» в "
              f"{POLARITY_BASELINE.name}.")
        sys.exit(2)
    elif len(problems) < mark:
        print()
        print(f"рубеж можно опустить: тел с расхождением {len(problems)} "
              f"против записанных {mark}")
    if not problems:
        print("\nполярность сходится")




def cmd_retval(args):
    """Значение, которое оригинал возвращает, а наша подмена — нет.

    Смотри `nfsre/retval.py`: спрашивается не оригинал, а его вызывающие.
    Читает ли хоть один из них eax после `call`, не записав его, — и если да,
    объявлена ли наша подмена `void`.
    """
    con = _db(args)
    binary = Binary(_exe_path(args))
    bounds = {va: end for va, end in con.execute("SELECT va, end FROM func")}
    analysis = liveinmod.Analysis(binary, bounds)
    baseline = retvalmod.load_baseline(RETVAL_BASELINE)
    # Из `_Xlen` и её родни управление не возвращается вовсе: тело кончается
    # на `call` и ни одного `ret` в нём нет. Вопрос «читает ли вызывающий eax
    # сразу за call» такой функции задавать нельзя -- инструкция за вызовом
    # это точка слияния, куда приходят по другой ветви, а не по возврату.
    # Без этого правила пятьдесят семь подмен одной формы разом показались
    # потерявшими ответ, которого у них нет.
    never_returns = twinsmod.noreturn(con, binary)

    paths = retvalmod.sources(ROOT)
    returns = retvalmod.read_returns(paths)
    replaced = retvalmod.replacements(paths)

    calls: dict[int, list[int]] = {}
    for src, dst in con.execute(
            "SELECT src, dst FROM xref WHERE kind = 'call'"):
        calls.setdefault(dst, []).append(src)

    problems: list[str] = []
    unknown_return = 0
    no_direct_calls = 0
    checked = 0
    naked = 0
    no_eax = 0
    no_return = 0
    for va in sorted(replaced):
        symbol = replaced[va]
        full = re.sub(r"<.*", "", symbol)
        kinds = (returns.get(full)
                 or returns.get(full.split("::")[-1])
                 or set())
        # Голое определение видно отдельным проходом, и его же голова читается
        # как обычный `void`: у голой функции побеждает asm, а не тип.
        if "naked" in kinds:
            naked += 1
            continue
        if len(kinds) != 1:
            unknown_return += 1
            continue
        if va in never_returns:
            no_return += 1
            continue
        sites = calls.get(va, [])
        if not sites:
            no_direct_calls += 1
            continue
        kind = next(iter(kinds))
        checked += 1
        if kind != "void" or va in baseline:
            continue
        # Одного чтения eax у вызывающего мало: спросить надо и оригинал.
        # `0x0061FF30` — это `mov DWORD PTR [ecx],0x8a66f8; ret`, он eax не
        # пишет вовсе, а вызывающий несёт через него свой же `this`
        # (`mov eax,ecx; call 0x61ff30; mov ecx,[eax+4]`). Терять там нечего:
        # оригинал ничего не возвращает. Это область `make regs` — не портить
        # чужой регистр, — и без этого условия сюда попадали 58 таких пар.
        theirs = regsmod.original_written(
            list(disassemble(binary, va, bounds[va])), va, bounds[va])
        if "eax" not in theirs:
            no_eax += 1
            continue
        # Читает ли вызывающий eax сразу после возврата. Живые регистры
        # считаются с инструкции ЗА `call`: до неё eax принадлежит вызванному.
        readers = []
        for site in sites:
            insn = analysis.insns.get(site)
            if insn is None:
                continue
            if "eax" in analysis.of(insn.end):
                readers.append(site)
        if readers:
            where = ", ".join(f"0x{s:08x}" for s in sorted(readers)[:4])
            more = "" if len(readers) <= 4 else f" и ещё {len(readers) - 4}"
            problems.append(
                f"  0x{va:08x} {symbol}: подмена объявлена void, "
                f"а вызывающий читает eax после возврата — {where}{more}")

    print(f"сверено подмен: {checked}, "
          f"тип возврата не разобран у {unknown_return}, "
          f"без прямых вызовов {no_direct_calls}, голых {naked}, "
          f"не возвращается {no_return}, "
          f"оригинал не пишет eax у {no_eax}")
    if not problems:
        print("подмен, теряющих возвращаемое значение, нет")
        return
    print()
    print("ПОТЕРЯННОЕ ВОЗВРАЩАЕМОЕ ЗНАЧЕНИЕ:")
    for line in problems:
        print(line)
    sys.exit(2)


def cmd_replies(args):
    """Ответ вызванной: оригинал читает его после `call`, а мы — нет.

    Смотри `nfsre/replies.py`. Заведена после музыки на титуле: `0x0082E510`
    сравнивал с порогом ответ не той вызванной, потому что ответ `0x0082FD50`
    был объявлен `void`.
    """
    con = _db(args)
    binary = Binary(_exe_path(args))
    bounds = {va: end for va, end in con.execute("SELECT va, end FROM func")}
    analysis = liveinmod.Analysis(binary, bounds)
    # Весь образ разобран разом: по подпроцессу objdump на каждое тело
    # прогон шёл больше получаса.
    order = sorted(analysis.insns)

    def disassemble(_binary, start: int, end: int) -> list:
        import bisect
        lo = bisect.bisect_left(order, start)
        hi = bisect.bisect_left(order, end)
        return [analysis.insns[va] for va in order[lo:hi]]
    never_returns = twinsmod.noreturn(con, binary)
    canon = twinsmod.canon(con, binary)
    baseline = repliesmod.load_baseline(REPLIES_BASELINE)

    asi = Path(args.asi) if getattr(args, "asi", None) else ASI
    bodies = widthmod.module_bodies(asi)
    starts, extent = callsmod.module_layout(bodies)
    paths = convsmod.sources(ROOT)
    ours_by_address = widthmod.replacements(paths)

    resolved: dict[str, list[str]] = {}
    clones: dict[str, list[str]] = {}
    for name in set(ours_by_address.values()):
        resolved[name] = abimod.find_symbol(bodies, name)
        chosen = set(resolved[name])
        clones[name] = [s for s in abimod.find_all_symbols(bodies, name)
                        if s not in chosen]
    covers: dict[str, list[int]] = {}
    for address, name in sorted(ours_by_address.items()):
        for symbol in resolved[name]:
            covers.setdefault(symbol, []).append(address)

    written: dict[int, bool] = {}

    def writes_eax(target: int) -> bool:
        if target not in written:
            end = bounds.get(target)
            if end is None or target in never_returns:
                written[target] = True
            else:
                body = list(disassemble(binary, target, end))
                written[target] = "eax" in regsmod.original_written(
                    body, target, end)
        return written[target]

    popped: dict[int, int | None] = {}

    def pops_of(target: int) -> int | None:
        if target not in popped:
            end = bounds.get(target)
            sizes = set()
            if end is not None:
                for insn in disassemble(binary, target, end):
                    if insn.mnem.startswith("ret"):
                        sizes.add(int(insn.ops, 0) if insn.ops else 0)
            popped[target] = sizes.pop() if len(sizes) == 1 else None
        return popped[target]

    echoed: dict[int, str | None] = {}

    def echoes(target: int) -> str | None:
        if target not in echoed:
            end = bounds.get(target)
            echoed[target] = None if end is None else repliesmod.echoes_input(
                list(disassemble(binary, target, end)), target, end, pops_of)
        return echoed[target]

    checked = no_symbol = no_bounds = 0
    fewer = echo = carried = 0
    unparsed: list[int] = []
    used: set[tuple[int, int]] = set()
    lost: list[str] = []
    garbage: list[str] = []
    fewer_list: list[str] = []
    for address, name in sorted(ours_by_address.items()):
        end = bounds.get(address)
        if end is None:
            no_bounds += 1
            continue
        symbols = resolved[name]
        if not symbols:
            no_symbol += 1
            continue
        checked += 1
        their_read: dict[int, int] = {}
        their_all: dict[int, int] = {}
        for insn in disassemble(binary, address, end):
            if insn.mnem != "call":
                continue
            target = callsmod._branch_target((insn.ops or "").strip())
            if target is None or target in never_returns:
                continue
            key = canon.get(target, target)
            their_all[key] = their_all.get(key, 0) + 1
            full = analysis.insns.get(insn.va)
            if full is not None and "eax" in analysis.of(full.end):
                # Пересылка в регистр, которого никто не читает, — ещё не
                # использование (0x007358EC: `mov ecx,eax` перед вызовом,
                # который кладёт в ecx своё).
                if repliesmod.answer_used(analysis, full.end):
                    their_read[key] = their_read.get(key, 0) + 1
                else:
                    carried += 1

        stream = list(bodies[symbols[0]])
        spans = [extent[symbols[0]]]
        for clone in clones[name]:
            if bodies.get(clone):
                stream.extend(bodies[clone])
                spans.append(extent[clone])
        # Помощники модуля, которые GCC не встроил, — на уровень вглубь.
        # `FieldOf` в settingcaption.cpp зовёт 0x00747AC0 за всех, и
        # читающие вызовы подмены 0x007B63A0 лежали вне её тела: оставались
        # только два встроенных, ответ которых выброшен и у оригинала.
        taken = {symbols[0], *clones[name]}
        for _va, mnem, ops in list(stream):
            if mnem != "call":
                continue
            target = repliesmod._branch(ops)
            helper = starts.get(target) if target is not None else None
            if helper is None or helper in taken or helper in covers \
                    or not bodies.get(helper):
                continue
            taken.add(helper)
            stream.extend(bodies[helper])
            spans.append(extent[helper])
        our_read: dict[int, int] = {}
        our_sure: dict[int, int] = {}
        our_all: dict[int, int] = {}
        at = {va: i for i, (va, _m, _o) in enumerate(stream)}
        for index, targets in repliesmod.our_sites(stream, starts, covers,
                                                   unparsed):
            keys = {canon.get(t, t) for t in targets}
            # Имя на нескольких адресах: берётся тот, кого зовёт оригинал.
            hit = [k for k in keys if k in their_all] or sorted(keys)
            key = hit[0]
            if key in never_returns:
                continue
            our_all[key] = our_all.get(key, 0) + 1
            how = repliesmod.reads_after(stream, index, spans, at,
                                         pops_of(key) or 0)
            if how != "none":
                our_read[key] = our_read.get(key, 0) + 1
            if how == "read":
                our_sure[key] = our_sure.get(key, 0) + 1

        for target in sorted(set(their_read) | set(our_sure)):
            pair = (address, target)
            if pair in baseline:
                used.add(pair)
                continue
            theirs_n = their_read.get(target, 0)
            ours_n = our_read.get(target, 0)
            if theirs_n and our_all.get(target) and not ours_n \
                    and writes_eax(target) and echoes(target):
                echo += 1
            elif theirs_n and our_all.get(target) and not ours_n \
                    and writes_eax(target):
                lost.append(f"  0x{address:08x} {name}: ответ 0x{target:08x} "
                            f"оригинал читает ({theirs_n} из "
                            f"{their_all[target]}), мы — нет "
                            f"(0 из {our_all[target]})")
            elif our_sure.get(target) and not theirs_n \
                    and not writes_eax(target):
                garbage.append(f"  0x{address:08x} {name}: читаем eax за "
                               f"0x{target:08x}, а она его не пишет "
                               f"({our_sure[target]} из {our_all[target]})")
            elif theirs_n and ours_n and ours_n < theirs_n \
                    and our_all.get(target, 0) >= their_all.get(target, 0):
                fewer += 1
                fewer_list.append(
                    f"  0x{address:08x} {name}: 0x{target:08x} "
                    f"оригинал читает {theirs_n} из {their_all[target]}, "
                    f"мы {ours_n} из {our_all[target]}")

    print(f"сверено подмен: {checked}, символа нет в модуле: {no_symbol}, "
          f"границ нет: {no_bounds}")
    print(f"читаем реже оригинала (не находка, число мест у сторон "
          f"разное по построению): {fewer}")
    print(f"вызванная отдаёт свой вход (this, указатель результата), "
          f"ответ держим сами: {echo}")
    print(f"ответ оригинала переслан в регистр, которого никто не читает: "
          f"{carried}")
    print(f"наших вызовов через регистр, не разобранных ни потоком, ни "
          f"линейно (долг): {len(unparsed)}")
    if getattr(args, "fewer", False):
        for line in fewer_list:
            print(line)
    for pair in sorted(baseline - used):
        print(f"  лишняя строка остатка: 0x{pair[0]:08x} 0x{pair[1]:08x}")
    if not lost and not garbage:
        print("потерянных и мнимых ответов вызванной нет")
        return
    if lost:
        print()
        print(f"ОТВЕТ ВЫЗВАННОЙ ПОТЕРЯН: {len(lost)}")
        for line in lost:
            print(line)
    if garbage:
        print()
        print(f"ЧИТАЕМ ОТВЕТ, КОТОРОГО НЕТ: {len(garbage)}")
        for line in garbage:
            print(line)
    sys.exit(2)


def cmd_convs(args):
    """Соглашение вызова по адресу: кто снимает стек, оригинал или мы.

    Смотри `nfsre/convs.py`. Число аргументов у вызова по адресу сверяет
    `make arity`, регистры — `make regs`, ответ — `make retval`, живость
    входа — `make livein`. Кто снимает стек, не сверял никто, и цена этому —
    крах 5 сентября 2026: `0x004AEFE0` кончается на `ret 0x4`, а
    `frontend/screenback.cpp` объявил его cdecl. Слово снималось дважды, и наш
    собственный `ret 0x4` уходил по аргументу вызывающего — `push 0xff`.
    """
    con = _db(args)
    binary = Binary(_exe_path(args))

    def bounds(address: int) -> int | None:
        row = con.execute("SELECT end FROM func WHERE va=?",
                          (address,)).fetchone()
        return row["end"] if row is not None else None

    baseline = convsmod.load_baseline(CONVS_BASELINE)
    paths = convsmod.sources(ROOT)
    foreign = convsmod.foreign_types(paths)
    functions = convsmod.declared_functions(paths)

    checked = 0
    unresolved = 0
    no_evidence = 0
    found: list[str] = []
    used: set[tuple[int, str]] = set()

    for path in paths:
        sites, missing = convsmod.sites(path, foreign,
                                        cppsrc.instantiations(ROOT / "src"),
                                        functions,
                                        cppsrc.replaced_bodies(ROOT / "src"))
        unresolved += missing
        for line, address, body in sites:
            end = bounds(address)
            if end is None:
                no_evidence += 1
                continue
            why = convsmod.mismatch(binary, address, end, body, bounds)
            if why is None:
                # Свидетельства нет там, где у цели нет своего `ret`: пустое
                # множество и совпадение выглядят одинаково, поэтому спросим
                # ещё раз, чтобы счётчик говорил правду.
                if not abimod.original_ret(binary, address, end, bounds):
                    no_evidence += 1
                else:
                    checked += 1
                continue
            checked += 1
            key = (address, str(path.relative_to(ROOT)))
            if key in baseline:
                used.add(key)
                continue
            found.append(f"  0x{address:08x} {path.relative_to(ROOT)}:{line}"
                         f" — {why}")

    print(f"сверено вызовов: {checked}, свидетельства нет у {no_evidence}, "
          f"подпись не разобрана у {unresolved}")
    stale = baseline - used
    for address, where in sorted(stale):
        print(f"  лишняя строка остатка: 0x{address:08x} {where}")
    if not found:
        print("расхождений соглашения у вызовов по адресу нет")
        return
    print(f"расхождений: {len(found)}")
    for line in sorted(set(found)):
        print(line)
    # Печатать находку и выходить нулём -- худший из ответов: `make checks`
    # пишет про такую проверку «чисто», и найденное расхождение неотличимо от
    # пустого дерева. Тем же кончались `make types` и `make polarity` до
    # 15 сентября 2026; диспетчер с тех пор чинит `args.fn(args) or 0`, но
    # команда обязана вернуть код сама. Остаток здесь пуст намеренно: слово
    # снимается либо дважды, либо ни разу.
    return 2


def cmd_slots(args):
    """Форма косвенного вызова через слот таблицы: оригинал против нашего.

    Смотри `nfsre/slots.py`. У такого вызова нет ни имени, ни адреса, и
    потому до него не достают ни `make decls` (спрашивает по имени), ни
    `make livein` (по адресу). Ошибиться в нём можно двумя способами —
    передать объект не тем путём и разыменовать таблицу не на ту глубину, —
    и обе ошибки молчат у всех двадцати пяти прочих проверок. Первая стоила
    краха 12 сентября 2026: `Restart_82ff80` звала слот `+0x28` объявленным
    `NFS_STDCALL` и объект не передавала вовсе, а за слотом стоит
    `0x0082B4A0`, чьё первое же чтение — `[ecx+0x10c]`.

    Сверяются наборы форм, а не позиции: порядок мест у двух компиляторов
    совпадать не обязан. Что разбор не осилил, печатается числами и делится
    по смыслу: непройденный поток, разошедшаяся структура косвенных и
    неопределённая форма лечатся разным.
    """
    asi = Path(args.asi) if getattr(args, "asi", None) else ASI
    if not asi.exists():
        sys.exit(f"Нет собранного модуля {asi}. Сначала: make view")

    con = _db(args)
    binary = Binary(_exe_path(args))
    bounds = {va: end for va, end in con.execute("SELECT va, end FROM func")}
    stream = {i.va: i for i in stream_text(binary)}
    bodies = boundsmod.module_bodies_intel(asi)
    symbols = abimod.module_symbols(asi)
    baseline = slotsmod.load_baseline(SLOTS_BASELINE)

    paths = liveinmod.sources(ROOT)
    replaced = liveinmod.replacements(paths)
    definitions = liveinmod.read_definitions(paths)

    def image_body(va):
        end = bounds.get(va)
        if end is None:
            return []
        out, address = [], va
        while address < end:
            i = stream.get(address)
            if i is None:
                break
            out.append((i.va, i.mnem, i.ops or ""))
            address = i.end
        return out

    module_at = {ins[0][0]: ins for ins in bodies.values() if ins}
    verdict: dict[tuple[str, int], bool] = {}

    def keeps_image(target):
        got = verdict.get(("o", target))
        if got is None:
            got = verdict[("o", target)] = slotsmod.keeps_ecx(image_body(target))
        return got

    def keeps_module(target):
        got = verdict.get(("n", target))
        if got is None:
            got = verdict[("n", target)] = slotsmod.keeps_ecx(
                module_at.get(target, []))
        return got

    flagged: list[tuple[int, str, Counter, Counter]] = []
    used: set[int] = set()
    # Долг до сих пор был только числом по видам; адреса нужны затем, чтобы
    # его можно было разбирать по одному месту, а не верить счётчику.
    owed: list[tuple[int, str, str]] = []
    want = getattr(args, "debt", "")

    def owe(va: int, name: str, reason: str) -> None:
        if want and (want == "*" or want in reason):
            owed.append((va, name, reason))

    withslots = noflow = nosym = drift = vague = unknown_conv = pairs = 0
    for va in sorted(replaced):
        name = replaced[va]
        theirs = image_body(va)
        if not theirs:
            continue
        theirslots = slotsmod.slot_calls(theirs)
        if not theirslots:
            continue
        withslots += 1
        if not slotsmod.flow_parsed(theirs):
            noflow += 1
            owe(va, name, "поток оригинала не разобран")
            continue
        full = re.sub(r"<.*", "", name)
        cands = (definitions.get(full)
                 or definitions.get(full.split("::")[-1]) or set())
        if len(cands) != 1:
            unknown_conv += 1
            owe(va, name, "соглашение не разобрано")
            continue
        takes = "ecx" in liveinmod.gives(next(iter(cands)))
        found = abimod.find_symbol(symbols, name)
        if not found:
            nosym += 1
            owe(va, name, "символа нет в модуле")
            continue
        ours: list[tuple[int, str, str]] = []
        for symbol in found:
            ours += bodies.get(symbol, [])
        ourslots = slotsmod.slot_calls(ours)
        if len(ourslots) != len(theirslots):
            drift += 1
            owe(va, name, f"структура косвенных расходится: "
                          f"{len(theirslots)} против {len(ourslots)}")
            continue
        if not slotsmod.flow_parsed(ours):
            noflow += 1
            owe(va, name, "поток нашего тела не разобран")
            continue
        theirshapes = slotsmod.shapes(theirs, theirslots, takes, keeps_image)
        ourshapes = slotsmod.shapes(ours, ourslots, takes, keeps_module)
        if "неизвестно" in theirshapes or "неизвестно" in ourshapes:
            vague += 1
            side = ("оригинал" if "неизвестно" in theirshapes else "наше")
            owe(va, name, f"форма не определена: {side}")
            continue
        pairs += 1
        if Counter(theirshapes) == Counter(ourshapes):
            continue
        if va in baseline:
            used.add(va)
            continue
        flagged.append((va, name, Counter(theirshapes), Counter(ourshapes)))

    print(f"подмен с вызовом через слот: {withslots}; из них сверено: {pairs}")
    print(f"не сверено: поток не разобран {noflow}; структура косвенных "
          f"расходится {drift}; форма не определена {vague}; "
          f"соглашение не разобрано {unknown_conv}; символа нет {nosym}")
    for address in sorted(baseline - used):
        print(f"  лишняя строка остатка: 0x{address:08x}")
    if owed:
        print()
        print(f"долг с причиной «{want}»: {len(owed)} тел")
        for va, oname, reason in owed:
            print(f"  0x{va:08x} {oname}  --  {reason}")
        print()
    if not flagged:
        print("расхождений формы вызова через слот нет")
        return 0

    def say(counter):
        return ", ".join(f"{k}×{v}" for k, v in sorted(counter.items()))

    print(f"тел, где форма вызова через слот расходится: {len(flagged)}")
    for va, name, theirs, ours in flagged:
        print(f"  0x{va:08x} {name}")
        print(f"      оригинал: {say(theirs)}")
        print(f"      у нас:    {say(ours)}")
    return 2


def cmd_width(args):
    """Ширина ответа: что оригинал оставляет в st(0), и что оставляем мы.

    Смотри `nfsre/width.py`. Правило записано в docs/CHECKS.md с 4 сентября и до
    сих пор проверялось глазами: функция, чей оригинал кончается арифметикой
    сопроцессора прямо перед `ret`, отдаёт восемьдесят бит, а объявленная
    `float` подмена ставит перед возвратом `fstp`/`fld` и округляет ответ,
    которого оригинал не округлял. Молчат все двадцать две механические
    проверки: расходятся младшие биты.
    """
    con = _db(args)
    binary = Binary(_exe_path(args))
    bounds = {va: end for va, end in con.execute("SELECT va, end FROM func")}
    baseline = widthmod.load_baseline(WIDTH_BASELINE)

    asi = Path(args.asi) if getattr(args, "asi", None) else ASI
    bodies = widthmod.module_bodies(asi)
    # Обе стороны читаются одним и тем же вопросом к ячейке: адрес игры
    # разрешает образ, адрес модуля -- его собственные данные.
    from_module = widthmod.module_reader(asi)

    def cell(address: int) -> int | None:
        word = binary.u32(address)
        return from_module(address) if word is None else word

    paths = convsmod.sources(ROOT)
    ours_by_address = widthmod.replacements(paths)

    checked = 0
    no_symbol = 0
    silent_ours = 0
    silent_theirs = 0
    no_bounds = 0
    found: list[tuple[int, str, str, str]] = []
    used: set[int] = set()

    # Одно имя стои́т на многих адресах (близнецы MSVC инстанцировали шаблон
    # заново в каждой единице трансляции): поиск символа идёт раз на имя, а
    # не раз на подмену -- иначе проход по 36 000 подмен против 24 000
    # символов уходит за десять минут.
    resolved: dict[str, list[str]] = {}

    for address, name in sorted(ours_by_address.items()):
        end = bounds.get(address)
        if end is None:
            no_bounds += 1
            continue
        if name not in resolved:
            resolved[name] = abimod.find_symbol(bodies, name)
        symbols = resolved[name]
        if not symbols:
            no_symbol += 1
            continue
        # Одно имя может стоять на нескольких адресах (близнецы MSVC): тело
        # у них одно, вопрос про каждый оригинал свой.
        mine = widthmod.ours(bodies[symbols[0]], cell)
        if mine is None:
            silent_ours += 1
            continue
        theirs = widthmod.theirs(binary, address, end)
        if theirs is None:
            silent_theirs += 1
            continue
        checked += 1
        if mine == theirs:
            continue
        if address in baseline:
            used.add(address)
            continue
        found.append((address, name, theirs, mine))

    print(f"сверено подмен: {checked}, символа нет в модуле у {no_symbol}, "
          f"границ нет у {no_bounds}")
    print(f"про ответ нечего сказать: у нас {silent_ours}, "
          f"у оригинала {silent_theirs}")
    for address in sorted(baseline - used):
        print(f"  лишняя строка остатка: 0x{address:08x}")
    if not found:
        print("расхождений ширины ответа нет")
        return 0
    print(f"расхождений: {len(found)}")
    texts = [strip_comments(path.read_text(errors="ignore")) for path in paths]
    for address, name, theirs, mine in found:
        callers = widthmod.count_calls(texts, name)
        note = ("правка локальна" if callers == 0
                else f"вызовов по имени в дереве: {callers}")
        print(f"  0x{address:08x} {name}: оригинал {theirs}, мы {mine}"
              f"  ({note})")
    # 21 сентября 2026: до этой строки команда печатала находку и выходила
    # нулём, то есть `make width` не могла упасть ни при каком содержимом
    # дерева -- ровно тот же дефект, который 15 сентября разбирали у
    # `make types`. Там его чинил диспетчер (`args.fn(args) or 0`), но
    # диспетчеру нечего возвращать, пока сама команда молчит.
    return 2


def cmd_guards(args):
    """Отказ на нулевом аргументе: сторожит оригинал, сторожим ли мы.

    Смотри `nfsre/guards.py`. Расходится здесь только достижимость, поэтому
    класса не видит ни одна из двадцати четырёх предыдущих проверок: операнд
    `ret`, адреса, регистры, ответ и границы записи сходятся у обеих сторон.
    """
    con = _db(args)
    binary = Binary(_exe_path(args))
    bounds = {va: end for va, end in con.execute("SELECT va, end FROM func")}

    asi = Path(args.asi) if getattr(args, "asi", None) else ASI
    bodies = widthmod.module_bodies(asi)
    baseline = guardsmod.load_baseline(GUARDS_BASELINE)

    paths = convsmod.sources(ROOT)
    ours_by_address = widthmod.replacements(paths)

    resolved: dict[str, list[str]] = {}
    for name in set(ours_by_address.values()):
        resolved[name] = abimod.find_symbol(bodies, name)

    guarded = checked = no_symbol = no_bounds = 0
    untouched = unparsed = quenched = 0
    found: list[tuple[int, str, int]] = []

    for address, name in sorted(ours_by_address.items()):
        end = bounds.get(address)
        if end is None:
            no_bounds += 1
            continue
        try:
            theirs = disassemble(binary, address, end)
        except Exception:
            no_bounds += 1
            continue
        arg = guardsmod.theirs([(i.va, i.mnem, i.ops) for i in theirs])
        if arg is None:
            continue
        guarded += 1
        symbols = resolved[name]
        if not symbols:
            no_symbol += 1
            continue
        checked += 1
        verdict = guardsmod.ours(bodies[symbols[0]], arg)
        if verdict == "untouched":
            untouched += 1
        elif verdict == "unparsed":
            unparsed += 1
        elif verdict == "bare":
            if address in baseline:
                quenched += 1
            else:
                found.append((address, name, arg))

    print(f"оригиналов со сторожем на ноль: {guarded}, "
          f"сверено подмен: {checked}, символа нет в модуле у {no_symbol}, "
          f"границ нет у {no_bounds}")
    print(f"аргумента не разыменовывают: {untouched}, "
          f"не разобрано: {unparsed}, гашено остатком: {quenched}")
    if not found:
        print("подмен, потерявших отказ на нулевом аргументе, нет")
        return 0
    print()
    print("ПОТЕРЯН ОТКАЗ НА НУЛЕВОМ АРГУМЕНТЕ:")
    limit = args.limit or len(found)
    for address, name, arg in found[:limit]:
        print(f"  0x{address:08x} {name}: оригинал отказывает при нулевом "
              f"аргументе {arg}, наша подмена его разыменовывает")
    if len(found) > limit:
        print(f"  … и ещё {len(found) - limit}")
    return 2


def cmd_derefs(args):
    """Глубина обращения к глобали: слово у оригинала, адрес у нас.

    Смотри `nfsre/derefs.py`. Класс Tollbooth: адрес один и тот же при обоих
    прочтениях, и прочие проверки молчат по построению.
    """
    con = _db(args)
    binary = Binary(_exe_path(args))
    bounds = {va: end for va, end in con.execute("SELECT va, end FROM func")}
    baseline = derefsmod.load_baseline(DEREFS_BASELINE)

    asi = Path(args.asi) if getattr(args, "asi", None) else ASI
    bodies = widthmod.module_bodies(asi)
    paths = convsmod.sources(ROOT)
    ours_by_address = widthmod.replacements(paths)

    datas = []
    for sec in binary.sections:
        if not sec.executable:
            datas.append(binary.read(sec.va, min(sec.vsize, sec.raw_size))
                         or b"")
    taken = derefsmod.image_taken(
        ((i.mnem, i.ops) for i in stream_text(binary)), datas)

    registered: set[str] = set()
    resolved: dict[str, list[str]] = {}
    for name in set(ours_by_address.values()):
        resolved[name] = abimod.find_symbol(bodies, name)
        registered.update(resolved[name])
    by_start = {ins[0][0]: sym for sym, ins in bodies.items() if ins}

    def ours(sym, depth=2, seen=None):
        seen = seen if seen is not None else set()
        if sym in seen:
            return []
        seen.add(sym)
        out = []
        callees = []
        for va, mnem, ops in bodies[sym]:
            out.append((va, mnem, ops))
            if depth and mnem in ("call", "jmp") and ops:
                head = ops.split()[0]
                if re.fullmatch(r"(?:0x)?[0-9a-f]+", head):
                    t = by_start.get(int(head, 16))
                    if t is not None and t not in registered:
                        callees.append(t)
        # Помощник идёт своим отрезком за телом, а не посреди него: состояние
        # регистров считается по потоку управления, и `call` в него не ведёт.
        for t in callees:
            out += ours(t, depth - 1, seen)
        return out

    checked = no_symbol = no_bounds = quenched = 0
    missing: list[tuple[int, int, str]] = []
    extra: list[tuple[int, int, str]] = []
    for address, name in sorted(ours_by_address.items()):
        end = bounds.get(address)
        if end is None:
            no_bounds += 1
            continue
        try:
            their_insns = list(disassemble(binary, address, end))
        except Exception:
            no_bounds += 1
            continue
        theirs = [(i.mnem, i.ops) for i in their_insns]
        their_words = derefsmod.words_read(theirs)
        their_escapes = derefsmod.escapes(
            theirs, [i.va for i in their_insns])
        if not their_words and not their_escapes:
            continue
        symbols = resolved[name]
        if not symbols:
            no_symbol += 1
            continue
        checked += 1
        flat = ours(symbols[0])
        body = [(mnem, ops) for _, mnem, ops in flat]
        our_escapes, our_reads = derefsmod.flow(
            body, [va for va, _, _ in flat])
        our_words = derefsmod.words_read(body)
        our_any = set()
        for _, ops in body:
            for c in re.findall(r"0x([0-9a-f]+)", ops):
                our_any.add(int(c, 16))
        for a in sorted((their_words - their_escapes) & our_escapes):
            # Адрес, отданный своему помощнику и разыменованный там через
            # регистр (`[esi]` при `esi == A`), — то же чтение слова.
            if a in taken or a in our_words or a in our_reads:
                continue
            if (address, a) in baseline:
                quenched += 1
                continue
            missing.append((address, a, name))
        for a in sorted(their_escapes - their_words):
            if a in our_words and a not in our_escapes and a not in {
                    x for x in our_any if x not in our_words}:
                if (address, a) in baseline:
                    quenched += 1
                    continue
                extra.append((address, a, name))

    print(f"подмен с глобалями .data: {checked}, символа нет в модуле у "
          f"{no_symbol}, границ нет у {no_bounds}, гашено остатком: "
          f"{quenched}")
    if not missing and not extra:
        print("расхождений в глубине обращения к глобалям нет")
        return 0
    for title, found in (
            ("НЕ ХВАТАЕТ РАЗЫМЕНОВАНИЯ (оригинал читает слово, мы отдаём "
             "адрес):", missing),
            ("ЛИШНЕЕ РАЗЫМЕНОВАНИЕ (оригинал отдаёт адрес, мы читаем "
             "слово):", extra)):
        if found:
            print()
            print(title)
            for address, a, name in found:
                print(f"  0x{address:08x} 0x{a:08x} {name}")
    return 2


def cmd_answers(args):
    """Полярность ответа вызванной функции: какая ветвь достаётся её нулю.

    Смотри `nfsre/answers.py`. Расходится здесь только достижимость чужого
    исхода, и класса не видит ни одна из двадцати семи предыдущих: `polarity`
    сравнивает выражение, уходящее вызывающему, а у тела `void` его нет;
    `guards` спрашивает про нулевой аргумент, а не про чужой ответ; `calls`
    видит, что вызов сделан, и не спрашивает, как прочтён его ответ.
    """
    con = _db(args)
    binary = Binary(_exe_path(args))
    bounds = {va: end for va, end in con.execute("SELECT va, end FROM func")}
    baseline = answersmod.load_baseline(ANSWERS_BASELINE)

    asi = Path(args.asi) if getattr(args, "asi", None) else ASI
    bodies = widthmod.module_bodies(asi)

    paths = convsmod.sources(ROOT)
    ours_by_address = widthmod.replacements(paths)

    resolved: dict[str, list[str]] = {}
    for name in set(ours_by_address.values()):
        resolved[name] = abimod.find_symbol(bodies, name)

    reasons: Counter[str] = Counter()
    # Долг проверки до сих пор был только числом по причинам; адреса
    # нужны затем, чтобы его можно было разбирать по одному месту.
    owed: list[tuple[int, str, int, str]] = []
    # Вызов подмены по имени: в модуле это `call` внутрь нас, и без перевода
    # обратно на адрес игры девять десятых мест уходило в долг.
    aliases = answersmod.replacement_starts(bodies, resolved, ours_by_address)
    # Вызов цели, вынесенный в наш хелпер: обёртка стои́т за свою цель.
    aliases.update(answersmod.wrapper_starts(bodies, aliases))
    # Помощник своего файла, который GCC не сложил: его места принадлежат
    # телу-потребителю, потому что у оригинала они написаны внутри него.
    by_start = answersmod.bodies_by_start(bodies)
    expandable = set(aliases)

    sites = checked = unparsed = no_symbol = no_bounds = quenched = 0
    merged = ours_only = 0
    bodies_with_sites = 0
    found: list[tuple[int, str, int, str, str, str, str]] = []

    for address, name in sorted(ours_by_address.items()):
        end = bounds.get(address)
        if end is None:
            no_bounds += 1
            continue
        try:
            theirs = disassemble(binary, address, end)
        except Exception:
            no_bounds += 1
            continue
        their_insns = [(i.va, i.mnem, i.ops) for i in theirs]
        their_sites = answersmod.verdicts(
            their_insns,
            answersmod.call_targets(their_insns,
                                    callsmod._reaching(their_insns)))
        if not their_sites:
            continue
        bodies_with_sites += 1
        sites += len(their_sites)

        symbols = resolved[name]
        if not symbols:
            no_symbol += len(their_sites)
            continue
        our_insns = answersmod.expand_helpers(bodies[symbols[0]], by_start,
                                              expandable)
        our_calls = answersmod.call_targets(
            our_insns, callsmod._reaching(our_insns), aliases)
        our_sites = answersmod.verdicts(our_insns, our_calls)

        sink: list[tuple[int, str]] = []
        hits, ok, tail, short, more, why = answersmod.compare(
            their_sites, our_sites, set(our_calls.values()), sink)
        if args.debt:
            for target, reason in sink:
                if args.debt == "*" or args.debt in reason:
                    owed.append((address, name, target, reason))
        checked += ok
        merged += tail
        unparsed += short
        ours_only += more
        reasons.update(why)
        for target, tz, tn, oz, on in hits:
            if (address, target) in baseline:
                quenched += 1
                continue
            found.append((address, name, target, tz, tn, oz, on))

    print(f"тел с разобранной проверкой чужого ответа: {bodies_with_sites}, "
          f"мест у оригинала: {sites}, сверено: {checked}")
    print(f"сошлись общим хвостом (различать нечем): {merged}, "
          f"мест у нас сверх оригинала: {ours_only}")
    print(f"не разобрано: {unparsed}, символа нет в модуле у {no_symbol}, "
          f"границ нет у {no_bounds} тел, гашено остатком: {quenched}")
    if owed:
        print()
        print(f"долг с причиной «{args.debt}»: {len(owed)} мест")
        for address, name, target, reason in owed:
            print(f"  0x{address:08x} {name} -> 0x{target:08x}  {reason}")
        print()
    if reasons:
        print("долг разбора по причинам:")
        for reason, count in reasons.most_common(12):
            print(f"  {count:6d}  {reason}")
    if not found:
        print("перевёрнутой полярности чужого ответа нет")
        return 0
    print()
    print("ПЕРЕВЁРНУТАЯ ПОЛЯРНОСТЬ ОТВЕТА ВЫЗВАННОЙ ФУНКЦИИ:")
    limit = args.limit or len(found)
    for address, name, target, tz, tn, oz, on in found[:limit]:
        print(f"  0x{address:08x} {name}")
        print(f"      зовёт 0x{target:08x}: у оригинала ноль -> {tz}, "
              f"не ноль -> {tn}")
        print(f"      у нас ноль -> {oz}, не ноль -> {on}")
    if len(found) > limit:
        print(f"  … и ещё {len(found) - limit}")
    return 2


def cmd_calls(args):
    """Структура вызовов: кого зовёт оригинал и кого зовём мы.

    Смотри `nfsre/calls.py`. Проверка не про корректность: подмена, считающая
    своим кодом то, что оригинал считал вызовом помощника, отвечает верно, и
    молчат на ней все двадцать три предыдущие по праву. Она про расхождение,
    которое растёт молча — MSVC разворачивал таблицу в сотню вызовов, GCC
    инлайнит, — и её дело в том, чтобы партия показала свой прирост в тот же
    день, а не через полгода на полном покрытии.
    """
    con = _db(args)
    binary = Binary(_exe_path(args))
    bounds = {va: end for va, end in con.execute("SELECT va, end FROM func")}
    baseline = callsmod.load_baseline(CALLS_BASELINE)
    mark = callsmod.load_mark(CALLS_BASELINE)

    asi = Path(args.asi) if getattr(args, "asi", None) else ASI
    bodies = widthmod.module_bodies(asi)
    starts, extent = callsmod.module_layout(bodies)

    # Копия и переходник: MSVC 7.1 инстанцировал шаблоны заново в каждой
    # единице трансляции и одинаковые тела не свёл, а компоновщик при
    # инкрементальной сборке ставил переходники из одного `E9 rel32`. Какую из
    # копий зовёт оригинал и какую наша подмена — решил случай раскладки:
    # `BuildRewardRows_7b4f60` у оригинала идёт через переходник 0x00652ad0, у
    # нас прямо в 0x007c66d0, и без приведения это 29 мнимых расхождений в
    # одном теле. Отображение то же, которым пользуется `make polarity`.
    canon = twinsmod.canon(con, binary)
    # Пункт 2: наш прямой вызов несёт адрес из `NFS_BIND_CODE`, а оригинал
    # зовёт любую из байт-копий того же тела. Адреса-близнецы одного имени
    # сводятся к наименьшему ТОЛЬКО в пространстве сравнения множеств ниже;
    # `covers` и `outgoing` остаются в своих адресах — грубое сведение всего
    # `canon` разваливало списки covers и удваивало прирост (4810 -> 5457,
    # 1 октября 2026).
    homes = twin_homes()

    def _home(addr: int) -> int:
        return homes.get(addr, addr)

    # Свёрнутое звено: MSVC держал обёртку отдельным телом, мы зовём её цель
    # напрямую. Пара находится по образу — по тому, кого зовёт сама обёртка.
    reach = callsmod.outgoing(con, canon)
    reach = {_home(k): {_home(x) for x in v} for k, v in reach.items()}

    paths = convsmod.sources(ROOT)
    ours_by_address = widthmod.replacements(paths)

    # Поиск символа идёт раз на имя, а не раз на подмену: одно имя стои́т на
    # многих адресах, и проход по 36 000 подмен против 24 000 символов иначе
    # уходит за десять минут. То же, что у `width`.
    resolved: dict[str, list[str]] = {}
    # Клоны того же имени. GCC выносит часть тела в `.part`/`.cold`, и тогда
    # сам символ — пролог и переход туда, а все вызовы лежат в клоне. Читать
    # надо оба отрезка разом: иначе `Prime_8283ff` выглядит телом без единого
    # вызова там, где оригинал зовёт `0x00827acf` четыре раза.
    clones: dict[str, list[str]] = {}
    for name in set(ours_by_address.values()):
        resolved[name] = abimod.find_symbol(bodies, name)
        chosen = set(resolved[name])
        clones[name] = [s for s in abimod.find_all_symbols(bodies, name)
                        if s not in chosen]

    # Символ модуля -> адреса игры, которые он подменяет. Их бывает несколько:
    # близнецов MSVC у нас подменяет одно тело.
    covers: dict[str, list[int]] = {}
    for address, name in sorted(ours_by_address.items()):
        for symbol in resolved[name]:
            covers.setdefault(symbol, []).append(canon.get(address, address))

    known = set(bounds)
    checked = no_symbol = no_bounds = agreed = 0
    by_name = 0
    folded = 0
    through_thunk = 0
    inlined_helpers = 0
    runtime_calls = runtime_bodies = 0
    miss_calls = miss_bodies = 0
    extra_calls = extra_bodies = 0
    helper_calls = helper_bodies = 0
    indirect_bodies = 0
    quenched = 0
    used: set[tuple[int, str]] = set()
    found: list[tuple[int, int, str, list[str]]] = []

    for address, name in sorted(ours_by_address.items()):
        # Подменённый адрес бывает переходником: `0x0042e540` — это пять байт
        # `jmp 0x0042c990`. Тело, которое мы для него написали, бывает двух
        # видов, и оба законны: перебросом (`msvc/relay.cpp`, двести с лишним
        # штук — тогда сходится сам переходник) и телом цели (тогда сходится
        # она). Спрашиваются обе стороны, и берётся сошедшаяся; выбирать одну
        # наперёд нельзя — каждый выбор даёт полтысячи расхождений из ничего
        # на той половине, которая написана иначе.
        end = bounds.get(address)
        if end is None:
            no_bounds += 1
            continue
        symbols = resolved[name]
        if not symbols:
            no_symbol += 1
            continue
        checked += 1
        raw_theirs, their_indirect = callsmod.theirs(
            binary, address, end, disassemble)
        stream = list(bodies[symbols[0]])
        spans = [extent[symbols[0]]]
        own: set[int] = set()
        for clone in clones[name]:
            if not bodies.get(clone):
                continue
            stream.extend(bodies[clone])
            spans.append(extent[clone])
            own.add(bodies[clone][0][0])
        # Помощник, названный адресом своего же тела (`Arith_60e9d0`,
        # `GetNoTable_60e9d0` рядом с `Execute_60e9d0`), — кусок этого тела,
        # вынесенный в отдельную функцию, а не рекурсия. Без этого суффикс
        # приводил его к адресу самого тела: вызовы внутри помощника пропадали
        # («не зовём 0x0060c200 x6»), а на их месте стоял вызов себя («зовём
        # 0x0060e9d0 x13») — 27 сентября 2026 так выглядел почти весь прирост
        # рубежа. Читается как клон: его вызовы — вызовы тела.
        roots = [symbols[0]] + [c for c in clones[name] if bodies.get(c)]
        pending = list(roots)
        seen_helpers = set(pending)
        edges: dict[str, Counter[str]] = {}
        order: list[str] = []
        while pending:
            # Переходники `preserve.h` зовут тело через регистр: `mov
            # $ArithBody_60c200,%eax; call *%eax`. Такой вызов — тот же
            # помощник, и число в регистре проносится как у `ours`.
            body = pending.pop()
            edges[body] = Counter()
            loaded: dict[str, int] = {}
            for _va, mnem, ops in bodies[body]:
                if mnem not in ("call", "jmp"):
                    callsmod._immediate(mnem, ops, loaded)
                    continue
                target = callsmod._branch_target(ops)
                if target is None:
                    target = loaded.get(ops.strip().lstrip("*%"))
                    if target is None:
                        target = loaded.get(ops.strip())
                helper = starts.get(target) if target is not None else None
                if (helper is None or helper in roots
                        or helper in covers or not bodies.get(helper)
                        or callsmod.tagged_address(helper, known) != address):
                    continue
                edges[body][helper] += 1
                if helper not in seen_helpers:
                    seen_helpers.add(helper)
                    pending.append(helper)
                    order.append(helper)
        # Помощник читается столько раз, сколько мест его зовёт: у оригинала
        # каждое место — свой вставленный кусок со своими вызовами. Один раз
        # на пять мест давал у `Execute_60e9d0` «не зовём 0x0060c200 x5».
        weight = Counter({root: 1 for root in roots})
        for _round in range(len(order) + 1):
            fresh = Counter({root: 1 for root in roots})
            for body, refs in edges.items():
                for helper, times in refs.items():
                    fresh[helper] += weight[body] * times
            if fresh == weight:
                break
            weight = fresh
        for helper in order:
            for _copy in range(min(weight[helper], 256)):
                stream.extend(bodies[helper])
            spans.append(extent[helper])
            own.add(bodies[helper][0][0])
            inlined_helpers += 1
        raw_ours, our_syms, our_indirect, our_choices = callsmod.ours(
            stream, spans, starts, frozenset(own))
        their_calls = Counter({_home(canon.get(a, a)): n
                               for a, n in raw_theirs.items()})
        our_game = Counter({_home(canon.get(a, a)): n
                            for a, n in raw_ours.items()})

        # Символ, стоящий на нескольких адресах, засчитывается тому из них,
        # которого оригиналу не хватает: выбор делается здесь, где видны обе
        # стороны, а не внутри разбора нашего тела.
        game = Counter(our_game)
        helpers: Counter[str] = Counter()
        runtime: Counter[str] = Counter()
        for symbol, times in sorted(our_syms.items()):
            # CFG-альтернативы — разные цели одного слитого места вызова,
            # а не разные адреса одного имени. У PlayMovie_525c20 общий
            # call edx достижим с QueuePush и с QueueSwitch; обе цели
            # должны остаться в статической структуре вызовов.
            if symbol in our_choices:
                for target in our_choices[symbol]:
                    game[_home(target)] += times
                continue
            candidates = covers.get(symbol)
            if not candidates:
                # Тело, названное по адресу игры, — восстановленный оригинал
                # того же адреса, и вызов к нему тот же самый, только записан
                # по имени. Суффикс проверяется по базе, а не принимается на
                # веру.
                tagged = callsmod.tagged_address(symbol, known)
                if tagged is not None:
                    game[_home(canon.get(tagged, tagged))] += times
                    by_name += times
                    continue
                bare = symbol.split("(")[0].split("[clone")[0].strip()
                if bare in callsmod.RUNTIME:
                    runtime[bare] += times
                    continue
                helpers[symbol] += times
                continue
            for _ in range(times):
                hit = next((a for a in candidates
                            if their_calls.get(_home(a), 0)
                            > game.get(_home(a), 0)), candidates[0])
                game[_home(hit)] += 1

        missing = their_calls - game
        extra = game - their_calls
        folded += callsmod.fold_links(missing, extra, reach)

        origin = canon.get(address, address)
        if (missing or extra) and origin != address and origin in bounds:
            alt_raw, alt_indirect = callsmod.theirs(
                binary, origin, bounds[origin], disassemble)
            alt = Counter({_home(canon.get(a, a)): n
                           for a, n in alt_raw.items()})
            alt_missing = alt - game
            alt_extra = game - alt
            callsmod.fold_links(alt_missing, alt_extra, reach)
            if (sum(alt_missing.values()) + sum(alt_extra.values())
                    < sum(missing.values()) + sum(extra.values())):
                missing, extra = alt_missing, alt_extra
                their_calls, their_indirect = alt, alt_indirect
                through_thunk += 1
        gap = our_indirect - their_indirect

        notes: list[str] = []
        for target, times in sorted(missing.items()):
            if callsmod.token(target) in baseline.get(address, ()):
                used.add((address, callsmod.token(target)))
                quenched += times
                continue
            notes.append(f"не зовём 0x{target:08x}"
                         + (f" x{times}" if times > 1 else ""))
            miss_calls += times
        for target, times in sorted(extra.items()):
            if callsmod.token(target) in baseline.get(address, ()):
                used.add((address, callsmod.token(target)))
                quenched += times
                continue
            notes.append(f"зовём 0x{target:08x}"
                         + (f" x{times}" if times > 1 else ""))
            extra_calls += times
        for symbol, times in sorted(helpers.items()):
            if "helper" in baseline.get(address, ()):
                used.add((address, "helper"))
                quenched += times
                continue
            notes.append(f"помощник {symbol}"
                         + (f" x{times}" if times > 1 else ""))
            helper_calls += times
        for symbol, times in sorted(runtime.items()):
            if "runtime" in baseline.get(address, ()):
                used.add((address, "runtime"))
                quenched += times
                continue
            notes.append(f"рантайм {symbol}"
                         + (f" x{times}" if times > 1 else ""))
            runtime_calls += times
        if gap and "indirect" not in baseline.get(address, ()):
            notes.append(f"косвенных у нас {our_indirect}, "
                         f"у оригинала {their_indirect}")
        elif gap:
            used.add((address, "indirect"))
            quenched += 1
            gap = 0

        if not notes:
            agreed += 1
            continue
        if any(n.startswith("не зовём") for n in notes):
            miss_bodies += 1
        if any(n.startswith("зовём") for n in notes):
            extra_bodies += 1
        if any(n.startswith("помощник") for n in notes):
            helper_bodies += 1
        if any(n.startswith("рантайм") for n in notes):
            runtime_bodies += 1
        if gap:
            indirect_bodies += 1
        weight = sum(missing.values()) + sum(extra.values()) + abs(gap)
        found.append((weight, address, name, notes))

    print(f"сверено подмен: {checked}, символа нет в модуле: {no_symbol}, "
          f"границ нет: {no_bounds}")
    print(f"вызовы совпали полностью: {agreed}")
    print(f"мы не зовём того, что зовёт он: {miss_calls} вызовов "
          f"в {miss_bodies} телах")
    print(f"мы зовём то, чего он не зовёт: {extra_calls} вызовов "
          f"в {extra_bodies} телах")
    print(f"наш помощник без соответствия у оригинала: {helper_calls} вызовов "
          f"в {helper_bodies} телах")
    print(f"цикл, свёрнутый в вызов рантайма: {runtime_calls} вызовов "
          f"в {runtime_bodies} телах")
    print(f"вызов по имени, приведённый к адресу: {by_name}")
    print(f"свёрнутое звено (обёртка вместо её цели): {folded}")
    print(f"подменён переходник, сверено с его целью: {through_thunk}")
    print(f"помощник по адресу своего тела, прочитан как его часть: "
          f"{inlined_helpers}")
    print(f"разошлось число косвенных вызовов: {indirect_bodies} тел")
    if quenched:
        print(f"гашено остатком: {quenched}")
    for address, tag in sorted(
            {k for k in
             {(a, t) for a, ts in baseline.items() for t in ts} - used}):
        print(f"  лишняя строка остатка: 0x{address:08x} {tag}")

    if not found:
        print("расхождений в структуре вызовов нет")
        return
    if mark is not None and len(found) > mark:
        grown = len(found) - mark
    else:
        grown = 0
    limit = getattr(args, "limit", None)
    limit = 40 if limit is None else limit
    found.sort(reverse=True)
    # `--only` режет список по классу заметки. Разбирать класс по общему
    # списку нельзя: он отсортирован по весу, и семьдесят пять вызовов
    # рантайма рассыпаны по всей его длине среди тел с сотней расхождений.
    only = getattr(args, "only", None)
    if only:
        found = [f for f in found if any(n.startswith(only) for n in f[3])]
        if not found:
            print(f"тел класса «{only}» нет")
            return
        limit = 0
    shown = found if limit <= 0 else found[:limit]
    print(f"тел с расхождением: {len(found)}"
          + (f", крупнейшие {len(shown)}:" if len(shown) < len(found) else ":"))
    # При `--limit 0` печатается всё: заметки тоже, иначе разбор класса идёт
    # по обрезанному тексту и половина причин не видна.
    cap = len(found) if limit <= 0 else 6
    for _weight, address, name, notes in shown:
        print(f"  0x{address:08x} {name}: " + "; ".join(notes[:cap])
              + (" …" if len(notes) > cap else ""))
    if mark is None:
        return
    if grown:
        print()
        print(f"РУБЕЖ ПРОЙДЕН: тел с расхождением {len(found)} против "
              f"записанных {mark} — прирост {grown}. Разобрать новые тела и "
              f"поправить строку «рубеж» в {CALLS_BASELINE.name}.")
        sys.exit(2)
    if len(found) < mark:
        print()
        print(f"рубеж можно опустить: тел с расхождением {len(found)} "
              f"против записанных {mark}")


def cmd_arity(args):
    """Число аргументов у вызова по адресу: наше объявление против оригинала.

    Смотри `nfsre/arity.py`: соглашение у `CodeAt<...>(адрес)` сверяет
    `make livein`, регистры — `make regs`, ответ — `make retval`, а числа
    аргументов не сверял никто. Оригинал говорит его операндом `ret`, а у
    cdecl — уборкой стека у своих вызывающих.
    """
    con = _db(args)
    binary = Binary(_exe_path(args))
    bounds = {va: end for va, end in con.execute("SELECT va, end FROM func")}
    baseline = aritymod.load_baseline(ARITY_BASELINE)

    calls: dict[int, list[int]] = {}
    for src, dst in con.execute(
            "SELECT src, dst FROM xref WHERE kind = 'call'"):
        calls.setdefault(dst, []).append(src)
    # Один проход по .text на всю проверку: свой objdump на каждый отрезок
    # уводил её за десять минут без единой строки вывода.
    insns = {i.va: i for i in stream_text(binary)}

    # Обёртки над голым `jmp` объявлены по операнду `ret` цели, а не по числу
    # слов, которые цель читает: стек проходит сквозь них нетронутым. Спросить
    # об этом можно только модуль -- в исходнике вид тот же.
    relays = aritymod.tail_jump_targets(
        Path(args.asi) if getattr(args, "asi", None) else ASI)

    paths = aritymod.sources(ROOT)
    sites, unresolved = aritymod.declared_sites(paths, ROOT)

    short = 0
    long_ = 0
    problems: list[str] = []
    checked = 0
    no_evidence = 0
    unparsed_signature = 0
    variadic = 0
    why_none: Counter[str] = Counter()
    unfollowed: list[int] = []
    seen: set[tuple[int, int]] = set()
    passthrough: dict[int, set[str]] = {}
    for va, signature, where, line in sites:
        ours = aritymod.stack_args(signature, where)
        if ours == aritymod.VARIADIC:
            variadic += 1
            continue
        if ours is None:
            unparsed_signature += 1
            continue
        end = bounds.get(va)
        theirs = None
        source = ""
        if end is not None:
            byret = aritymod.from_ret(binary, va, end, insns)
            if byret:
                theirs, source = byret, "операнд `ret`"
        exact = theirs is not None
        if theirs is None and end is not None:
            byframe = aritymod.from_frame(binary, va, end, insns)
            if byframe is not None:
                theirs, source = byframe, "тело читает"
        if theirs is None and end is not None:
            # Своего `ret` у тела нет: оно кончается переходом в чужое, и
            # свидетельство лежит там. Стек при переходе не тронут, поэтому
            # ответ цели -- и наш; точным он считается только когда пришёл от
            # операнда `ret`, а не от чтений кадра.
            bytail = aritymod.from_tail(binary, va, end, insns, bounds.get)
            if bytail is not None:
                theirs, source = bytail
                exact = source.endswith("цели перехода")
        if theirs is None:
            no_evidence += 1
            if end is not None:
                why = aritymod.no_evidence_reason(
                    binary, va, end, insns, bounds.get)
                why_none[why] += 1
                if why == "хвост не прослежен":
                    unfollowed.append(va)
            else:
                why_none["нет тела в базе"] += 1
            continue
        checked += 1
        if ours == theirs or (va, ours) in baseline:
            continue
        # Чтения кадра дают нижнюю границу: аргумент, которого тело не
        # касается, отсюда не виден, и «мы кладём лишнее» этим не доказать.
        if ours > theirs and not exact:
            continue
        if va in relays:
            # Хвостовой переход: аргументы вызывающего цель видит как есть.
            passthrough.setdefault(va, set()).add(where)
            continue
        if (va, ours) in seen:
            continue
        seen.add((va, ours))
        if ours < theirs:
            short += 1
            verdict = "вызванный читает слот, которого мы не положили"
        else:
            long_ += 1
            verdict = "кладём лишнее"
        problems.append(
            f"  0x{va:08x} {where}:{line}: у нас {ours}, у оригинала "
            f"{theirs} ({source}) — {verdict}\n      {signature}")

    print(f"сверено вызовов: {checked}, свидетельства нет у {no_evidence}, "
          f"подпись не разобрана у {unparsed_signature}, "
          f"псевдоним не разрешён у {unresolved}")
    # Вариадические считаются отдельно и долгом не являются: число аргументов
    # у такого вызова не задано ни подписью, ни оригиналом.
    print(f"вариадических (вопроса нет): {variadic}")
    if why_none:
        # Долг здесь только один из двух: «кадра не касается» -- отсутствие
        # свидетеля, а не дыра разбора.
        print("  из них: " + ", ".join(
            f"{reason} {n}" for reason, n in why_none.most_common()))
    if unfollowed and getattr(args, "tails", False):
        print("  непрослеженные хвосты: "
              + ", ".join(f"0x{va:08x}" for va in sorted(unfollowed)))
    if passthrough:
        files = sorted({name for names in passthrough.values()
                        for name in names})
        print(f"гашено хвостовым переходом: {len(passthrough)} "
              f"в файлах {', '.join(files)}")
    if not problems:
        print("расхождений в числе аргументов нет")
        return
    print()
    print(f"ЧИСЛО АРГУМЕНТОВ РАСХОДИТСЯ ({short} меньше, {long_} больше):")
    for line in problems:
        print(line)
    sys.exit(2)


LIVEIN_BASELINE = ROOT / "data" / "livein-baseline.txt"


def cmd_livein(args):
    """Регистры, которые оригинал читает раньше, чем пишет.

    Смотри `nfsre/livein.py`: MSVC раздавал аргументы по регистрам вне
    соглашения, и увидеть это можно только по дизассемблеру. Проверяются оба
    берега границы — наши подмены и наши вызовы оригинала по адресу; второй
    список и есть тот, что ловит крах при запуске 29 августа.
    """
    con = _db(args)
    binary = Binary(_exe_path(args))
    bounds = {va: end for va, end in con.execute("SELECT va, end FROM func")}
    baseline = liveinmod.load_baseline(LIVEIN_BASELINE)
    analysis = liveinmod.Analysis(binary, bounds, baseline)

    paths = liveinmod.sources(ROOT)
    definitions = liveinmod.read_definitions(paths)

    problems: list[str] = []
    unknown_convention = 0
    unclear_symbols: list[str] = []
    replaced = liveinmod.replacements(paths)
    for va in sorted(replaced):
        symbol = replaced[va]
        full = re.sub(r"<.*", "", symbol)
        candidates = (definitions.get(full)
                      or definitions.get(full.split("::")[-1])
                      or set())
        if len(candidates) != 1:
            # Счётчик без имён — это долг, который нечем разобрать: молчащая
            # строка «не разобрано у 30» неотличима от зелёного ответа.
            unclear_symbols.append(
                f"0x{va:08x} {symbol}"
                f" ({'определений не нашлось' if not candidates else 'определений ' + str(len(candidates))})")
            unknown_convention += 1
            continue
        missing = analysis.of(va) - liveinmod.gives(next(iter(candidates)))
        missing -= {reg for addr, reg in baseline if addr == va}
        if missing:
            problems.append(
                f"  0x{va:08x} {symbol}: оригинал читает "
                f"{', '.join(sorted(missing))}, соглашение подмены их не отдаёт")

    sites, unknown_alias, taken_addresses = liveinmod.call_sites(
        paths, ROOT)
    for va, convention, path in sites:
        missing = analysis.of(va) - liveinmod.gives(convention)
        missing -= {reg for addr, reg in baseline if addr == va}
        if missing:
            problems.append(
                f"  0x{va:08x} в {path}: оригинал читает "
                f"{', '.join(sorted(missing))}, сигнатура вызова их не отдаёт")

    for macro in liveinmod.unreadable_preserve(ROOT):
        problems.append(
            f"  {macro} из core/preserve.h разбору не знаком: подмены "
            f"через него останутся без соглашения")

    print(f"сверено подмен: {len(replaced)}, соглашение не разобрано у "
          f"{unknown_convention}")
    for line in unclear_symbols:
        print(f"    {line}")
    print(f"сверено вызовов оригинала по адресу: {len(sites)}, "
          f"псевдоним не разрешён у {unknown_alias}")
    print(f"адрес взят без вызова (зовёт по нему не наш код): "
          f"{taken_addresses}")
    if not problems:
        print("регистров, которые оригинал читает, а мы не передаём, нет")
        return
    print()
    print("НЕПЕРЕДАННЫЕ ЖИВЫЕ РЕГИСТРЫ:")
    for line in problems:
        print(line)
    sys.exit(2)


ALIAS_BASELINE = ROOT / "data" / "alias-baseline.txt"


def cmd_alias(args):
    """Вызовы, где один и тот же указатель уходит в два аргумента.

    Смотри `nfsre/alias.py`: оригинал местами разрешает вызывать себя на
    месте — `ChangeBasis(m, m)` — и вычитывает то, что затрёт, до первой
    записи. Мы такое повторяем не всегда, а ни `abi`, ни `consts`, ни `regs`
    этого не видят.
    """
    con = _db(args)
    binary = Binary(_exe_path(args))
    baseline = aliasmod.load_baseline(ALIAS_BASELINE)

    targets = replaced_addresses()
    hits = aliasmod.scan(binary, con, targets)

    stack = [hit for hit in hits if not hit[2]]
    this = [hit for hit in hits if hit[2]]
    fresh = sorted({hit[1] for hit in stack} - baseline)

    # Вторая половина находки — «ecx на вызове равен одному из аргументов».
    # Она значит что-нибудь только там, где ecx вообще аргумент. У цели,
    # объявленной без него, совпадение случайно: MSVC 7.1 держал в ecx копию
    # указателя, потому что регистр был свободен. Что цель и правда не читает
    # ecx, не записав, отвечает не это место, а `make livein`; здесь берётся
    # только объявленное нами соглашение, и одного этого хватает, чтобы не
    # плодить строки в baseline на каждый такой случай.
    paths = liveinmod.sources(ROOT)
    definitions = liveinmod.read_definitions(paths)
    replaced = liveinmod.replacements(paths)

    def wants_ecx(va):
        symbol = replaced.get(va)
        if symbol is None:
            return None
        full = re.sub(r"<.*", "", symbol)
        candidates = (definitions.get(full)
                      or definitions.get(full.split("::")[-1])
                      or set())
        if len(candidates) != 1:
            return None
        return "ecx" in liveinmod.gives(next(iter(candidates)))

    rest = {hit[1] for hit in this} - baseline
    inert = {va for va in rest if wants_ecx(va) is False}
    unclear = {va for va in rest if wants_ecx(va) is None}
    unreviewed = len(rest - inert)

    print(f"подмен: {len(targets)}, вызовов с общим указателем: {len(hits)}"
          f"  ({len(stack)} между аргументами, {len(this)} с this)")
    print(f"целей, где это уже разобрано: {len(baseline)};"
          f" гашено соглашением цели (ecx там не аргумент): {len(inert)};"
          f" вида this == аргумент, ещё не разобрано: {unreviewed}")
    if unclear:
        print(f"  из них соглашение не разобрано у {len(unclear)}")
    if unreviewed:
        names = dict((va, name) for va, name, _ in replaced_pairs())
        print("  ЦЕЛИ, ГДЕ ecx — ЭТО this И СОВПАЛ С АРГУМЕНТОМ:")
        for va in sorted(rest - inert):
            print(f"    0x{va:08x} {names.get(va, '?')}")

    if not fresh:
        print("новых целей, вызываемых на месте, нет")
        return

    names = dict((va, name) for va, name, _ in replaced_pairs())
    print()
    print("ЦЕЛИ, ВЫЗЫВАЕМЫЕ НА МЕСТЕ И НЕ РАЗОБРАННЫЕ:")
    for va in fresh:
        print(f"  0x{va:08x} {names.get(va, '?')}")
        for site, target, _, why in stack:
            if target == va:
                print(f"      0x{site:08x}: {why}")
    sys.exit(2)


def cmd_route(args):
    """Куда переложить то, что лежит в `unknown/`, и чем это доказано.

    Заведена 3 сентября. Партии режутся сплошными полосами по адресу, потому
    что так шесть разборов не пересекаются; полоса подсистеме не отвечает, и
    всё, что приходит с партией, ложится в долговой каталог. Разложить его
    можно только доказательством — соседство здесь врёт, разбор в
    `nfsre/subsys.py`.

    По умолчанию печатает разводку и ничего не двигает: файлы режутся руками,
    потому что вместе с телом переезжают его `using`, константы и статические
    помощники, а их принадлежность отдельный вопрос.
    """
    from . import subsys

    con = _db(args)
    game = ROOT / "src" / "game"
    known = subsys.known_subsystems(game, strip_comments)
    debt = subsys.placed_in_debt(game, strip_comments)
    weigh = subsys.evidence(con, known)
    sizes = {row["va"]: row["size"] for row in
             con.execute("SELECT va, size FROM func")}

    # Неподвижная точка, а не один проход. Свидетелем может быть только тот,
    # чья подсистема известна, а шесть тысяч наших подмен сами лежат в долгу
    # и потому молчат друг о друге. Разведённое на шаге N свидетельствует на
    # шаге N+1; сходится за единицы шагов. То же устройство, что у набора
    # регистров в `make regs`, и по той же причине.
    named = collections.defaultdict(list)
    settled: dict[int, tuple[float, int]] = {}
    step = 0
    while True:
        step += 1
        grew = 0
        weigh = subsys.evidence(con, known)
        for va in sorted(debt):
            if va in settled:
                continue
            score, witness = weigh(va)
            name, share, seen = subsys.decide(score, witness, args.share,
                                              args.witnesses)
            if name is None:
                continue
            named[name].append((va, share, seen, debt[va]))
            settled[va] = (share, seen)
            known[va] = name
            grew += 1
        print(f"  шаг {step}: +{grew}")
        if grew == 0 or step >= args.steps:
            break
    unresolved = [va for va in sorted(debt) if va not in settled]

    total = sum(len(v) for v in named.values())
    print(f"в долговых каталогах: {len(debt)} подмен, "
          f"{sum(sizes.get(va, 0) for va in debt):,} байт")
    print(f"порог: доля лидера >= {args.share}, свидетелей >= {args.witnesses}")
    print(f"разведено: {total}, осталось долгом: {len(unresolved)}")
    print()
    for name in sorted(named, key=lambda k: -len(named[k])):
        rows = named[name]
        print(f"  {name:<12} {len(rows):>4} подмен "
              f"{sum(sizes.get(va, 0) for va, *_ in rows):>8,} байт")
    if args.list:
        print()
        for name in sorted(named):
            for va, share, seen, path in sorted(named[name]):
                print(f"0x{va:08x}  {name:<12} доля {share:.2f} "
                      f"свидетелей {seen}  {path.relative_to(ROOT)}")


def cmd_dead(args):
    """Тела, мёртвые в оригинале, и сверка каталога `dead/` с ними.

    Заведена 28 сентября 2026 вместе с каталогом: подмена ложится в
    `src/game/dead/` только за то, что оригинал её тела не зовёт и не
    называет нигде (`nfsre/deadcode.py`). Проверка падает, если там стоит
    живое тело: доказательство держится, пока держится признак. `--list`
    печатает мёртвые тела долговых каталогов строками для разрезчика.
    """
    from . import deadcode, subsys

    con = _db(args)
    game = ROOT / "src" / "game"
    dead = deadcode.dead_bodies(con, _exe_path(args))
    debt = subsys.placed_in_debt(game, strip_comments)
    placed: dict[int, Path] = {}
    for path in sorted((game / "dead").rglob("*.cpp")):
        text = strip_comments(path.read_text(encoding="utf-8",
                                             errors="replace"))
        for va in _REPLACE.findall(text):
            placed[int(va, 16)] = path
    alive = sorted(va for va in placed if va not in dead)
    in_debt = sorted(va for va in debt if va in dead)
    print(f"мёртвых тел в образе: {len(dead)}")
    print(f"в dead/: {len(placed)} подмен, живых среди них: {len(alive)}")
    print(f"мёртвых в долговых каталогах: {len(in_debt)}")
    for va in alive:
        print(f"ЖИВОЕ 0x{va:08x}  {placed[va].relative_to(ROOT)}")
    if args.list:
        for va in in_debt:
            print(f"0x{va:08x}  dead         доля мёртвое  "
                  f"{debt[va].relative_to(ROOT)}")
    return 1 if alive else 0

def cmd_subs(args):
    """Покрытие по подсистемам: каталог в src/game против байт оригинала.

    Заведена 2 сентября, потому что таблица в `docs/ROADMAP.md` была написана
    рукой и потому отставала — ровно та болезнь, ради которой `make stat`
    считает по исходникам, а не по списку. Знаменатель здесь тот же, что у
    `stat`: без `jump-table` и `text-data`, иначе данные в .text пошли бы в
    код.

    Подсистема — первый каталог под `src/game`. `unknown` в нём не подсистема,
    а долг: код восстановлен и работает, но чем он занят, не разобрано.
    """
    import collections

    con = _db(args)
    sizes = {row["va"]: row["size"] for row in
             con.execute("SELECT va, size FROM func "
                         "WHERE seed NOT IN ('jump-table', 'text-data')")}
    total_bytes = sum(sizes.values()) or 1

    count: dict[str, int] = collections.Counter()
    covered: dict[str, int] = collections.Counter()
    outside = 0
    game = ROOT / "src" / "game"
    for path in sorted(game.rglob("*.cpp")):
        subsystem = path.relative_to(game).parts[0]
        text = strip_comments(path.read_text(encoding="utf-8", errors="replace"))
        for va in _REPLACE.findall(text):
            address = int(va, 16)
            count[subsystem] += 1
            if address in sizes:
                covered[subsystem] += sizes[address]
            else:
                outside += 1

    width = max((len(name) for name in count), default=10)
    print(f"{'подсистема':<{width}} {'подмен':>7} {'байт':>10} {'% кода':>8}")
    for subsystem, n in sorted(count.items(), key=lambda kv: -covered[kv[0]]):
        print(f"{subsystem:<{width}} {n:>7} {covered[subsystem]:>10,} "
              f"{100 * covered[subsystem] / total_bytes:>7.2f}%")
    done = sum(covered.values())
    print(f"{'ИТОГО':<{width}} {sum(count.values()):>7} {done:>10,} "
          f"{100 * done / total_bytes:>7.2f}%")
    print(f"\nЗнаменатель {total_bytes:,} байт — тот же, что у `make stat`.")
    if outside:
        # Не молчать: адрес, которого нет в базе, в проценте не участвует, и
        # без этой строки итог выглядел бы полным.
        print(f"Адресов вне базы: {outside} — в байты не вошли.")


def cmd_twins(args):
    """Копии уже подменённых функций.

    Смотри `nfsre/twins.py`: MSVC оставил одну и ту же функцию по десятку
    адресов, и какие из копий попали в разбор, а какие нет, решил случай.
    Сравниваются не байты, а разбор: относительная цель приводится к
    абсолютному адресу, а цель внутри тела — к смещению от его начала.
    """
    con = _db(args)
    binary = Binary(_exe_path(args))
    names = dict((va, name) for va, name, _ in replaced_pairs())

    reached = {va for va, _, _, _ in original_at_addresses()}
    found, stats = twinsmod.groups(con, binary, names, reached)
    ready = [row for row in found if row[0] == "годно"]

    print(f"групп с общим телом: {stats['групп']},"
          f" непокрытых копий в них: {stats['копий']}")
    print(f"отвергнуто: {stats['конфликтов']} с разными реализациями внутри"
          f" группы, {stats['занятых']} с вызовом через OriginalAt;"
          f" не разобрано тел: {stats['не разобрано']},"
          f" записей базы, которые не код: {stats['не код']}")

    if args.emit:
        for _, names_, done, todo, size in ready:
            print()
            print(f"// {len(todo)} копий по {size} байт,"
                  f" как 0x{done[0]:08x}")
            for va in todo:
                print(f"NFS_BIND_CODE(0x{va:08x}, {names_[0]});\n"
                      f"NFS_DIAGNOSTIC_CODE(0x{va:08x}, {names_[0]});")
        return

    if not ready:
        print("непокрытых копий нет")
        return

    print()
    print("ГОТОВЫЕ К ПОДМЕНЕ:")
    for _, names_, done, todo, size in ready[:40]:
        print(f"  {names_[0]}  ({size} байт, подменено {len(done)},"
              f" свободно {len(todo)})")
        print("      " + " ".join(f"0x{va:08x}" for va in todo[:12])
              + (" …" if len(todo) > 12 else ""))
    if len(ready) > 40:
        print(f"  … ещё {len(ready) - 40} групп")

    rejected = [row for row in found if row[0] != "годно"]
    if rejected:
        print()
        print("ОТВЕРГНУТО:")
        for why, names_, done, todo, size in rejected[:20]:
            print(f"  {why}: {'/'.join(names_)} ({size} байт,"
                  f" 0x{done[0]:08x}, свободно {len(todo)})")


def cmd_refnames(args):
    """Имена EA, перенесённые из чужой декомпиляции по строковым литералам.

    Смотри `nfsre/refnames.py`. Правило скупое намеренно: строка обязана быть
    единственной с обеих сторон, каскад по вызываемым берёт только пару «один
    к одному». Всё, до чего мост не дотянулся, печатается счётчиком — это
    долг, а не примечание.
    """
    con = _db(args)
    ref = refnamesmod.Reference(args.ref or refnamesmod.reference_root())
    ours = refnamesmod.Ours(con)

    known = refnamesmod.by_literals(ref, ours)
    taken = {name for _, name, _ in known.values()}
    cascade = refnamesmod.by_callees(ref, ours, known, taken)

    merged = dict(known)
    merged.update(cascade)
    merged = refnamesmod.deduplicate(merged)

    binary = Binary(_exe_path(args))
    ends = {row["va"]: row["end"] for row in con.execute("SELECT va,end FROM func")}
    bounds = ends.get

    existing = symmod.load()
    rejected = _refnames_rejected()

    agreed, review, ours_named = {}, {}, {}
    for va, (path, name, score) in sorted(merged.items()):
        if (va, name) in rejected:
            continue
        if va in existing:
            # Имя у нас уже есть — своё, выдуманное при восстановлении.
            # Настоящее имя EA лучше, но подменять молча нельзя: сначала
            # показать обе стороны.
            if existing[va] != name:
                ours_named[va] = (path, name, existing[va])
            continue
        end = ends.get(va)
        rets = abimod.original_ret(binary, va, end, bounds) if end else set()
        base = name.split("_Dup")[0]
        ok, why = refnamesmod.check_signature(ref, path, base, rets)
        source = "каскад" if va in cascade else "строка"
        # Каскад по вызываемым принимать нельзя: он связывает пару по
        # совпадению счётчиков, а состав вызовов у двух сторон разный.
        # Разбор — в refnames.by_callees.
        if source == "каскад":
            ok, why = False, f"каскад, нужно чтение ({why})"
        (agreed if ok else review)[va] = (path, name, score, source, why)

    print(f"файлов референса разобрано: {len(ref.calls)},"
          f" литералов с единственным хозяином:"
          f" {sum(1 for v in ref.by_literal.values() if len(v) == 1)}")
    print(f"наших функций названо по строке: {len(known)},"
          f" каскадом по вызываемым: {len(cascade)}")
    print(f"уже названо нами, имя EA другое: {len(ours_named)},"
          f" отвергнуто вручную: {len(rejected)}")
    print(f"подпись сошлась с операндом ret: {len(agreed)},"
          f" на проверку: {len(review)}")
    print("каскад по вызываемым в принимаемые не идёт: правило «один к одному»"
          " связывает произвольную пару")

    total = con.execute("SELECT count(*) FROM func").fetchone()[0]
    print(f"НЕ РАЗОБРАНО: {total - len(merged)} функций из {total}"
          f" — мост до них не достаёт")

    if ours_named:
        print()
        print("НАШЕ ИМЯ ПРОТИВ ИМЕНИ EA:")
        for va, (path, name, mine) in sorted(ours_named.items()):
            print(f"  0x{va:08x}  {mine:38} -> {name:44} {path}")

    if agreed:
        print()
        print("ПОДПИСЬ СОШЛАСЬ:")
        _refnames_print(agreed)
    if review:
        print()
        print("НА ПРОВЕРКУ (подпись не сошлась — член может быть static,"
              " свободная функция __stdcall):")
        _refnames_print(review)

    if args.emit:
        print()
        print("# имена EA, перенесённые из dbalatoni13/nfsmw; подпись сошлась"
              " с операндом ret")
        for va, (path, name, _score, _source, why) in sorted(agreed.items()):
            print(f"0x{va:08x}  0      {name:46} # {why}, {path}")


def _refnames_print(table):
    by_sub = {}
    for va, (path, name, score, source, why) in sorted(table.items()):
        by_sub.setdefault(refnamesmod.subsystem(path), []).append(
            (va, path, name, score, source, why))
    for sub in sorted(by_sub, key=lambda s: -len(by_sub[s])):
        print(f"  --- {sub} ({len(by_sub[sub])}) ---")
        for va, path, name, score, source, why in by_sub[sub]:
            print(f"  0x{va:08x}  {name:44} {source:7} {why}")


def cmd_refmap(args):
    """Карта PC-бинарника из чужой декомпиляции, сверенная подписью.

    Смотри `nfsre/refmap.py`. Имена там перенесены с других платформ
    отладочными символами (DWARF GameCube, PDB ProStreet), то есть это их
    гипотеза о нашем бинарнике. Проверяется она двумя механическими
    свидетельствами сразу: границы тела против нашей базы и операнд `ret`
    против подписи, восстановленной из мангли. Не сошлось — не принято, и
    причина печатается счётчиком.

    Ответ идёт в `data/ref_names.txt` — словарь для чтения дизассемблера, как
    `data/hash_names.txt`. В `data/symbols.txt` он не уходит сам: имя туда
    ставится руками, после чтения тела.
    """
    con = _db(args)
    m = refmapmod.Map(args.pcmap or refmapmod.map_root())
    binary = Binary(_exe_path(args))
    ends = {row["va"]: row["end"] for row in con.execute("SELECT va,end FROM func")}
    bounds = ends.get
    existing = symmod.load()

    why = collections.Counter()
    taken: dict[int, tuple[str, str, int, str | None]] = {}
    review: list[tuple[int, str, str]] = []
    disputed: list[tuple[int, str, str]] = []
    lib = 0
    borders_list: list[tuple[int, int, int, str]] = []
    for va, body in sorted(m.bodies.items()):
        try:
            readable, kind, want = refmapmod.signature(body["name"])
        except refmapmod.Unreadable as exc:
            why[str(exc)] += 1
            continue
        if body.get("lib"):
            lib += 1
            continue
        our_end = ends.get(va)
        if our_end is None:
            why["у нас нет тела по этому адресу"] += 1
            continue
        if body["end"] != our_end:
            borders_list.append((va, body["end"] - va, our_end - va, readable))
            why["границы тела расходятся"] += 1
            continue
        if want is None:
            review.append((va, readable, "подпись неизмерима"))
            continue
        rets = abimod.original_ret(binary, va, our_end, bounds)
        if not rets:
            review.append((va, readable, "своего ret нет"))
            continue
        if want not in rets:
            review.append((va, readable,
                           f"{kind} ждёт ret {want}, у нас {sorted(rets)}"))
            continue
        prior = existing.get(va)
        # `sub_XXXXXXXX` — не имя, а признак того, что про тело ничего не
        # известно: такие строки заведены в `data/symbols.txt` ради размера
        # или границы, и счётчик «Именовано» их не считает. Сравнивать с ними
        # чужое имя как со своим значит выбрасывать ровно то, что нужнее
        # всего: 268 тел, которые мы уже размечали руками, уходили в «спор» и
        # до `data/ref_names.txt` не доезжали ни одно.
        if (prior and not prior.lower().startswith("sub_")
                and prior != readable):
            disputed.append((va, prior, readable))
            continue
        taken[va] = (readable, kind, our_end - va, m.unit(va))

    print(f"карта: тел {len(m.bodies)}, единиц трансляции {len({u for _,_,u in m.units})}")
    print(f"имён с разобранной подписью: {len(taken) + len(review) + len(disputed)},"
          f" из них CRT пропущено: {lib}")
    fresh = sum(1 for va in taken if va not in existing)
    print(f"сошлось по границам и операнду ret: {len(taken)},"
          f" из них имён у нас ещё не было: {fresh}")
    print(f"на проверку (подпись не сошлась): {len(review)}")
    print(f"спорит с нашим именем: {len(disputed)}")
    print("не разобрано — это долг, а не примечание:")
    for reason, n in why.most_common(12):
        print(f"  {n:6}  {reason}")

    if borders_list:
        print()
        print("границы тела расходятся с нашей базой — их размер против нашего;"
              " это проверка нашего анализатора чужой разметкой:")
        for va, theirs, ours_size, readable in borders_list[:args.limit or 12]:
            mark = "мы длиннее" if ours_size > theirs else "мы короче"
            print(f"  0x{va:08x}  их {theirs:6}  наш {ours_size:6}  "
                  f"{mark:10}  {readable[:44]}")

    if disputed:
        print()
        print("наше имя против их имени — читать тело, прежде чем менять:")
        for va, ours, theirs in disputed[:args.limit or 20]:
            print(f"  0x{va:08x}  наше: {ours[:40]:40}  их: {theirs[:50]}")

    out = ROOT / "data" / "ref_names.txt"
    with out.open("w", encoding="utf-8") as fh:
        fh.write("# Имена EA из карты чужой декомпиляции "
                 "(dbalatoni13/nfsmw, config/SPEED_EXE_1_3).\n")
        fh.write("# Формат: 0xАДРЕС  РАЗМЕР  имя        # вид, единица трансляции\n")
        fh.write("#\n")
        fh.write("# Имена там перенесены с других платформ отладочными символами,\n")
        fh.write("# поэтому это ПОДСКАЗКА, а не истина: каждое принятое сошлось по\n")
        fh.write("# границам тела и по операнду `ret` против подписи из мангли, но\n")
        fh.write("# ни то, ни другое не читает само тело. В data/symbols.txt имя\n")
        fh.write("# ставится руками, после дизассемблера.\n")
        fh.write(f"#\n# Принято {len(taken)}, на проверку {len(review)},"
                 f" спорит с нашим {len(disputed)}.\n")
        fh.write("#\n# Пересобрать: python3 -m nfsre refmap\n\n")
        for va in sorted(taken):
            readable, kind, size, unit = taken[va]
            tail = f"{kind}, {unit}" if unit else kind
            fh.write(f"0x{va:08x} {size:6} {readable:<58} # {tail}\n")
    print()
    print(f"записано: {out.relative_to(ROOT)}")
    return 0


def _refnames_rejected():
    """Пары «адрес, имя», проверенные рукой и признанные неверными."""
    path = ROOT / "data" / "refnames-rejected.txt"
    out = set()
    if not path.exists():
        return out
    for line in path.read_text().splitlines():
        line = line.split("#", 1)[0].strip()
        if line:
            parts = line.split()
            if len(parts) >= 2:
                out.add((int(parts[0], 16), parts[1]))
    return out


def cmd_shapes(args):
    """Формы: функции с одинаковым скелетом инструкций.

    Смотри `nfsre/shapes.py`: одна и та же шаблонная функция, разложенная по
    разным смещениям, отличается только числами. Такая группа пишется одной
    реализацией с параметрами — так устроен `tinyleaves.cpp`.
    """
    con = _db(args)
    binary = Binary(_exe_path(args))
    replaced = replaced_addresses()

    found, total = shapesmod.groups(con, binary, replaced, args.limit)
    print(f"различных форм: {total}, показано групп: {len(found)}")
    print()
    for group in found:
        todo, done = group["todo"], group["done"]
        varying = group["varying"]
        note = ("длина чисел разная — форма совпала случайно" if varying < 0
                else f"меняющихся чисел: {varying}")
        print(f"— {len(todo)} свободных, {len(done)} подменено,"
              f" вызовов у свободных: {group['weight']}, {note}")
        shape = group["shape"]
        print(f"    {shape[:200]}{'…' if len(shape) > 200 else ''}")
        line = "    " + " ".join(f"0x{m[0]:08x}" for m in todo[:14])
        print(line + (" …" if len(todo) > 14 else ""))
        if done:
            print("    подменено: "
                  + " ".join(f"0x{m[0]:08x}" for m in done[:6]))
        print()


def cmd_decls(args):
    """Объявление по имени разошлось с определением по соглашению.

    Смотри `nfsre/decls.py`. Все двенадцать проверок до этой смотрят на границу
    «наш код / оригинал»; эта — на границу между двумя нашими файлами. Мангля
    GCC соглашение не несёт, поэтому забытый `NFS_THISCALL` в объявлении
    компонуется молча, а вызов уходит cdecl: `this` на стек, вызванный снимает
    свои байты сам, кадр вызывающего уезжает.
    """
    from . import decls as declsmod

    paths = declsmod.sources(Path("src"))
    declared, defined, unparsed, details = declsmod.collect_details(paths)
    print(f"кандидатов голов: {details['head_candidates']}; объектов данных: {len(details['data'])}; "
          f"первичных template-объявлений: {len(details['template_primaries'])}; "
          f"специализаций: {len(details['specializations'])}; "
          f"известных сопоставленных специализаций: {len({r['specialization']['name'] for r in details['template_matches']})} "
          f"({len(details['template_matches'])} голов); явных инстанциаций отдельно: {len(details['explicit_instantiations'])}")
    print("Шаблоны: только перечисленные конкретные соглашения; произвольные аргументы/подстановки остаются OPEN.")
    print(f"голов внутри блоков (не функций): {len(details['nonfunction_heads'])}; "
          f"голов класса/friend вне namespace-модели: {len(details['unsupported_class_heads'])} (OPEN)")
    if details['asm_aliases']:
        print(f"отдельных asm-label границ без обычного определения: {len(details['asm_aliases'])}")
        for alias in details['asm_aliases']:
            print(f"  {alias['name']} — {alias['where']}; label={alias['label_expression']}; OPEN")
    if details['template_unresolved']:
        print(f"неразрешённых template-голов: {len(details['template_unresolved'])}")

    matched = sum(1 for name in declared if name in defined)
    print(f"объявлений без тела: {len(declared)}, из них с телом рядом:"
          f" {matched}, голов не разобрано: {len(unparsed)}")

    orphans = sorted(name for name in declared if name not in defined)
    if orphans:
        print(f"определения не нашлось у {len(orphans)}:")
        for name in orphans:
            print(f"  {name} — {declared[name][sorted(declared[name])[0]][0]}")

    found = []
    for name, spellings in sorted(declared.items()):
        if name not in defined:
            continue
        for convention, places in sorted(spellings.items()):
            if convention not in defined[name]:
                found.append((name, convention, places[0],
                              "/".join(sorted(defined[name])),
                              defined[name][sorted(defined[name])[0]][0]))

    if not found:
        print("расхождений соглашения между объявлением и телом нет")
        return 0

    print(f"\nРАСХОЖДЕНИЯ соглашения: {len(found)}")
    for name, convention, where, real, birth in found:
        print(f"  {name}: объявлено {convention} — {where}")
        print(f"      определено {real} — {birth}")
    return 1


def cmd_types(args):
    """Одно поле, прочитанное и записанное разными типами.

    Смотри `nfsre/types.py`. Оригинал типов не знает и кладёт четыре байта; мы
    пишем то же самое как `At<unsigned>`, а читаем ниже как `At<float>`, и это
    два доступа разных типов по одному адресу. При -O3 GCC вправе оставить у
    чтения значение, прочитанное до записи, и оставляет. Лечится `StoreWord`
    из `src/core/field.h`, а не переписыванием типа у чтения.
    """
    from . import types as typesmod

    pairs, loose = typesmod.scan(Path("src"))
    baseline = typesmod.load_baseline(TYPES_BASELINE)

    kept = [pair for pair in pairs
            if (pair[3], pair[4], pair[5]) not in baseline]
    # Точные пары — там, где место у обоих обращений одно и то же: два
    # литеральных смещения либо два одинаковых выражения. Грубые — там, где
    # смещение у одной стороны посчитано: чему равен индекс, разбор не знает,
    # и пара собрана по одной лишь базе. Смешивать их нельзя, потому что
    # грубых заведомо больше и настоящая находка в общей куче неразличима.
    exact = [pair for pair in kept if not pair[9]]
    coarse = [pair for pair in kept if pair[9]]
    fresh = [pair for pair in exact if pair[8]]
    formal = [pair for pair in exact if not pair[8]]
    rough = [pair for pair in coarse if pair[8]]
    bodies = len({(pair[0], pair[3]) for pair in fresh})

    print(f"пар «одно место, два вида доступа»: {len(fresh)}"
          f" в {bodies} телах; разобрано и погашено: {len(pairs) - len(kept)}")
    print(f"формальных (чтение выше записи вне цикла): {len(formal)}"
          " — значение прочитано и потрачено до записи, переставить их местами"
          " нечему повредить")
    print(f"грубых (смещение у одной стороны посчитано): {len(rough)}"
          " — пара собрана по базе, а не по месту; разбирается руками")
    if loose:
        print(f"строк с доступом вне разобранных тел: {loose}"
              " — на них проверка ничего не говорит")
    if typesmod.SKIPPED_BASES:
        print(f"обращений с базой, которую разбор не понял: "
              f"{len(typesmod.SKIPPED_BASES)} — долг, мимо проверки")
    # Знаменатель: без него пропажа видна только по косвенному признаку --
    # волна 4 пункта 4 перевела `At<>` в поля структур, счёт упал с 828/114
    # до 820/95, и сказать об этом было нечему. Обращение полем -- `obj->field_XX`, где `obj`
    # приведён к структуре от базы; смещение и тип берутся из заголовка.
    stats = typesmod.STATS
    print(f"обращений разобрано: {stats.get('at', 0) + stats.get('field', 0)},"
          f" из них полями: {stats.get('field', 0)}"
          f" (взятий адреса поля, не доступов: {stats.get('field_address', 0)})")
    # Доступов полем больше, чем упоминаний `field_XX`: у параметра,
    # объявленного указателем на структуру, поля названы (`self->slots`).
    print(f"упоминаний `field_XX` в телах: {stats.get('field_tokens', 0)},"
          f" из них разобрано: {stats.get('field_tokens_parsed', 0)};"
          f" в файлах всего: {stats.get('field_tokens_file', 0)}")
    if stats.get("layout_mismatch") or stats.get("name_mismatch"):
        print(f"заголовков, где offsetof спорит с раскладкой: "
              f"{stats.get('layout_mismatch', 0)}; полей, чьё имя спорит со"
              f" смещением: {stats.get('name_mismatch', 0)}")
    if typesmod.FIELD_DEBT:
        debt = sum(typesmod.FIELD_DEBT.values())
        print(f"имён-приведений к структуре мимо разбора: {debt} — долг,"
              " их поля проверка не видит:")
        for reason, count in sorted(typesmod.FIELD_DEBT.items(),
                                    key=lambda item: -item[1]):
            print(f"  {reason}: {count}")

    if args.coarse:
        for path, first, second, name, base, offset, was, now, _, _ in rough:
            where = f"{offset:#x}" if isinstance(offset, int) else offset
            print(f"  {path}:{first} {was} -> :{second} {now}"
                  f"   {base}+{where}   {name}")

    if not fresh:
        print("смены типа доступа к одному полю нет")
        return 0

    for path, first, second, name, base, offset, was, now, _, _ in fresh:
        # Смещение бывает не числом, а выражением: такое обращение задевает
        # любое поле своей базы, и место у него одно на всю базу.
        where = f"{offset:#x}" if isinstance(offset, int) else offset
        print(f"  {path}:{first} {was} -> :{second} {now}"
              f"   {base}+{where}   {name}")
    return 1


def main(argv=None):
    # The checks read src/ as it was before the data had names
    # (srcview.py); the rewriters that import the package do not.
    from . import srcview
    srcview.install()
    ap = argparse.ArgumentParser(prog="nfsre", description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--exe", help="путь к speed.exe")
    ap.add_argument("--db", help="путь к sqlite-базе")
    sub = ap.add_subparsers(dest="cmd", required=True)

    sub.add_parser("build", help="пересобрать базу").set_defaults(fn=cmd_build)
    sub.add_parser("stat", help="сводка и прогресс").set_defaults(fn=cmd_stat)

    p = sub.add_parser("data", help="фаза 4: данные образа и их владельцы")
    p.add_argument("--foreign", action="store_true",
                   help="перечислить адреса, которые называет чужой код")
    p.set_defaults(fn=cmd_data)

    p = sub.add_parser("globals", help="фаза 4: границы и типы глобалей")
    p.add_argument("--asi", default=None)
    p.add_argument("--out", default=str(ROOT / "build" / "globals.txt"))
    p.add_argument("--ledger", default=None,
                   help="сохранить пары долга протяжённости с причиной в TSV")
    p.add_argument("--without", default="",
                   help="контраст: выключить свидетелей (reach,tail,loops)")
    p.set_defaults(fn=cmd_globals)

    p = sub.add_parser("eh", help="обвязка C++ EH и остаток без неё")
    p.add_argument("--limit", type=int, default=30)
    p.set_defaults(fn=cmd_eh)

    p = sub.add_parser("codeptrs",
                       help="самозагрузка: адреса кода в данных оригинала")
    p.add_argument("--limit", type=int, default=60)
    p.add_argument("--asi", default=None)
    p.set_defaults(fn=cmd_codeptrs)

    p = sub.add_parser("trampolines",
                       help="самозагрузка: область переходников вместо .text")
    p.add_argument("--asi", default=None)
    p.add_argument("--out", default=str(ROOT / "build" / "legacy-data"
                                        / "otext.S"))
    p.add_argument("--built", default=str(ROOT / "build" / "exe"
                                          / "rockport.exe"))
    p.set_defaults(fn=cmd_trampolines)

    p = sub.add_parser("exeview",
                       help="копия своего exe с адресами оригинала")
    p.add_argument("--built", default=str(ROOT / "build" / "exe"
                                          / "rockport.exe"))
    p.add_argument("--out", default=str(ROOT / "build" / "exe"
                                        / "rockport.view.exe"))
    p.set_defaults(fn=cmd_exeview)

    p = sub.add_parser("unbound",
                       help="отвязка: адреса оригинала в своём exe")
    p.add_argument("--built", default=str(ROOT / "build" / "exe"
                                          / "rockport.exe"))
    p.add_argument("--limit", type=int, default=20)
    p.set_defaults(fn=cmd_unbound)

    p = sub.add_parser("deaddata",
                       help="отчёт о мёртвых объектах копии данных")
    p.add_argument("--ledger", default=None,
                   help="сохранить TSV неживых объектов без свидетельства "
                        "мёртвости (они остаются в копии)")
    p.add_argument("--built", default=str(ROOT / "build" / "exe"
                                          / "rockport.exe"))
    p.add_argument("--asi", default=None)
    p.add_argument("--limit", type=int, default=40)
    p.set_defaults(fn=cmd_deaddata)

    p = sub.add_parser("datasrc",
                       help="сверка данных сборки с оригиналом")
    p.add_argument("--built", default=str(ROOT / "build" / "exe"
                                          / "rockport.exe"))
    p.add_argument("--limit", type=int,
                   help="сколько объектов и интервалов выводить (0 — все)")
    p.set_defaults(fn=cmd_datasrc)

    p = sub.add_parser("func", help="показать функцию")
    p.add_argument("target")
    p.add_argument("--asm", action="store_true", help="показать дизассемблер")
    p.set_defaults(fn=cmd_func)

    p = sub.add_parser("next", help="что декомпилировать следующим")
    p.add_argument("--limit", type=int, default=30)
    p.add_argument("--max-size", type=int, default=120)
    p.set_defaults(fn=cmd_next)

    p = sub.add_parser("strings", help="поиск по строкам")
    p.add_argument("pattern")
    p.add_argument("--limit", type=int, default=30)
    p.set_defaults(fn=cmd_strings)

    p = sub.add_parser("names", help="имена атрибутов по их хешам")
    p.add_argument("key", nargs="?", help="показать имя для ключа, например 0x07A7A3E5")
    p.add_argument("--hash", metavar="NAME", help="посчитать хеш строки")
    p.set_defaults(fn=cmd_names)

    p = sub.add_parser("vehnames",
                       help="имена физики из Most-Wanted-Vehicles-Decomp")
    p.set_defaults(fn=cmd_vehnames)

    p = sub.add_parser("hashes",
                       help="имена по хешам, найденным где угодно в образе")
    p.set_defaults(fn=cmd_hashes)


    p = sub.add_parser("objprint",
                       help="правка исходника не тронула код: объектник против build/objbase")
    p.add_argument("sources", nargs="+")
    p.add_argument("-q", "--quiet", action="store_true")
    p.set_defaults(fn=lambda a: __import__("nfsre.objprint", fromlist=["check"]).check(
        [Path(x) for x in a.sources], a.quiet))

    p = sub.add_parser("abi", help="механические проверки подмен: соглашения, пролог, рекурсия")
    p.add_argument("--asi", help="путь к копии exe для проверок (make view)")
    p.set_defaults(fn=cmd_abi)

    p = sub.add_parser("consts", help="адресные константы: наши против оригинала")
    p.add_argument("--asi", help="путь к копии exe для проверок (make view)")
    p.set_defaults(fn=cmd_consts)

    p = sub.add_parser("regs", help="ничьи регистры: наши против оригинала")
    p.add_argument("--asi", help="путь к копии exe для проверок (make view)")
    p.set_defaults(fn=cmd_regs)

    p = sub.add_parser("refmap",
                       help="карта PC-бинарника из чужой декомпиляции")
    p.add_argument("--pcmap", help="каталог с symbols.json и splits.json")
    p.add_argument("--limit", type=int, default=0,
                   help="сколько спорных имён печатать")
    p.set_defaults(fn=cmd_refmap)

    p = sub.add_parser("refnames",
                       help="имена EA из чужой декомпиляции по строковым литералам")
    p.add_argument("--ref", help="путь к клону dbalatoni13/nfsmw (иначе NFSMW_REF)")
    p.add_argument("--emit", action="store_true",
                   help="выдать строки для data/symbols.txt")
    p.set_defaults(fn=cmd_refnames)

    p = sub.add_parser("shapes", help="группы функций с одинаковым скелетом")
    p.add_argument("--limit", type=int, default=40, help="сколько групп показать")
    p.set_defaults(fn=cmd_shapes)

    p = sub.add_parser("dead", help="тела, мёртвые в оригинале, и dead/")
    p.add_argument("--list", action="store_true",
                   help="мёртвые тела долговых каталогов строками")
    p.set_defaults(fn=cmd_dead)

    p = sub.add_parser("route",
                       help="куда переложить восстановленное из unknown/")
    p.add_argument("--db")
    p.add_argument("--share", type=float, default=0.7,
                   help="какую долю всего веса обязан взять лидер")
    p.add_argument("--witnesses", type=int, default=2,
                   help="сколько независимых свидетелей о лидере нужно")
    p.add_argument("--steps", type=int, default=12,
                   help="предел шагов неподвижной точки")
    p.add_argument("--list", action="store_true",
                   help="напечатать каждый адрес, а не только счёт")
    p.set_defaults(fn=cmd_route)

    p = sub.add_parser("subs", help="покрытие по подсистемам src/game")
    p.add_argument("--db")
    p.set_defaults(fn=cmd_subs)

    p = sub.add_parser("twins", help="байт-идентичные копии уже подменённых функций")
    p.add_argument("--emit", action="store_true",
                   help="напечатать готовые строки NFS_BIND_CODE")
    p.set_defaults(fn=cmd_twins)

    p = sub.add_parser("alias", help="вызовы на месте: общий указатель в двух аргументах")
    p.set_defaults(fn=cmd_alias)

    p = sub.add_parser("livein",
                       help="живые на входе регистры: что оригинал читает не записав")
    p.set_defaults(fn=cmd_livein)

    p = sub.add_parser("types",
                       help="одно поле, прочитанное и записанное разными типами")
    p.add_argument("--coarse", action="store_true",
                   help="напечатать и грубые пары — те, где смещение у одной "
                        "стороны посчитано, и пара собрана по одной лишь базе")
    p.set_defaults(fn=cmd_types)

    sub.add_parser("decls",
                   help="соглашение: объявление по имени против тела"
                   ).set_defaults(fn=cmd_decls)

    p = sub.add_parser("retval",
                       help="возвращаемое значение: оригинал кладёт eax, а мы нет")
    p.set_defaults(fn=cmd_retval)

    p = sub.add_parser("arity",
                       help="число аргументов: наше объявление против оригинала")
    p.add_argument("--asi", help="путь к собранному модулю")
    p.add_argument("--tails", action="store_true",
                   help="перечислить непрослеженные хвостовые переходы")
    p.set_defaults(fn=cmd_arity)

    p = sub.add_parser("convs",
                       help="соглашение вызова по адресу: кто снимает стек")
    p.add_argument("--asi", help="путь к копии exe для проверок (make view)")
    p.set_defaults(fn=cmd_convs)

    p = sub.add_parser("slots",
                       help="форма вызова через слот таблицы: объект и глубина")
    p.add_argument("--asi", help="путь к копии exe для проверок (make view)")
    p.add_argument("--debt", default="",
                   help="напечатать адреса долга с этой причиной; «*» -- весь")
    p.set_defaults(fn=cmd_slots)

    p = sub.add_parser("width",
                       help="ширина ответа: 80 бит у оригинала против наших 32")
    p.add_argument("--asi", help="путь к собранному модулю")
    p.set_defaults(fn=cmd_width)

    p = sub.add_parser("guards",
                       help="отказ на нулевом аргументе: сторожит ли подмена")
    p.add_argument("--asi", help="путь к собранному модулю")
    p.add_argument("--limit", type=int, default=40,
                   help="сколько находок печатать (0 — все)")
    p.set_defaults(fn=cmd_guards)

    p = sub.add_parser("derefs",
                       help="глубина обращения к глобали: слово или адрес")
    p.add_argument("--asi", help="путь к собранному модулю")
    p.set_defaults(fn=cmd_derefs)

    p = sub.add_parser("replies",
                       help="ответ вызванной: оригинал читает, а мы нет")
    p.add_argument("--asi", help="путь к собранному модулю")
    p.add_argument("--fewer", action="store_true",
                   help="напечатать тела, читающие ответ реже оригинала")
    p.set_defaults(fn=cmd_replies)

    p = sub.add_parser("answers",
                       help="полярность ответа вызванной: чья ветвь -- ноль")
    p.add_argument("--asi", help="путь к собранному модулю")
    p.add_argument("--limit", type=int, default=40,
                   help="сколько находок печатать (0 — все)")
    p.add_argument("--debt", default="",
                   help="напечатать адреса долга с этой причиной; «*» -- весь")
    p.set_defaults(fn=cmd_answers)

    p = sub.add_parser("calls",
                       help="структура вызовов: кого зовёт оригинал и кого мы")
    p.add_argument("--asi", help="путь к собранному модулю")
    p.add_argument("--limit", type=int, default=40,
                   help="сколько тел печатать (0 — все)")
    p.add_argument("--only",
                   help="печатать только тела с заметкой этого класса: "
                        "«рантайм», «помощник», «не зовём», «зовём», «косвенных»")
    p.set_defaults(fn=cmd_calls)



    p = sub.add_parser("bounds",
                       help="запись за границу объекта: наш максимум против оригинала")
    p.add_argument("--asi", help="путь к собранному модулю")
    p.add_argument("--debt", default="",
                   help="напечатать адреса долга с этой причиной; «*» -- весь")
    p.set_defaults(fn=cmd_bounds)

    p = sub.add_parser("polarity",
                       help="полярность ветвей: ответ оригинала против нашего")
    p.add_argument("--all", action="store_true",
                   help="все подмены, а не только те, где в исходнике тернарник")
    p.add_argument("--asi", help="путь к копии exe для проверок (make view)")
    p.set_defaults(fn=cmd_polarity)

    p = sub.add_parser("vtables", help="таблицы виртуальных функций")
    p.add_argument("--limit", type=int, default=40)
    p.set_defaults(fn=cmd_vtables)

    args = ap.parse_args(argv)
    # Код возврата команды — это её вердикт, и здесь он пропадал молча.
    # Двадцать три проверки говорят его через `sys.exit(2)`, а `decls` и
    # `types` возвращают его из функции: `make types` печатал шестьдесят
    # семь расхождений и выходил нулём, а `make checks` писал про него
    # «чисто». Это худший вид ошибки из всех, о которых предупреждает
    # docs/CHECKS.md, — зелёный ответ при найденном расхождении, — и лечится он
    # здесь, а не в двух командах: следующая, написанная через `return`,
    # иначе повторит то же самое.
    raise SystemExit(args.fn(args) or 0)


if __name__ == "__main__":
    main()

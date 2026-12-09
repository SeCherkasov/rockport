"""Входы посреди тел: наш код под именем адреса оригинала против оригинала.

Таблицы диспетчера x87 CRT и таблицы областей SEH называют адреса посреди
тел MSVC: обработчики, фильтры, хвосты. В своём exe такой адрес -- метка
`nfs_code_N` внутри нашей голой копии родителя (`NFS_ASM_ENTRY`,
core/original.h) или тело, написанное на его месте. Регистрации у метки
нет, и сверяет её эта проверка: от метки в собранном exe и от адреса в
оригинале обе стороны проходятся параллельно по потоку управления
(бисимуляция), пока не сойдутся на одном имени, `ret` или переходе через
регистр.

Прощается то, что не меняет исполнения:

- раскладка: безусловный прямой переход одной стороны пропускается;
- перевёрнутое условие: `jle A; jmp B` против `jg B` -- ветви меняются
  местами;
- вызов и переход через постоянную: `mov R,$X; call R` и
  `call [ячейка с X]` -- тот же `call X` (затёртый регистр считается
  поимённо: его безопасность доказывает комментарий у тела, а не проверка);
- адрес нашего кода в операнде -- по имени, то есть адресом оригинала;
- адрес данных оригинала в операнде -- адресом того же места копии
  данных в своём exe (`datasrc.Where`: объект по метке плюс смещение);
- ячейка PE IAT -- по DLL и имени/ordinal, намеренный адаптер -- только
  по точной ячейке проверенной карты импорта;
- локальная switch-таблица -- лишь с выполненным unsigned bound, полным
  сравнением byte-map и сопоставлением всех достижимых ветвей.

Вызов сверяется целью, внутрь не идёт: цель -- своё имя со своей проверкой.
"""
from __future__ import annotations

import re
from collections import Counter
from dataclasses import dataclass, field
from typing import Callable

from .binary import Binary
from .disasm import Insn, disassemble

_INVERSE = {
    "je": "jne", "jne": "je", "jg": "jle", "jle": "jg", "jl": "jge",
    "jge": "jl", "ja": "jbe", "jbe": "ja", "jb": "jae", "jae": "jb",
    "jp": "jnp", "jnp": "jp", "js": "jns", "jns": "js", "jo": "jno",
    "jno": "jo",
}
_HEX = re.compile(r"0x[0-9a-f]+")
_CELL = re.compile(r"^DWORD PTR ds:(0x[0-9a-f]+)$")
_LOAD = re.compile(r"^(e[a-d]x|e[sd]i|ebp),(0x[0-9a-f]+)$")
_BYTE_TABLE = re.compile(r"^(e[a-d]x|e[sd]i),BYTE PTR \[(e[a-d]x|e[sd]i)\+(0x[0-9a-f]+)\]$")
_JUMP_TABLE = re.compile(r"^DWORD PTR \[(e[a-d]x|e[sd]i)\*4\+(0x[0-9a-f]+)\]$")
_LIMIT = 4000


class Decoder:
    """Инструкция по адресу, с кешем окнами: декодирование с адреса
    однозначно, поэтому инструкция из окна, начатого раньше, та же."""

    def __init__(self, binary: Binary) -> None:
        self.binary = binary
        self.cache: dict[int, Insn] = {}

    def at(self, va: int) -> Insn | None:
        if va not in self.cache:
            # The last instruction of a window may be cut by the stop
            # address: keep only those that start well before it.
            for ins in disassemble(self.binary, va, va + 64):
                if ins.va == va or ins.va < va + 64 - 16:
                    self.cache.setdefault(ins.va, ins)
            if va not in self.cache:
                return None
        return self.cache[va]


def _direct(ins: Insn) -> int | None:
    if not (ins.mnem.startswith("j") or ins.mnem == "call") or not ins.ops:
        return None
    # objdump prints a target in an image with symbols without `0x`.
    first = ins.ops.split()[0]
    if not re.fullmatch(r"(0x)?[0-9a-f]+", first):
        return None
    return int(first, 16)


@dataclass
class Report:
    entries: int = 0
    steps: int = 0
    # регистр -> сколько вызовов и переходов через него
    through: Counter = field(default_factory=Counter)
    wrong: list[str] = field(default_factory=list)
    # оригинальный диапазон -> собранный диапазон, число сверенных ячеек
    tables: set[tuple[int, int, int]] = field(default_factory=set)
    # адреса инструкций и ячеек (оригинал, свой exe)
    imports: set[tuple[int, int, int, int]] = field(default_factory=set)


class Checker:
    def __init__(self, original: Binary, built: Binary,
                 names: dict[int, int],
                 data: Callable[[int], int] = lambda v: v,
                 *, import_slots: dict[int, int] | None = None) -> None:
        """`names`: адрес оригинала -> адрес тела в exe (`nfs_code_N`);
        `data`: адрес данных оригинала -> тот же адрес в exe."""
        self.data = data
        self.original = original
        self.orig = Decoder(original)
        self.ours = Decoder(built)
        self.built = built
        self.names = names
        self.named_at: dict[int, set[int]] = {}
        for original_va, at in names.items():
            self.named_at.setdefault(at, set()).add(original_va)
        # Import slots move independently of the copied data objects. Their
        # identity includes the DLL and the name (or ordinal), never just
        # the current loader word or a nearby slot's offset.
        self.original_imports = {at: (dll.lower(), name)
                                 for at, dll, name in original.imports()}
        self.built_imports = {at: (dll.lower(), name)
                              for at, dll, name in built.imports()}
        # Intentional loader adapters from the checked imports manifest
        # (e.g. ExitThroughLog) are exact slots, not a DLL-wide exemption.
        self.import_slots = import_slots or {}

    def _same_import(self, want: Insn, got: Insn) -> bool:
        if want.mnem != got.mnem or want.mnem not in ("call", "jmp"):
            return False
        o, b = _CELL.fullmatch(want.ops), _CELL.fullmatch(got.ops)
        if o is None or b is None:
            return False
        identity = self.original_imports.get(int(o.group(1), 16))
        mapped = self.import_slots.get(int(o.group(1), 16))
        if identity is not None and mapped is not None:
            return mapped == int(b.group(1), 16)
        return identity is not None and identity == self.built_imports.get(
            int(b.group(1), 16))

    @staticmethod
    def _table_bound(history: tuple[Insn, ...], index: str) -> int | None:
        """Только непосредственные cmp SLOT,K; ja; mov INDEX,SLOT.

        Ветка безусловно ограничивает беззнаковый индекс 0..K. История
        содержит уже сопоставленные инструкции именно этого пути, поэтому
        случайные байты перед входом или иной путь доказательством не служат.
        """
        if len(history) != 3:
            return None
        cmp, branch, load = history
        if cmp.mnem != "cmp" or branch.mnem != "ja" or load.mnem != "mov":
            return None
        if cmp.end != branch.va or branch.end != load.va:
            return None
        slot, sep, immediate = cmp.ops.rpartition(",")
        if not sep or not slot.startswith("DWORD PTR [") \
                or load.ops != f"{index},{slot}" \
                or not re.fullmatch(r"0x[0-9a-f]+", immediate):
            return None
        bound = int(immediate, 16)
        return bound if 0 <= bound <= 255 else None

    def _table(self, want: Insn, got: Insn, history: tuple[Insn, ...],
               report: Report) -> list[tuple[int, int]] | None:
        """Сравнить ограниченную byte-map и все её switch-ветви.

        None -- это не распознанная таблица; ValueError -- распознана, но
        её байты/тип/цели неверны. Адреса локальных таблиц не нормализуются
        как произвольные числа или адреса кода.
        """
        indices = None
        byte_o = _BYTE_TABLE.fullmatch(want.ops) if want.mnem == "movzx" else None
        if byte_o is not None:
            byte_b = _BYTE_TABLE.fullmatch(got.ops) if got.mnem == "movzx" else None
            dest, index, address = byte_o.groups()
            bound = self._table_bound(history, index)
            if bound is None:
                return None
            if byte_b is None or byte_b.groups()[:2] != (dest, index):
                raise ValueError("иная инструкция чтения byte-таблицы")
            o_base, b_base = int(address, 16), int(byte_b.group(3), 16)
            if not self.original.is_code(o_base) or not self.built.is_code(b_base):
                raise ValueError("локальная byte-таблица вне кода")
            o_bytes = self.original.read(o_base, bound + 1)
            b_bytes = self.built.read(b_base, bound + 1)
            if o_bytes is None or len(o_bytes) != bound + 1 or o_bytes != b_bytes:
                raise ValueError(f"byte-таблица 0x{o_base:08x}, {bound + 1} байт не совпадает")
            report.tables.add((o_base, b_base, bound + 1))
            indices = sorted(set(o_bytes))
            want, got = self.orig.at(want.end), self.ours.at(got.end)
            if want is None or got is None:
                raise ValueError("не декодируется переход byte-таблицы")
        jump_o = _JUMP_TABLE.fullmatch(want.ops) if want.mnem == "jmp" else None
        if jump_o is None:
            if indices is not None:
                raise ValueError("byte-таблица не заканчивается switch-переходом")
            return None
        jump_b = _JUMP_TABLE.fullmatch(got.ops) if got.mnem == "jmp" else None
        index, address = jump_o.groups()
        if indices is None:
            bound = self._table_bound(history, index)
            if bound is None:
                return None
            indices = list(range(bound + 1))
        elif index != dest:
            raise ValueError("switch использует иной регистр byte-таблицы")
        if jump_b is None or jump_b.group(1) != index:
            raise ValueError("иной switch-переход")
        o_base, b_base = int(address, 16), int(jump_b.group(2), 16)
        if not self.original.is_code(o_base) or not self.built.is_code(b_base):
            raise ValueError("локальная switch-таблица вне кода")
        branches = []
        for i in indices:
            o, b = self.original.u32(o_base + 4 * i), self.built.u32(b_base + 4 * i)
            if o is None or b is None or not self.original.is_code(o) \
                    or not self.built.is_code(b):
                raise ValueError(f"switch-ячейка {i} не указывает в код")
            if (o in self.names or b in self.named_at) and not self._same_target(o, b):
                raise ValueError(f"switch-ячейка {i} указывает на другое имя кода")
            branches.append((o, b))
        report.tables.add((o_base, b_base, len(indices)))
        return branches

    def _ours(self, b: int) -> tuple[Insn | None, int | None, str, str]:
        """Наша инструкция в b, приведённая: (инструкция, цель прямой
        передачи, мнемоника, регистр, через который она идёт, или "")."""
        ins = self.ours.at(b)
        if ins is None:
            return None, None, "", ""
        load = _LOAD.match(ins.ops) if ins.mnem == "mov" else None
        if load is not None:
            reg, value = load.groups()
            nxt = self.ours.at(ins.end)
            if nxt is not None and nxt.mnem in ("call", "jmp") \
                    and nxt.ops == reg:
                merged = Insn(va=ins.va, size=ins.size + nxt.size,
                              mnem=nxt.mnem, ops=value,
                              raw=f"{ins.raw}; {nxt.raw}")
                return merged, int(value, 16), nxt.mnem, reg
        if ins.mnem in ("call", "jmp"):
            cell = _CELL.match(ins.ops)
            if cell is not None:
                word = self.built.u32(int(cell.group(1), 16))
                if word is not None and word in self.named_at:
                    return ins, word, ins.mnem, ""
        return ins, _direct(ins), ins.mnem, ""

    def _operands(self, ops: str) -> str:
        """Адрес нашего кода в операнде -- адресом оригинала."""
        def one(m: re.Match) -> str:
            v = int(m.group(0), 16)
            names = self.named_at.get(v)
            return f"0x{min(names):x}" if names else m.group(0)
        return _HEX.sub(one, ops)

    def _original(self, ops: str) -> str:
        """Адрес данных оригинала в операнде -- адресом в своём exe."""
        return _HEX.sub(lambda m: f"0x{self.data(int(m.group(0), 16)):x}",
                        ops)

    def _same_target(self, o: int, b: int) -> bool:
        return o in self.named_at.get(b, ())

    def check(self, entry: int, report: Report) -> None:
        report.entries += 1
        start = self.names[entry]
        todo = [(entry, start, True, ())]
        seen: set[tuple[int, int, tuple[int, ...]]] = set()
        steps = 0
        while todo:
            o, b, first, history = todo.pop()
            if not first and self._same_target(o, b):
                continue
            state = (o, b, tuple(ins.va for ins in history))
            if state in seen:
                continue
            seen.add(state)
            steps += 1
            if steps > _LIMIT:
                report.wrong.append(f"0x{entry:08x}: больше {_LIMIT} шагов")
                return
            want = self.orig.at(o)
            got, t_b, m_b, reg = self._ours(b)
            if want is None or got is None:
                report.wrong.append(f"0x{entry:08x}: не декодируется "
                                    f"0x{o:08x} / 0x{b:08x}")
                return
            if reg:
                report.through[reg] += 1
            t_o = _direct(want)
            m_o = want.mnem
            where = f"0x{entry:08x} (0x{o:08x})"
            try:
                branches = self._table(want, got, history, report)
            except ValueError as why:
                report.wrong.append(f"{where}: {why}")
                continue
            if branches is not None:
                todo += [(a, z, False, ()) for a, z in branches]
                continue
            following = (history + (want,))[-3:]
            if m_o == "jmp" and m_b == "jmp" and t_o is not None \
                    and t_b is not None:
                todo.append((t_o, t_b, False, ()))
                continue
            if m_b == "jmp" and t_b is not None and t_b not in self.named_at:
                todo.append((o, t_b, False, history))
                continue
            if m_o == "jmp" and t_o is not None:
                todo.append((t_o, b, False, ()))
                continue
            if m_o in _INVERSE and m_b in _INVERSE \
                    and t_o is not None and t_b is not None:
                if m_b == m_o:
                    todo += [(t_o, t_b, False, ()),
                             (want.end, got.end, False, following)]
                elif m_b == _INVERSE[m_o]:
                    todo += [(t_o, got.end, False, ()),
                             (want.end, t_b, False, following)]
                else:
                    report.wrong.append(f"{where}: {want.raw} -- у нас "
                                        f"{got.raw}")
                continue
            if m_o == "call" and m_b == "call" and t_o is not None \
                    and t_b is not None:
                if not self._same_target(t_o, t_b):
                    report.wrong.append(
                        f"{where}: call 0x{t_o:08x} -- у нас call "
                        f"0x{t_b:08x} {sorted(self.named_at.get(t_b, ()))}")
                    continue
                todo.append((want.end, got.end, False, ()))
                continue
            import_o = _CELL.fullmatch(want.ops) if m_o in ("call", "jmp") else None
            if import_o is not None and int(import_o.group(1), 16) in self.original_imports:
                if self._same_import(want, got):
                    import_b = _CELL.fullmatch(got.ops)
                    assert import_b is not None
                    report.imports.add((want.va, got.va,
                                        int(import_o.group(1), 16),
                                        int(import_b.group(1), 16)))
                    if m_o == "call":
                        todo.append((want.end, got.end, False, ()))
                else:
                    report.wrong.append(f"{where}: {want.raw} -- у нас {got.raw}")
                continue
            if m_b == "jmp" and t_b is not None:
                # Our jump leaves for a name where the original goes on:
                # the original's own next instruction must be that name.
                if not self._same_target(o, t_b):
                    report.wrong.append(f"{where}: {want.raw} -- у нас "
                                        f"{got.raw}")
                continue
            if (m_o, self._original(want.ops)) \
                    != (m_b, self._operands(got.ops)):
                report.wrong.append(f"{where}: {want.raw} -- у нас "
                                    f"{got.raw}")
                continue
            if m_o.startswith("ret") or m_o == "jmp" or m_o.startswith("int"):
                continue
            todo.append((want.end, got.end, False, following))
        report.steps += steps


def check_entries(original: Binary, built: Binary, names: dict[int, int],
                  entries: set[int],
                  data: Callable[[int], int] = lambda v: v,
                  *, import_slots: dict[int, int] | None = None) -> Report:
    report = Report()
    checker = Checker(original, built, names, data, import_slots=import_slots)
    for va in sorted(entries):
        checker.check(va, report)
    return report

"""Отвязка от адресов: адрес кода как значение -- `CodeAddress`.

Вызов по адресу (`CodeAt`, `OriginalAt`) в своём exe уже идёт по имени
`nfs_code_N` (src/core/original.h). Остался адрес кода, который тело
отдаёт как значение: обратный вызов в таблицу, ключ-адрес, запись в
глобаль. У оригинала на этом месте непосредственный операнд с релокацией
в `.reloc`, у нас -- голый литерал `0x00618ac0u`, и в своём exe он ведёт
в область переходников.

Какой литерал -- адрес, решает не форма, а оригинал: литерал файла
заворачивается в `::nfs::CodeAddress(...)`, только если его значение
держит с релокацией непосредственным операндом (или ячейкой) тело,
зарегистрированное в том же файле, и значение -- внутри `.text`. Число,
похожее на адрес, но без релокации у оригинала (`0x00800080` в
арифметике видеодекодера), остаётся числом.

Не трогаются: аргумент `CodeAt`/`OriginalAt` (уже имя), `NFS_BIND_CODE`,
комментарии, аргумент шаблона `<...>` (там нужна константа; такие места
печатаются отдельно), строки.
"""
from __future__ import annotations

import collections
import re
from bisect import bisect_right
from pathlib import Path

from .areasrc import TEXT_END, TEXT_START

_REPLACE = re.compile(r"NFS_BIND_CODE\(\s*(0x[0-9a-fA-F]+)")
_LITERAL = re.compile(r"(?<![\w.])0[xX]([0-9a-fA-F]{6,8})([uU]?[lL]{0,2})"
                      r"(?![\w.])")
# Every file of the tree lives inside `namespace nfs`, where the name is
# found unqualified.
WRAP = "CodeAddress"
# Contexts in which a literal is already a name or has to stay a constant.
_CALLERS = ("CodeAt", "OriginalAt", "CodeAddress", "NFS_BIND_CODE",
            "NFS_BIND_ENTRY", "NFS_DIAGNOSTIC_CODE")


def pointer_operands(binary, con) -> dict[int, set[int]]:
    """Тело оригинала -> адреса кода, которые его инструкции держат
    словом с релокацией."""
    funcs = con.execute("SELECT va, end FROM func ORDER BY va").fetchall()
    starts = [va for va, _ in funcs]
    out: dict[int, set[int]] = collections.defaultdict(set)
    for cell in binary.relocations():
        if not TEXT_START <= cell < TEXT_END:
            continue
        value = binary.u32(cell)
        if value is None or not TEXT_START <= value < TEXT_END:
            continue
        i = bisect_right(starts, cell) - 1
        if i >= 0 and cell < funcs[i][1]:
            out[funcs[i][0]].add(value)
    return out


def _strip_comments(line: str, in_block: bool) -> tuple[str, bool]:
    """Строка без комментариев и строковых литералов -- пробелами той же
    длины, чтобы позиции совпадали с исходной."""
    out = []
    i = 0
    n = len(line)
    in_str = None
    while i < n:
        c = line[i]
        if in_block:
            if line.startswith("*/", i):
                in_block = False
                out.append("  ")
                i += 2
            else:
                out.append(" ")
                i += 1
            continue
        if in_str:
            out.append(" ")
            if c == "\\" and i + 1 < n:
                out.append(" ")
                i += 2
                continue
            if c == in_str:
                in_str = None
            i += 1
            continue
        if line.startswith("//", i):
            out.append(" " * (n - i))
            break
        if line.startswith("/*", i):
            in_block = True
            out.append("  ")
            i += 2
            continue
        if c in "\"'":
            in_str = c
            out.append(" ")
            i += 1
            continue
        out.append(c)
        i += 1
    return "".join(out), in_block


def _context(code: str, start: int) -> str | None:
    """Почему литерал на позиции `start` текста `code` (весь файл без
    комментариев и строк) трогать нельзя, или None. Смотрит назад до
    начала выражения, через переводы строк: список аргументов шаблона
    бывает открыт строкой выше."""
    before = code[max(0, start - 4000):start].rstrip()
    depth = 0
    for i in range(len(before) - 1, -1, -1):
        ch = before[i]
        if ch not in "<>":
            if ch in "();{}":
                break
            continue
        # A comparison or a shift is written with spaces round it
        # (`a < b`, `x >> 4`); a template's brackets are not.
        near = before[i - 1:i] + before[i + 1:i + 2]
        if near.isspace() and len(near) == 2 or ch in (
                before[i - 1:i], before[i + 1:i + 2]) or (
                ch == ">" and before[i - 1:i] == "-"):
            continue
        if ch == ">":
            depth += 1
        elif depth == 0:
            return "template"
        else:
            depth -= 1
    if before.endswith("("):
        head = before[:-1].rstrip()
        head = re.sub(r"<[^<>]*(<[^<>]*>[^<>]*)*>$", "", head)
        if any(head.endswith(c) for c in _CALLERS):
            return "named"
    line_start = code.rfind("\n", 0, start) + 1
    if any(c in code[line_start:start] for c in _CALLERS[3:]):
        return "named"
    # A constant expression cannot hold a symbol's address as a number:
    # the constant stays a number and its uses are wrapped instead.
    statement = max(code.rfind(c, 0, start) for c in ";{}") + 1
    if re.search(r"\bconstexpr\b", code[statement:start]):
        return "constexpr"
    # An operand of `asm` ("i" wants a constant; the template names it
    # with NFS_ASM_IMM) and the target of a preserve.h thunk, which ends
    # up as one.
    if re.search(r"\b(?:__asm__|asm)\b", code[statement:start]):
        return "asm"
    depth = 0
    for i in range(start - 1, statement - 1, -1):
        ch = code[i]
        if ch == ")":
            depth += 1
        elif ch == "(":
            if depth:
                depth -= 1
                continue
            head = code[statement:i].rstrip()
            if re.search(r"\b(?:NFS|LOCAL)_(?:PASS|TAKE|KEEP)\w*$", head):
                return "asm"
    return None


def rewrite(text: str, allowed: set[int]
            ) -> tuple[str, int, list[tuple[int, str]]]:
    """Текст с завёрнутыми литералами, их число и места, оставленные
    из-за контекста (номер строки, почему)."""
    lines = text.split("\n")
    stripped = []
    in_block = False
    for line in lines:
        code, in_block = _strip_comments(line, in_block)
        stripped.append(code)
    code = "\n".join(stripped)
    count = 0
    skipped: list[tuple[int, str]] = []
    out: list[str] = []
    last = 0
    for m in _LITERAL.finditer(code):
        value = int(m.group(1), 16)
        if value not in allowed:
            continue
        why = _context(code, m.start())
        if why in ("named", "constexpr", "asm"):
            continue
        if why is not None:
            skipped.append((code.count("\n", 0, m.start()) + 1,
                            f"{why}: 0x{value:08x}"))
            continue
        out.append(text[last:m.start()])
        out.append(f"{WRAP}({text[m.start():m.end()]})")
        last = m.end()
        count += 1
    out.append(text[last:])
    return "".join(out), count, skipped


def registered(src: Path) -> dict[Path, set[int]]:
    """Файл -> адреса, которые в нём регистрирует `NFS_BIND_CODE`."""
    out: dict[Path, set[int]] = collections.defaultdict(set)
    for path in src.rglob("*.cpp"):
        for m in _REPLACE.finditer(path.read_text()):
            out[path].add(int(m.group(1), 16))
    return out

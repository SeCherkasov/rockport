"""Самозагрузка, шаг 2: область переходников на месте `.text` оригинала.

С 30 сентября 2026 своему exe области уже не нужно: адрес кода там --
имя `nfs_code_N` (src/core/original.h), вызов, указатель в данных и
операнд идут прямо на тело, а на месте `.text` оригинала лежит пустой
резерв без байт в файле (src/selfboot/reserve.S). Проверка осталась
моделью: область той же длины, что `.text` оригинала, где у каждого
подменённого адреса -- `E9` на наше тело, как ставит `InstallAll`, а
везде остальное -- `int3`. Модель сверяет с оригиналом список
регистраций модуля и записи `src/selfboot/textdata.S`, если они есть.

Пары «адрес, тело» берутся из собранного модуля, а не из исходников: их
строит `NFS_DIAGNOSTIC_CODE` статическим инициализатором, по вызову
`HookRegistration::HookRegistration` на каждую подмену, и перед вызовом
лежат `movl $адрес,(%esp)` и `movl $тело,0x4(%esp)`. Тело называется
декорированным символом модуля; `rel32` перехода считает ассемблер
(`jmp "символ"` в `.S`).

Тела короче пяти байт переходом не достать: `E9` лёг бы на следующее тело.
Они пишутся на C++ под `NFS_BIND_ENTRY` (core/hook.h): модуль их не ставит,
свой exe зовёт по имени адреса. Сверяется собранное тело exe против
оригинала до `ret` с точностью до равносильных форм ответа (`push K;
pop eax` -- то же `mov eax,K`, `xor eax,eax; inc eax` -- то же 1).

Данные в `.text`, которые ещё читают, -- исходником:
`src/selfboot/textdata.S`, блок `nfs_at НАЧАЛО, КОНЕЦ`, сверяется с
байтами оригинала по диапазону. С 30 сентября 2026 таких нет: последние
три, массивы `DIOBJECTDATAFORMAT`, мертвы (форматы DirectInput даёт
libdinput8), и файл снят (src/selfboot/data/removed.txt).

Разбор блоков и модель области -- в `areasrc.py`.

Входы посреди тел оригинала, на которые указывают его таблицы или наш код
(обработчики диспетчера x87 CRT, фильтры и обработчики кадров SEH, чьи
таблицы кладут наши голые тела), -- метки `NFS_ASM_ENTRY` в наших голых
копиях (core/original.h). Их сверяет `pieces.py` по собранному exe:
бисимуляцией от метки и от адреса оригинала.
"""
from __future__ import annotations

import re
import subprocess
from dataclasses import dataclass, field
from pathlib import Path

from .binary import Binary
from .disasm import Insn, disassemble

from .areasrc import TEXT_END, TEXT_START, TEXTDATA_SOURCE, Blocks
from . import areasrc

JUMP = 5

_CTOR = "16HookRegistrationC"   # C1/C2: полный и базовый конструктор
_CALL = re.compile(r"\bcall\s+([0-9a-f]+) <([^>]+)>")
_STORE = re.compile(r"\bmovl\s+\$0x([0-9a-f]+),(0x4\(%esp\)|\(%esp\))")


@dataclass
class Area:
    # адрес оригинала -> декорированный символ нашего тела
    jumps: dict[int, str] = field(default_factory=dict)
    # регистрации, которые разбор не понял: (адрес вызова, почему)
    unparsed: list[tuple[int, str]] = field(default_factory=list)
    registrations: int = 0
    # адреса оригинала под NFS_BIND_ENTRY
    shorts: set[int] = field(default_factory=set)
    # адрес оригинала -> длина записи из TEXTDATA_SOURCE
    data: dict[int, int] = field(default_factory=dict)
    # адрес оригинала -> (конец, строки) той же записи
    data_blocks: Blocks = field(default_factory=dict)


def _symbols(asi: Path) -> dict[int, list[str]]:
    """Адрес в модуле -> имена, как их знает компоновщик (без -C)."""
    out: dict[int, list[str]] = {}
    text = subprocess.run(["i686-w64-mingw32-nm", "--defined-only",
                           str(asi)], capture_output=True, text=True,
                          check=True).stdout
    for line in text.splitlines():
        parts = line.split(maxsplit=2)
        if len(parts) == 3 and parts[1] in "Tt":
            out.setdefault(int(parts[0], 16), []).append(parts[2])
    return out


def _pick(names: list[str]) -> str:
    """Одно имя на адрес. Клон GCC (`.constprop`, `.isra`) не годится:
    верно имя самого тела, по которому его знает исходник."""
    plain = [n for n in names if "." not in n]
    return sorted(plain or names, key=len)[0]


def scan(asi: Path) -> Area:
    area = Area()
    names = _symbols(asi)
    dis = subprocess.run(["objdump", "-d", "--no-show-raw-insn", str(asi)],
                         capture_output=True, text=True, check=True).stdout
    stores: dict[str, int] = {}
    for line in dis.splitlines():
        call = _CALL.search(line)
        if call is not None:
            if _CTOR in call.group(2):
                area.registrations += 1
                at = int(line.split(":", 1)[0], 16)
                original = stores.get("(%esp)")
                body = stores.get("0x4(%esp)")
                if original is None or body is None:
                    area.unparsed.append((at, "аргументы не найдены"))
                elif not TEXT_START <= original < TEXT_END:
                    area.unparsed.append((at, f"адрес 0x{original:08x} "
                                              "вне .text оригинала"))
                elif body not in names:
                    area.unparsed.append((at, f"тело 0x{body:08x} без "
                                              "символа"))
                elif original in area.jumps:
                    area.unparsed.append((at, f"второй NFS_BIND_CODE на "
                                              f"0x{original:08x}"))
                else:
                    area.jumps[original] = _pick(names[body])
            stores.clear()
            continue
        store = _STORE.search(line)
        if store is not None:
            stores[store.group(2)] = int(store.group(1), 16)
        elif line.rstrip().endswith(">:"):
            stores.clear()
    return area


def read_textdata(path: Path = TEXTDATA_SOURCE
                  ) -> tuple[dict[int, int], list[str]]:
    """Записи `textdata.S`: адрес -> длина (`nfs_at НАЧАЛО, КОНЕЦ`)."""
    blocks, errors = areasrc.read_textdata(path)
    return {va: end - va for va, (end, _) in blocks.items()}, errors


def overlaps(area: Area, sizes: dict[int, int] | None = None
             ) -> list[tuple[int, int]]:
    """Соседние места ближе своей длины: второе затёрло бы первое.
    Переход -- пять байт, тело `NFS_BIND_ENTRY` -- `sizes[адрес]`."""
    sizes = sizes or {}
    span = {va: JUMP for va in area.jumps}
    for va in area.shorts:
        if va in span:
            return [(va, va)]
        span[va] = sizes.get(va, 1)
    for va, size in area.data.items():
        if va in span:
            return [(va, va)]
        span[va] = size
    starts = sorted(span)
    return [(a, b) for a, b in zip(starts, starts[1:]) if b - a < span[a]]


def write_source(area: Area, path: Path) -> None:
    """`.S` секции `.otext` (`areasrc.write_area`) с переходами: область
    модуля, сверяемая с оригиналом."""
    areasrc.write_area(path, area.data_blocks, area.jumps)


def assemble(source: Path, obj: Path) -> dict[int, str]:
    """Собрать `.S` и прочитать из объекта, что получилось на самом деле:
    адрес перехода -> символ его релокации. Сверяется то, что
    исполняется, а не то, что написано."""
    subprocess.run(["i686-w64-mingw32-as", "-o", str(obj), str(source)],
                   check=True)
    text = subprocess.run(["objdump", "-dr", "--no-show-raw-insn",
                           "-j", ".otext", str(obj)],
                          capture_output=True, text=True, check=True).stdout
    out: dict[int, str] = {}
    jump_at = None
    for line in text.splitlines():
        r = re.match(r"\s*([0-9a-f]+): (?:IMAGE_REL_I386_REL32|DISP32)\s+"
                     r"(\S+)", line)
        if r:
            if jump_at is not None:
                out[TEXT_START + jump_at] = r.group(2)
            jump_at = None
            continue
        m = re.match(r"\s*([0-9a-f]+):\s+(\S+)", line)
        if m:
            # Only a jump to a body carries a relocation; any other
            # instruction resets the wait.
            jump_at = (int(m.group(1), 16) if m.group(2) == "jmp"
                       else None)
    return out


def _until_ret(insns: list[Insn]) -> list[Insn]:
    for k, ins in enumerate(insns):
        if ins.mnem.startswith("ret"):
            return insns[:k + 1]
    return insns


def original_body(binary: Binary, va: int) -> list[Insn]:
    """Тело оригинала с `va` до первого `ret` (тела здесь короче пяти
    байт, окна в восемь хватает с запасом)."""
    return _until_ret(disassemble(binary, va, va + 8))


def _effect(insns: list[Insn]) -> tuple[tuple[str, ...], str, str] | None:
    """Что тело делает: инструкции, кроме тех, что дают ответ, ответ в
    `eax` (число, `al=0` или `как пришёл`) и `ret` с операндом. `None` --
    нет `ret` в окне."""
    other: list[str] = []
    stack: list[int] = []
    eax = "как пришёл"
    for ins in insns:
        ops = ins.ops.replace(" ", "")
        if ins.mnem.startswith("ret"):
            return tuple(other), eax, f"ret {ops}".strip()
        if ins.mnem == "xor" and ops == "eax,eax":
            eax = "0"
        elif ins.mnem == "xor" and ops == "al,al":
            eax = "al=0" if eax == "как пришёл" else eax
        elif ins.mnem == "inc" and ops == "eax" and eax.isdigit():
            eax = str(int(eax) + 1)
        elif ins.mnem == "push" and re.fullmatch(r"0x[0-9a-f]+", ops):
            stack.append(int(ops, 16))
        elif ins.mnem == "pop" and ops == "eax" and stack:
            eax = str(stack.pop())
        elif ins.mnem == "mov" and re.fullmatch(r"eax,0x[0-9a-f]+", ops):
            eax = str(int(ops[4:], 16))
        else:
            other.append(f"{ins.mnem} {ops}")
    return None


def _same(want: tuple, ours: tuple) -> bool:
    """`al=0` оригинала (ответ `bool`) покрывает наш ноль во весь `eax`."""
    if want == ours:
        return True
    return (want[0], want[2]) == (ours[0], ours[2]) and \
        want[1] == "al=0" and ours[1] == "0"


def built_names(built: Path) -> dict[int, int]:
    """Адрес оригинала -> адрес тела в своём exe, по `nfs_code_N`."""
    text = subprocess.run(["i686-w64-mingw32-nm", str(built)],
                          capture_output=True, text=True, check=True).stdout
    out: dict[int, int] = {}
    for line in text.splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[2].startswith("nfs_code_"):
            tail = parts[2][9:]
            if tail.isdigit():
                out[int(tail)] = int(parts[0], 16)
    return out


def entry_markers(text: str) -> tuple[set[int], list[str]]:
    """Компилятор раскрывает NFS_ASM_ENTRY, в том числе шаблонные адреса.

    Маркер — абсолютный ноль, а не дополнительное имя инструкции.
    Он определяет область обязательной машинной сверки, не её результат.
    """
    entries: set[int] = set()
    errors: list[str] = []
    for line in text.splitlines():
        parts = line.split()
        if len(parts) != 3 or not parts[2].startswith("nfs_asm_entry:"):
            continue
        tail = parts[2].split(":", 1)[1]
        if not tail.isdigit() or parts[1] not in "aA" \
                or int(parts[0], 16) != 0:
            errors.append(f"неверный маркер NFS_ASM_ENTRY: {line.strip()}")
            continue
        entries.add(int(tail))
    return entries, errors


def built_entries(built: Path) -> tuple[set[int], list[str]]:
    text = subprocess.run(["i686-w64-mingw32-nm", str(built)],
                          capture_output=True, text=True, check=True).stdout
    return entry_markers(text)


def mapped_import_slots(original: Binary, symbols: dict[str, int],
                        table: Path) -> tuple[dict[int, int], list[str]]:
    """Точные слоты адаптеров, явно объявленные в imports.txt.

    Обычные IAT-слоты сверяет pieces по каталогам PE. Для нашего адаптера
    manifest доказывает исходную идентичность и называет конкретную ячейку;
    контракт самого адаптера проверяется отдельно от внутреннего входа.
    """
    from . import datanames
    identities = {at: (dll.lower(), name)
                  for at, dll, name in original.imports()}
    out: dict[int, int] = {}
    errors: list[str] = []
    for at, (dll, name, symbol) in datanames.imports(table).items():
        if symbol.startswith("__imp_"):
            continue
        if identities.get(at) != (dll.lower(), name):
            errors.append(f"0x{at:08x}: адаптер импорта {dll}!{name} "
                          "не совпадает с каталогом оригинала")
        elif symbol not in symbols:
            errors.append(f"0x{at:08x}: нет ячейки адаптера {symbol} в exe")
        else:
            out[at] = symbols[symbol]
    return out, errors


def check_short(binary: Binary, built: Binary, shorts: set[int],
                names: dict[int, int]) -> tuple[dict[int, int], list[str]]:
    """Сверить каждое тело `NFS_BIND_ENTRY` своего exe с оригиналом: тот же
    `ret`, тот же ответ в `eax`, те же прочие инструкции. Отдаёт длины
    тел оригинала и расхождения."""
    sizes: dict[int, int] = {}
    wrong: list[str] = []
    for va in sorted(shorts):
        want = original_body(binary, va)
        sizes[va] = sum(i.size for i in want)
        if not want or not want[-1].mnem.startswith("ret"):
            wrong.append(f"0x{va:08x}: у оригинала нет ret за 8 байт")
            continue
        if sizes[va] >= JUMP:
            wrong.append(f"0x{va:08x}: у оригинала {sizes[va]} байт -- "
                         "это место перехода, а не NFS_BIND_ENTRY")
            continue
        at = names.get(va)
        if at is None:
            wrong.append(f"0x{va:08x}: в exe нет nfs_code_{va}")
            continue
        ours = _until_ret(disassemble(built, at, at + 16))
        mine = _effect(ours)
        if mine is None or not _same(_effect(want), mine):
            wrong.append(f"0x{va:08x}: "
                         f"оригинал {'; '.join(i.raw for i in want)} -- "
                         f"у нас {'; '.join(i.raw for i in ours) or 'ничего'}")
    return sizes, wrong


def otext_bytes(obj: Path) -> bytes:
    """Байты собранной `.otext`; смещение 0 -- адрес `TEXT_START`."""
    raw = obj.with_suffix(".bin")
    subprocess.run(["i686-w64-mingw32-objcopy", "-O", "binary",
                    "--only-section=.otext", str(obj), str(raw)], check=True)
    return raw.read_bytes()


def _resolved(obj: Path, image: bytes) -> bytes:
    """Байты `.otext` с решёнными `DIR32` на метки данных: `rdata_XXXXXXXX`
    (и `data_`, `bss_`) называет свой адрес, смещение лежит в самом слове.
    Иначе запись с указателем сверялась бы с нулём на месте релокации."""
    text = subprocess.run(["objdump", "-r", "-j", ".otext", str(obj)],
                          capture_output=True, text=True, check=True).stdout
    out = bytearray(image)
    for line in text.splitlines():
        m = re.match(r"([0-9a-f]{8}) (?:dir32|DIR32)\s+"
                     r"(?:rdata|data|bss)_([0-9A-Fa-f]{8})$", line.strip())
        if not m:
            continue
        at = int(m.group(1), 16)
        addend = int.from_bytes(out[at:at + 4], "little")
        value = (int(m.group(2), 16) + addend) & 0xFFFFFFFF
        out[at:at + 4] = value.to_bytes(4, "little")
    return bytes(out)


def check_data(binary: Binary, area: Area, obj: Path) -> list[str]:
    """Байты `area.data` в собранной `.otext` против образа."""
    image = _resolved(obj, otext_bytes(obj))
    wrong: list[str] = []
    for va, size in sorted(area.data.items()):
        at = va - TEXT_START
        if image[at:at + size] != binary.read(va, size):
            wrong.append(f"0x{va:08x}: {size} байт не совпали с образом")
    return wrong

"""Извлечь только машинные тела и ячейки, нужные двум прямым сверкам."""
import argparse
import hashlib
from pathlib import Path
import re
import subprocess

import pefile


def run(tool, *arguments):
    return subprocess.check_output(["i686-w64-mingw32-" + tool, *arguments], text=True)


def extract(case, view, output):
    entries = {}
    for line in run("nm", "--defined-only", str(view)).splitlines():
        if match := re.fullmatch(r"([0-9a-fA-F]+) ([TtDdRr]) (.+)", line):
            entries[match[3]] = (int(match[1], 16), match[2])

    def symbol(fragment, kind):
        found = [(name, address) for name, (address, tag) in entries.items()
                 if fragment in name and tag.lower() == kind]
        if len(found) != 1:
            raise SystemExit(f"Неоднозначный символ {fragment}: {found}")
        return found[0]

    if case == "heli":
        names = ["SkidHit_412b40", "14ReadSkidFacing", "13ChooseSkidAim",
                 "13FollowSkidAim", "9RootBelow", "16PublishSkidPoint"]
        cell = symbol("soundAISlot", "d")[1]
        threshold = symbol("earlySharedFloatFour", "r")[1]
        data_size = 4
        retail_calls = {0x004010D0}
        retail_cells = {0x89106c, 0x89064c, 0x891074, 0x890604, 0x891070}
        extra = {"kDirectRootAddress": 0x004010D0, "kDirectSpeechAddress": cell}
    else:
        names = ["LinearSampleResampler6VectorE", "LinearSampleResampler14VectorIncoming"]
        cell = symbol("linearResamplerData", "d")[1]
        if cell % 16:
            raise SystemExit("Потеряно SSE-выравнивание scratch")
        data_size = 0x70
        retail_calls, retail_cells = set(), set()
        extra = {"kDirectScratchAddress": cell + 0x20}

    functions = dict(symbol(name, "t") for name in names)
    pe = pefile.PE(str(view))
    base = pe.OPTIONAL_HEADER.ImageBase
    if base != 0x00a80000 or pe.FILE_HEADER.Machine != 0x14c:
        raise SystemExit("Ожидается 32-битный PE с базой 0x00a80000")
    sections = {s.Name.rstrip(b"\0").decode("ascii"): s for s in pe.sections}
    spans = {}

    def copy(address, length, section):
        if not 0x00a80000 <= address < address + length <= 0x02000000:
            raise SystemExit(f"Прямое тело/ячейка за границами стенда: {address:08x}")
        s = sections[section]
        relative = address - base - s.VirtualAddress
        if not 0 <= relative <= min(s.Misc_VirtualSize, s.SizeOfRawData) - length:
            raise SystemExit(f"Диапазон {address:08x}+{length:#x} вне {section}")
        offset = s.PointerToRawData + relative
        data = pe.__data__[offset:offset + length]
        if len(data) != length:
            raise SystemExit("Данные секции обрезаны")
        spans[address] = data

    copy(cell, data_size, ".data")
    if case == "heli":
        # ChooseSkidAim passes this constant by address to RootBelow.
        copy(threshold, 4, ".rdata")
    seen_calls, seen_cells = set(), set()
    for name, start in functions.items():
        asm = run("objdump", "-d", "-w", "-Mintel", "--disassemble=" + name, str(view))
        instructions = re.findall(r"^\s*([0-9a-f]+):\s*((?:[0-9a-f]{2} )+)\s+(.+)$", asm, re.M)
        if not instructions or int(instructions[0][0], 16) != start:
            raise SystemExit(f"Не прочитано машинное тело {name}")
        end = int(instructions[-1][0], 16) + len(instructions[-1][1].split())
        if not 0 < end - start < 0x4000:
            raise SystemExit(f"Неожиданная длина {name}")
        copy(start, end - start, ".text")
        for _, _, insn in instructions:
            if branch := re.match(r"(?:call|j\w+)\s+([0-9a-f]+)\s+<", insn):
                dest = int(branch[1], 16)
                if dest in retail_calls:
                    seen_calls.add(dest)
                elif not start <= dest < end and dest not in functions.values():
                    raise SystemExit(f"Новая машинная зависимость {name}: {insn}")
            elif re.match(r"j\w+\s+.*(?:PTR|\b(?:eax|ecx|edx|ebx|esi|edi)\b)", insn):
                raise SystemExit(f"Косвенный переход вне узкого контракта {name}: {insn}")
            for width, address in re.findall(r"(DWORD|QWORD|XMMWORD) PTR (?:ds:0x|\[0x)([0-9a-f]+)", insn):
                ref = int(address, 16)
                length = {"DWORD": 4, "QWORD": 8, "XMMWORD": 16}[width]
                if ref in retail_cells and length == 4:
                    seen_cells.add(ref)
                elif cell <= ref and ref + length <= cell + data_size:
                    pass
                elif case == "heli" and length == 4:
                    copy(ref, length, ".rdata")
                else:
                    raise SystemExit(f"Новая зависимость данных {name}: {insn}")
            for address in re.findall(r",0x([0-9a-f]+)\b", insn):
                ref = int(address, 16)
                if base <= ref < base + pe.OPTIONAL_HEADER.SizeOfImage:
                    if case != "heli" or ref != threshold:
                        raise SystemExit(f"Неизвестный непосредственный адрес {name}: {insn}")
            # objdump omits the width on mov accumulator, moffs.
            for address in re.findall(r"\beax,ds:0x([0-9a-f]+)", insn):
                if case != "heli" or int(address, 16) != cell:
                    raise SystemExit(f"Неизвестная ячейка {name}: {insn}")
    if seen_calls != retail_calls or seen_cells != retail_cells:
        raise SystemExit("Не подтверждены переходы и ячейки оригинала из exeview")

    digest = hashlib.sha256(view.read_bytes()).hexdigest()
    addresses = {"kDirectAddress": next(iter(functions.values())), **extra}
    parts = ["// Extracted from the linked comparison view."]
    parts.extend(f"static constexpr unsigned {name} = 0x{value:08x}u;"
                 for name, value in addresses.items())
    parts.append(f'static constexpr char kDirectViewHash[] = "{digest}";')
    for i, (_, data) in enumerate(sorted(spans.items())):
        rows = (",".join(f"0x{x:02x}" for x in data[j:j + 24])
                for j in range(0, len(data), 24))
        parts.append(f"static constexpr unsigned char kDirectSpan{i}[] = {{\n" + ",\n".join(rows) + "\n};")
    parts.append("static constexpr nfs::diff::DirectSpan kDirectSpans[] = {")
    for i, address in enumerate(sorted(spans)):
        parts.append(f"    {{0x{address:08x}u, kDirectSpan{i}, sizeof kDirectSpan{i}}},")
    parts.append("};")
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text("\n".join(parts) + "\n")
    print(f"{case}: {len(spans)} диапазонов, view SHA256 {digest}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("view", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--case", choices=("heli", "resample"), required=True)
    args = parser.parse_args()
    extract(args.case, args.view, args.output)

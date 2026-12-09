"""Реестр кандидатов пересечения массивов без вывода длины или типа.

Критерий: две различные именованные базы, общий сохранённый свидетель тела,
и младшая база накрывает старшую первым шагом либо первой шириной доступа.
Это пересечение оболочек записей, а не доказанная длина массива. JSON хранит
не более трёх тел на профиль: отсутствие общего тела ничего не доказывает.
Дополнительно перечисляются буквальные NFS_AT(base, offset), переходящие
в другой именованный объект текущей карты. Их ширина остаётся неизвестной.
"""
from __future__ import annotations

import argparse
import bisect
import csv
import hashlib
import json
import math
from pathlib import Path
import re

COLUMNS = ("class", "base_a", "symbol_a", "base_b", "symbol_b", "step_a", "width_a",
           "kind_a", "step_b", "width_b", "kind_b", "range_a", "range_b", "count_end",
           "witnesses", "source", "reason", "input_sha256")
SYMBOL = r"(?:bss|data|rdata)_[0-9A-Fa-f]{8}"


def symbols(root):
    result = {}
    for path in sorted((root / "src").glob("**/original_data/**/objects.h")):
        for name in re.findall(r"extern unsigned char (" + SYMBOL + r")\[\]", path.read_text()):
            result[int(name[-8:], 16)] = name
    return result


def possible_byte_overlap(a, step_a, width_a, b, step_b, width_b):
    """Пересечение периодических байтов при НЕОГРАНИЧЕННЫХ индексах."""
    period = math.gcd(step_a, step_b)
    return any((b + j - a - i) % period == 0
               for i in range(width_a) for j in range(width_b))


def array_pairs(observations, names):
    rows = sorted((a, tuple(profile), tuple(sorted(set(witnesses))))
                  for a, profile, witnesses in observations
                  if a in names and profile[0] > 0 and profile[1] > 0)
    result = []
    for i, (a, (sa, wa, ka), fa) in enumerate(rows):
        for b, (sb, wb, kb), fb in rows[i+1:]:
            if b >= a + max(sa, wa):
                break
            if b <= a:
                continue
            shared = sorted(set(fa) & set(fb))
            if not shared:
                continue
            overlap = possible_byte_overlap(a, sa, wa, b, sb, wb)
            result.append(dict(class_="possible-periodic-byte-overlap" if overlap else "record-envelope-only",
                base_a=f"0x{a:08X}", symbol_a=names[a], base_b=f"0x{b:08X}", symbol_b=names[b],
                step_a=str(sa), width_a=str(wa), kind_a=ka, step_b=str(sb), width_b=str(wb), kind_b=kb,
                range_a=f"first-access:[0x{a:08X},0x{a+wa:08X});period={sa}",
                range_b=f"first-access:[0x{b:08X},0x{b+wb:08X});period={sb}",
                count_end="unknown", witnesses=",".join(f"0x{x:08X}" for x in shared), source="",
                reason="finite counts and full array extents absent; periodic bytes may overlap" if overlap else
                       "periodic bytes disjoint; one-step envelopes overlap; possible record fields, no type inferred"))
    return result


def source_interiors(root, names):
    """Только буквальные смещения; выражения с индексом не угадываются."""
    starts = sorted(names)
    pattern = re.compile(r"\bNFS_AT(?:_INT)?\(\s*(" + SYMBOL + r")\s*,\s*(0x[0-9a-fA-F]+|[0-9]+)[uU]?\s*\)")
    result = []
    for path in sorted((root / "src/game").rglob("*.cpp")):
        text = path.read_text()
        # Preserve line numbers while removing comments.
        text = re.sub(r"/\*.*?\*/|//[^\n]*", lambda m: "\n" * m[0].count("\n"), text, flags=re.S)
        for match in pattern.finditer(text):
            name, offset_text = match.groups()
            a, offset = int(name[-8:], 16), int(offset_text, 0)
            at = a + offset
            index = bisect.bisect_right(starts, at) - 1
            if index < 0 or a not in names or starts[index] <= a:
                continue
            b = starts[index]
            result.append(dict(class_="literal-interior-reference", base_a=f"0x{a:08X}", symbol_a=name,
                base_b=f"0x{b:08X}", symbol_b=names[b], step_a="unknown", width_a="unknown", kind_a="unknown",
                step_b="unknown", width_b="unknown", kind_b="unknown", range_a=f"address:0x{at:08X}",
                range_b="unknown", count_end="unknown", witnesses="unknown",
                source=f"{path.relative_to(root)}:{text.count(chr(10), 0, match.start())+1}",
                reason=f"literal offset=0x{offset:X} reaches later symbol; width, ownership and access direction not inferred"))
    return result


def witness_sources(root):
    result = {}
    for path in sorted((root / "src/game").rglob("*.cpp")):
        text = path.read_text()
        text = re.sub(r"/\*.*?\*/|//[^\n]*", lambda m: "\n" * m[0].count("\n"), text, flags=re.S)
        for match in re.finditer(r"\bNFS_(?:REPLACE|SHORT)\(\s*0x([0-9a-fA-F]+)[uU]?\s*,", text):
            address = int(match[1], 16)
            location = f"{path.relative_to(root)}:{text.count(chr(10), 0, match.start())+1}"
            result.setdefault(address, []).append(location)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("observations", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[2])
    args = parser.parse_args()
    raw = args.observations.read_bytes()
    data = json.loads(raw)
    model = args.root / "tools/nfsre/datatypes.py"
    model_sha = hashlib.sha256(model.read_bytes()).hexdigest()
    if data.get("source_sha256") != model_sha:
        raise SystemExit("Снимок arrays создан другой версией datatypes.py; нужен новый анализ")
    names = symbols(args.root)
    pairs = array_pairs(data["arrays"], names)
    locations = witness_sources(args.root)
    for row in pairs:
        row["source"] = ";".join(location for address in row["witnesses"].split(",")
                                 for location in locations.get(int(address, 16), [])) or "unknown"
    interior = source_interiors(args.root, names)
    digest = hashlib.sha256(raw).hexdigest()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with args.output.open("w", newline="") as out:
        writer = csv.DictWriter(out, COLUMNS, delimiter="\t", lineterminator="\n")
        writer.writeheader()
        for row in pairs + interior:
            row["class"] = row.pop("class_")
            row["input_sha256"] = digest
            writer.writerow(row)
    print(f"Снимок: {args.observations}; SHA256 {digest}; source_sha256={model_sha}")
    print(f"Наблюдений={len(data['arrays'])}; профильных пар={len(pairs)}; адресных пар={len(set((r['base_a'],r['base_b']) for r in pairs))}; буквальных ссылок={len(interior)}")
    print("Число 38 не является baseline: исторический критерий и вход не установлены по данному снимку. Длины, число элементов и типы не доказаны.")
    print(f"Реестр: {args.output}")


if __name__ == "__main__":
    main()

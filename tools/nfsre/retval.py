"""Возвращаемое значение: оригинал кладёт его в eax, а мы — нет.

Проверка заведена после краха в челлендже 29 августа 2026.

`0x0077A740` — шаг итератора. Он меняет объект и **возвращает** элемент; все
двенадцать его вызовов написаны одинаково: `call`, `cmp eax,ebx` против
обнулённого ebx, `mov ecx,[eax]`. Наша подмена была объявлена `void`. Объект
она меняла верно, поэтому молчали все проверки разом: операнд `ret` сходится
(`abi`), адреса сходятся (`consts`), лишних записей нет (`regs`), оригинал не
читает ничего лишнего (`livein`), на месте функция не вызывается (`alias`), а
`make diff` сравнивал арену — и она совпадала. В eax оставалось то, что туда
положил наш собственный код: четвёрка. Первый же `mov ecx,[eax]` прочитал
адрес 0x00000004.

Проверка спрашивает у вызывающих. Если хоть один из них читает eax после
`call`, не записав его, — оригинал возвращает значение. Если наша подмена при
этом объявлена `void`, значение теряется.

Обратное (мы возвращаем то, чего оригинал не возвращает) безвредно: лишний
eax никто не читает, и это уже видит `regs`.
"""

from __future__ import annotations

import re
from pathlib import Path

# Разбор исходника у нас общий с livein: те же границы областей видимости, та
# же голова определения. Заводить второй разбор — значит завести и второе
# место, где он разойдётся с первым.
from .livein import (_blank, _DEFINITION, _KEYWORD, _covering,  # noqa: F401
                     _scopes, replacements, sources)

__all__ = ["sources", "replacements", "read_returns", "load_baseline"]

# Всё, что стои́т в голове определения и типом не является.
_NOISE = re.compile(r"\b(?:NFS_THISCALL|NFS_STDCALL|NFS_FASTCALL|NFS_REGPARM3"
                    r"|__thiscall|__stdcall|__fastcall|__cdecl"
                    r"|static|inline|extern|constexpr)\b"
                    r"|__attribute__\s*\(\((?:[^()]|\([^()]*\))*\)\)")

_TEMPLATE_HEAD = re.compile(r"template\s*<[^>]*>")

# Переходники из core/preserve.h: имя задаёт макрос, обычным разбором
# определения его не видно. У варианта с `_R` тип стои́т вторым аргументом,
# у варианта без него возвращаемого значения нет вовсе.
#
# Семейств три, и все три разворачиваются в одну и ту же голову
# `__attribute__((naked)) returns name params`: `NFS_KEEP_…` бережёт ничей
# регистр вокруг нашего тела, `NFS_PASS_…` кладёт регистр перед чужим вызовом,
# `NFS_TAKE_…` принимает аргумент в регистре. Пока здесь стояло одно `KEEP`,
# шесть подмен семейства `TAKE` числились в счётчике «тип возврата не
# разобран»: атрибут появляется только после разворачивания макроса, и
# `_NAKED_DEF` их не видит тоже. Голыми они при этом не являются — asm там
# лишь обёртка, а ширину ответа честно обещает тип в самом макросе.
_PRESERVE_R = re.compile(r"NFS_(?:KEEP|PASS|TAKE)_\w+?_"
                         r"(?:CDECL|STDCALL|THISCALL|FASTCALL"
                         r"|REGPARM3)_R\s*\(\s*\d+\s*,\s*([^,]+?)\s*,"
                         r"\s*(\w+)\s*,")
_PRESERVE_PLAIN = re.compile(r"NFS_(?:KEEP|PASS|TAKE)_\w+?_"
                             r"(?:CDECL|STDCALL|THISCALL|FASTCALL"
                             r"|REGPARM3)\s*\(\s*\d+\s*,\s*(\w+)\s*,\s*\(")


# Атрибут разрывает голову определения — в ней нет места круглым скобкам, ровно
# как у `regparm` в livein. Поэтому голая функция ищется отдельным проходом, а
# не по голове: иначе `TruncateToInt64` выглядит обычным `void`.
_NAKED_DEF = re.compile(r"__attribute__\s*\(\(\s*naked\s*\)\)"
                        r"[\w:*&<>,\s]*?\b(\w+)\s*\(")

# Тот же разрыв у regparm, только тип стои́т ПЕРЕД атрибутом и потому уцелел:
# `unsigned long long __attribute__((regparm(1))) Hash64Buffer(`.
_REGPARM_DEF = re.compile(r"([A-Za-z_][\w:*&<>,\s]{0,120}?)"
                          r"__attribute__\s*\(\(\s*regparm\s*\(\s*\d\s*\)\s*\)\)"
                          r"\s*(\w+)\s*\(")

# Определение члена вне класса: `void Класс::Метод(` — квалификатор остаётся
# в голове, и без него имя `Метод` сливается со свободной функцией рядом.
_QUALIFIER = re.compile(r"(\w+)\s*::\s*$")


def kind_of_head(head: str) -> str:
    """«void», «value» или «naked» по голове определения.

    У голой функции тип в исходнике ничего не обещает: eax задаёт её asm.
    `TruncateToInt64` объявлен `void` и кладёт в edx:eax ответ `_ftol` — это
    единственно возможная запись, у соглашения `_ftol` нет спелла на C.
    """
    text = _TEMPLATE_HEAD.sub(" ", head)
    text = _NOISE.sub(" ", text)
    return "void" if text.split() == ["void"] else "value"


def read_returns(paths: list[Path]) -> dict[str, set[str]]:
    """Имя (короткое и с пространствами имён) -> {«void»} / {«value»}."""
    found: dict[str, set[str]] = {}

    def note(name: str, spaces: list[str], kind: str) -> None:
        # Имя кладётся под каждым суффиксом пространств: NFS_BIND_CODE пишет его
        # то полностью, то от ближайшего видимого уровня.
        found.setdefault(name, set()).add(kind)
        for cut in range(len(spaces)):
            prefix = "::".join(spaces[cut:])
            found.setdefault(f"{prefix}::{name}", set()).add(kind)

    for path in paths:
        text = path.read_text(encoding="utf-8", errors="replace")
        spaces, classes = _scopes(text)
        # Комментарии гасятся ДО поиска определений, с сохранением позиций:
        # строка «// add 0x00478F60» вместе со следующей за ней читалась как
        # голова определения, и пятьдесят пять подмен теряли тип возврата.
        code = _blank(text)

        for m in _DEFINITION.finditer(code):
            head = m.group(1)
            # По слову, а не по подстроке: список параметров шаблона содержит
            # «if» внутри имён, и такие головы разбирать нечем.
            if _KEYWORD.search(head):
                continue
            owner = _covering(m.start(), classes)
            qualified = _QUALIFIER.search(head)
            if qualified is not None:
                owner = owner + [qualified.group(1)]
            name = "::".join(owner + [m.group(2)])
            note(name, _covering(m.start(), spaces), kind_of_head(head))

        for m in _REGPARM_DEF.finditer(code):
            note(m.group(2), _covering(m.start(), spaces),
                 kind_of_head(m.group(1)))

        for m in _NAKED_DEF.finditer(text):
            # Голая функция ставит eax сама, и тип в исходнике за неё не
            # отвечает: `TruncateToInt64` объявлен `void` и кладёт в edx:eax
            # ответ `_ftol` — у этого соглашения нет спелла на C.
            note(m.group(1), _covering(m.start(), spaces), "naked")

        for m in _PRESERVE_R.finditer(text):
            note(m.group(2), _covering(m.start(), spaces),
                 kind_of_head(m.group(1)))
        for m in _PRESERVE_PLAIN.finditer(text):
            note(m.group(1), _covering(m.start(), spaces), "void")
    return found


def load_baseline(path: Path) -> set[int]:
    """Адреса, где расхождение разобрано и признано законным."""
    out: set[int] = set()
    if not path.exists():
        return out
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.split("#", 1)[0].strip()
        if line:
            out.add(int(line, 16))
    return out

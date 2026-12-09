"""Полярность ответа вызванной функции: какая ветвь достаётся её нулю.

Двадцать восьмая проверка, заведённая 20 сентября 2026 после девяти заездов
половинного деления.

`AITrafficManager::FindSpawnPoint` (`0x00437DC0`) звала
`AITrafficManager::FindCollisions` (`0x004109C0`) и принимала её единицу за
успех, тогда как единица там значит «здесь уже что-то стои́т». Оригинал:

    00438076  call 0x4109c0
    0043807b  test al,al
    0043807d  je   0x4380a7      ; НОЛЬ -> mov al,1; ret 0x4 -- место чистое
    0043807f  ...                ; не ноль -> следующий кандидат, виток цикла

У нас стояло `if (FindCollisions(...)) return true;` — наоборот. Машина
ставилась туда, где уже что-то есть, а каждая свободная точка отвергалась:
трафик редел почти до пустоты, потому что обход добегал до конца списка
кандидатов ни с чем, а редкая поставленная машина оказывалась внутри дома или
под дорогой — живая для физики, с `IRenderable`, отвечающая «да» на
`IsRenderable` и невидимая.

**Молчали все двадцать семь прежних, и не по недосмотру.** Операнд `ret`,
соглашение, число аргументов, регистры, границы записи, ширина ответа и
структура вызовов сходятся у обеих сторон: расходится лишь то, какая ветвь
достаётся нулю чужого ответа. `make polarity` сравнивает выражение, уходящее
вызывающему, — а у тела `void` уходящего выражения нет вовсе. `make guards`
спрашивает про отказ на нулевом **аргументе**, а не на чужом **ответе**.
`make calls` видит, что вызов сделан, и не спрашивает, как прочтён его ответ.

Устройство:

* **ветвь классифицируется по содержанию, а не по направлению перехода.** У
  MSVC и GCC расположение блоков разное, и `je` против `jne` сравнивать как
  текст нельзя: одна и та же полярность пишется обоими способами. Поэтому
  каждая из двух ветвей получает ярлык — `ret:N` (возврат с таким значением в
  `eax`), `ret:?` (возврат, чьё значение собрано не из литерала), `loop`
  (переход на цикл, то есть следующий виток), `call:АДРЕС` (первый вызов,
  принадлежащий этой ветви одной) или `далее`, — и сравниваются пары ярлыков.
  Сильных исходов два: `ret` и `loop`. Вызов сильным исходом не бывает: у
  MSVC на ветви стои́т `jne` прямо на виток, а GCC кладёт туда же продолжение
  цикла с вызовом через слот таблицы, и ярлык по первому вызову сравнивал бы
  расположение блоков вместо смысла; берётся он только там, где сильного
  исхода нет, и только **до схода** ветвей — ниже точки слияния вызов общий
  обеим. `ret:?` совместим с любым `ret:N`: GCC собирает ответ в регистре
  (`mov eax,edx` перед `ret`) там, где MSVC пишет `mov al,1`, и требовать
  совпадения значения значило бы выбросить ровно то место, ради которого
  проверка заведена;

* **находкой считается только перестановка, и только между известными
  исходами.** Оригинал говорит `(A, B)`, мы говорим `(B, A)`, и `A != B` —
  это инверсия и ничто иное. Всякое прочее несовпадение ярлыков идёт в долг
  разбора и печатается числом. `далее` в находку не входит вовсе: это не
  исход, а признак того, что разбор до исхода не дошёл, и перестановка
  «известное против недочитанного» доказывает не инверсию, а разное
  расположение блоков. Первая же находка проверки была именно такой:
  `UpdateFilterScreen_554df0` зовёт `0x0054E760` двенадцать раз, и при
  согласии сторон по существу одна пара вышла `(ret:?, далее)` против
  `(далее, ret:?)`. Правило про саму перестановку заведено сразу, а не после
  первой ложной находки: у проверки с пустым остатком ложная находка — худший
  вид ошибки, потому что делает следующую настоящую неотличимой от
  разобранной;

* **наша сторона разворачивается до формы оригинала.** MSVC разворачивал одно
  обращение девять раз подряд, а у нас оно написано помощником своего файла,
  и GCC его не сложил: места вызова цели лежат внутри помощника, а тело
  подмены их не содержит вовсе. Помощник поэтому встраивается в модель
  исполнения (`expand_helpers`), и его `ret` превращается в переход за вызов,
  так что ветвь продолжается там же, где продолжается у оригинала. Подмены не
  встраиваются никогда: там, где оригинал делает `call`, вызов обязан
  остаться вызовом;

* **обе стороны исполняются, а не читаются.** Оригинал берётся из образа,
  наша сторона — из собранного модуля (`objdump`), как у `polarity`, `width`
  и `guards`. Вызов по адресу у нас компилируется в `mov eax,0xADDR;
  call eax`, поэтому цель опознаётся через достигающие константы
  (`calls._reaching`) — по потоку управления, а не линейным проходом;

* **вызовы сопоставляются по цели и порядку.** Тело, зовущее одну цель дважды,
  сверяется по очереди вызовов; если число разобранных вызовов одной цели у
  сторон разошлось — GCC мог свернуть или удвоить, — пара не сверяется вовсе и
  идёт в долг.

Чего проверка не видит:

* **ответ, прочитанный не сразу.** Если между `call` и проверкой результата
  стои́т работа, переписывающая `eax`, связь теряется — разбор отвечает «не
  разобрано», а не «сходится»;
* **ответ, ушедший в переменную и проверенный много позже**, в том числе через
  `mov edx,eax` и ветвление в другом блоке: копия отслеживается только до
  первой перезаписи внутри окна;
* **полярность, выраженную не нулём.** `cmp eax,0x2` и разбор кодов возврата к
  этому классу не сводятся: у них нет общей формы, а ярлык «не ноль» перестаёт
  быть одним исходом;
* **цель, которую GCC заинлайнил**: вызова нет, и сверять нечего. Это область
  `make byname`, которая такие места считает отдельно;
* **исход за условным переходом.** Ярлык берётся линейным ходом вперёд, и
  условный переход по дороге проходится насквозь: ветвь, у которой один путь
  ведёт к возврату, а другой к витку, названа по тому, который лежит ниже по
  тексту. Обе стороны меряются одним правилом, а находкой считается только
  перестановка, так что расхождение расположения даёт долг, а не ложную
  находку; но ветвь, у которой исход **действительно** зависит от второго
  условия, эта проверка огрубляет, и спрашивать про неё надо иначе.
"""

from __future__ import annotations

import re
from collections import Counter, deque
from pathlib import Path

# `mov eax,0x4109c0` -- число, доезжающее до `call eax`.
_IMM = re.compile(r"^([a-z]{2,3}),0x([0-9a-f]+)$")
_BARE_HEX = re.compile(r"^(?:0x)?([0-9a-f]+)$")

# Проверка ответа на ноль: `test al,al`, `test eax,eax`, `cmp eax,0x0`.
_TEST_SELF = re.compile(r"^([a-z]{2,3}),\1$")
_CMP_ZERO = re.compile(r"^([a-z]{2,3}),0x0$")

# Переход по нулю и переход по не-нулю. Прочие условные сюда не идут: после
# `test r,r` знаковые условия говорят о том же ZF другими словами лишь
# отчасти, и мешать их в один класс значило бы угадывать.
_ZERO_JUMPS = ("je", "jz")
_NONZERO_JUMPS = ("jne", "jnz")

# Ветвление, у которого нет перехода. GCC заменяет короткий выбор ответа
# условной пересылкой: `test edx,edx; cmove eax,edx` -- это `return p ? p+0x2c
# : 0`, и у MSVC на том же месте стоя́т две настоящие ветви. Мест таких на
# 20 сентября 2026 триста тридцать три, и без них проверка молчит о каждом
# теле, где ответ чужой функции сразу становится ответом нашей.
_CMOV_ZERO = ("cmove", "cmovz")
_CMOV_NONZERO = ("cmovne", "cmovnz")
_SET_ZERO = ("sete", "setz")
_SET_NONZERO = ("setne", "setnz")
# Выше этого числа литерал -- адрес, а не признак.
_FLAG_LIMIT = 0x1000

# Регистры, в которых ответ живёт после возврата, во всех ширинах.
_ANSWER = ("eax", "ax", "al", "ah")

# Чему позволено стоять между вызовом и проверкой его ответа: ничто из этого
# `eax` не трогает, а уборка стека и выгрузка сопроцессора стоя́т там всегда.
_BETWEEN = ("sub", "add", "push", "mov", "lea", "nop", "fld", "fstp", "fst",
            "movss", "movsd", "cmp", "test")

# Что позволено стоять между самой проверкой и переходом по ней: флагов это
# не трогает, а GCC любит заполнять там задержку чужой загрузкой. У
# `FindSpawnPoint` между `test al,al` и `je` стои́т `movzx edx,[esp+0x10]`, и
# без этого списка разбор терял ровно то место, ради которого заведён.
_QUIET = ("mov", "movzx", "movsx", "lea", "push", "pop", "nop", "xchg",
          "fld", "fstp", "fst")

# Сколько инструкций смотреть вперёд, ища проверку ответа и переход по ней, и
# сколько шагов даётся ходу до исхода ветви. Последнее широкое намеренно: у
# оригинала виток отделён от ветви шестью инструкциями, а у нас пятнадцатью --
# GCC переносит туда продолжение цикла целиком, -- и окно в 32 шага оставляло
# без ярлыка 1 609 мест из 5 726.
# Инструкции, которые между чужим ответом и нашим `ret` его не переворачивают.
# `sete`, `not`, `neg` и условная пересылка сюда не входят намеренно.
_CLEAN = ("test", "setne", "setnz", "movzx", "movsx", "mov", "add", "sub",
          "pop", "leave", "nop")
_IN_IMAGE = (0x00401000, 0x0088F2A5)

_TO_TEST = 6
_TO_JUMP = 4
_TO_LABEL = 120

# Сколько инструкций подряд отделяют эпилог от `ret`. Больше этого -- уже
# работа, то есть виток.
_EPILOGUE = 8


def _target_register(ops: str) -> str | None:
    """Регистр-приёмник, если приёмник -- регистр, а не память."""
    first = ops.split(",")[0].strip()
    return first if first.isalpha() else None


def _wide_name(name: str) -> str:
    """`al` и `ah` живут в `eax`: затёртым выбывает всё семейство."""
    if len(name) == 2 and name[1] in ("l", "h"):
        return "e" + name[0] + "x"
    if len(name) == 2 and name[1] == "x":
        return "e" + name
    return name


def _touches_answer(mnem: str, ops: str) -> bool:
    """Портит ли инструкция ответ вызванной функции."""
    if mnem == "cmp" or mnem == "test" or mnem == "push":
        return False
    target = _target_register(ops)
    return target is not None and target in _ANSWER


def _answer_alias(mnem: str, ops: str) -> str | None:
    """`mov edx,eax` -- ответ поехал в другой регистр; вернуть этот регистр."""
    if mnem != "mov":
        return None
    parts = [p.strip() for p in ops.split(",")]
    if len(parts) == 2 and parts[0].isalpha() and parts[1] in _ANSWER:
        return parts[0]
    return None


def _same_register(name: str, held: set[str]) -> bool:
    """`al` и `eax` -- одно значение; сравнивать надо по корню имени."""
    for reg in held:
        if name == reg:
            return True
        wide, narrow = (reg, name) if len(reg) == 3 else (name, reg)
        if len(wide) == 3 and wide[0] == "e" and narrow in (
                wide[1:], wide[1] + "l", wide[1] + "h"):
            return True
    return False


def _zero_test(mnem: str, ops: str, held: set[str]) -> bool:
    """Сравнение с нулём одного из регистров, где лежит ответ."""
    if mnem == "test":
        m = _TEST_SELF.match(ops)
    elif mnem == "cmp":
        m = _CMP_ZERO.match(ops)
    else:
        return False
    return m is not None and _same_register(m.group(1), held)


def _branch_target(ops: str) -> int | None:
    m = _BARE_HEX.match(ops.strip())
    return int(m.group(1), 16) if m is not None else None


def successors(insns, at) -> list[list[int]]:
    """Преемники каждой инструкции: куда управление может уйти дальше."""
    out: list[list[int]] = [[] for _ in insns]
    last = len(insns) - 1
    for index, (_va, mnem, ops) in enumerate(insns):
        if mnem.startswith("ret"):
            continue
        if mnem.startswith("j"):
            target = _branch_target(ops)
            if target is not None and target in at:
                out[index].append(at[target])
            elif mnem == "jmp":
                # Переход по регистру или таблице: куда -- неизвестно, и
                # досыпать сюда соседа по тексту нельзя.
                continue
            if mnem != "jmp" and index < last:
                out[index].append(index + 1)
            continue
        if index < last:
            out[index].append(index + 1)
    return out


def _on_cycle(succ, start: int, seen: dict[int, bool]) -> bool:
    """Лежит ли эта инструкция на цикле, то есть достижима ли сама из себя.

    Этим и отличается виток от общего хвоста, и различие стоило первой же
    ложной находки. `HandleMessage_5350a0` спрашивает `bStrLen` дважды, и на
    нуле второго ответа уходит `jmp 0x535276` -- назад, в кусок, общий с
    первым местом. Прочитанное как обратное ребро, это дало ветви ярлык
    `loop`, тогда как ведёт она к тому же `ret`, что и соседняя, и всё место
    целиком превратилось в перестановку из ничего.
    """
    cached = seen.get(start)
    if cached is not None:
        return cached
    stack = list(succ[start])
    visited: set[int] = set()
    answer = False
    while stack:
        node = stack.pop()
        if node == start:
            answer = True
            break
        if node in visited:
            continue
        visited.add(node)
        stack.extend(succ[node])
    seen[start] = answer
    return answer


def _answer_after(mnem: str, ops: str, answer: int | None) -> int | None:
    """Что лежит в `eax` после этой инструкции, если это ещё видно."""
    if mnem == "xor":
        m = _TEST_SELF.match(ops)
        if m is not None and m.group(1) in _ANSWER:
            return 0
    elif mnem == "mov":
        m = _IMM.match(ops)
        if m is not None and m.group(1) in _ANSWER:
            return int(m.group(2), 16)
    if _touches_answer(mnem, ops):
        return None
    return answer


def _straight_ret(insns, start: int, answer: int | None) -> str | None:
    """Ярлык возврата, если отсюда до `ret` идёт прямая дорога без переходов.

    Нужно это затем, что обратный переход сам по себе витка не означает. GCC
    выносит хвост функции за её `ret` и приводит оттуда `jmp` назад в общий
    эпилог: у `FindSpawnPoint` ветвь чистого места уходит на `0x70457039`, и
    тот тремя загрузками и `jmp 0x70457027` попадает в `add esp; ret 0x4`.
    Прочитанное как виток, это меняет ярлык на противоположный по смыслу и
    гасит ровно ту находку, ради которой проверка заведена. Виток от эпилога
    отличается тем, что до `ret` эпилогу остаётся несколько инструкций
    подряд, а витку -- работа и ещё одно ветвление.
    """
    index = start
    for _ in range(_EPILOGUE):
        if index < 0 or index >= len(insns):
            return None
        _va, mnem, ops = insns[index]
        if mnem.startswith("ret"):
            return f"ret:{answer}" if answer is not None else "ret:?"
        if mnem.startswith("j") or mnem == "call":
            return None
        answer = _answer_after(mnem, ops, answer)
        index += 1
    return None


def _walk(insns, at, succ, seen, start: int):
    """Чем кончается ветвь: возвратом или следующим витком.

    Идёт по основному пути -- вперёд по тексту, следуя безусловным переходам
    и проходя условные насквозь, -- пока не упрётся в исход. Исходов ровно
    два, и оба сильные: `ret` -- ветвь ушла к вызывающему, обратное ребро на
    цикл -- ветвь ушла на следующий виток. Вызов сильным исходом не бывает:
    там, где MSVC ставит `jne` прямо на виток, GCC кладёт продолжение цикла со
    своим вызовом, и ярлык по первому вызову сравнивал бы расположение блоков
    вместо смысла. Слабым признаком он служит, и только до схода ветвей, --
    смотри `_branch_labels`.

    Обход в ширину тут был пробован и отвергнут замером: он доходит до
    ближайшего исхода, а ближайшим у ветви, которая идёт на виток, оказывается
    **выход** из цикла -- условие цикла стои́т на её дороге и ведёт в общий
    эпилог. У `FindSpawnPoint` так терялись все три места сразу: ярлык `loop`
    у оригинала против `ret:?` у нас при полном согласии сторон.

    Ответ -- пара «сильный исход либо None» и путь, которым ветвь шла: путь
    нужен соседней ветви, чтобы узнать, где обе сходятся.
    """
    index = start
    answer: int | None = None
    hops = 0
    path: list[int] = []
    for _ in range(_TO_LABEL):
        if index < 0 or index >= len(insns):
            return None, path
        va, mnem, ops = insns[index]
        path.append(index)

        if mnem.startswith("ret"):
            return (f"ret:{answer}" if answer is not None else "ret:?"), path

        if mnem == "jmp":
            target = _branch_target(ops)
            if target is None or target not in at:
                return None, path
            # Следующий виток -- это ребро **назад**, как и у условного
            # перехода ниже. Переход вперёд внутрь цикла витка не начинает:
            # у `WalkLanesAndPlace_60d820` ветвь входит так в точку схода с
            # соседней (`jmp 0x60d97f`), и ярлык `loop` обрывал её путь до
            # схода -- сойтись двум путям становилось негде, и общий хвост
            # соседней ветви читался как её собственное содержание.
            if target <= va and _on_cycle(succ, at[target], seen):
                return "loop", path
            hops += 1
            if hops > 8:
                return None, path
            index = at[target]
            continue

        if mnem.startswith("j"):
            target = _branch_target(ops)
            # Обратное ребро на цикл -- это следующий виток, и он и есть
            # исход ветви: так выглядит «взять следующего кандидата».
            if (target is not None and target in at and target <= va
                    and _on_cycle(succ, at[target], seen)):
                return "loop", path
            index += 1
            continue

        # Назначение ответа по дороге к `ret`. Собранный в регистре ответ
        # значения не даёт, и это не пропуск: ярлык становится `ret:?`.
        answer = _answer_after(mnem, ops, answer)
        index += 1

    return None, path


def _label(insns, at, succ, seen, start: int) -> str:
    """Сильный исход ветви либо «далее», если разбор до него не дошёл."""
    label, _path = _walk(insns, at, succ, seen, start)
    return label or "далее"


def _into_sibling(insns, at, succ, seen, label, path: list[int],
                  other: list[int], fork: int | None):
    """Ветвь, ушедшая `jmp` назад в середину цикла, прямо в соседнюю ветвь.

    `loop` по переходу назад на цикл -- это «следующий виток», но GCC
    переходом назад пишет и другое: вынесенную за конец цикла ветвь, которая
    возвращается в середину того же витка. У `UpdateRoadBlocks_439ee0`
    ветвь «не ноль» ответа `0x005FBE70` -- это `0xcb6d1d jmp 0xcb6bb0`, а за
    `0xcb6bb0` стои́т работа того же витка: вызов через таблицу и
    `0x005EDA20`, ради которого ветвь и существует, -- и проход вниз в
    `0xcb6bdf`, начало ветви «ноль». Прочитанная как `loop`, ветвь
    обрывалась на первой же инструкции: её содержание уходило соседней
    ветви «общим хвостом», и согласие сторон печаталось перевёрнутой
    полярностью.

    Отличает такой переход от витка сход: ход от цели доходит до пути
    соседней ветви раньше своего исхода и раньше самой развилки (`fork`).
    Новый виток до соседней ветви доходит только сквозь развилку: он
    начинается выше неё, с головы, и снова спрашивает тот же ответ, а ход
    проходит условный переход насквозь -- так у `DispatchDialogEvent_55b0c0`
    настоящий виток (`jmp 0x55b77f`) приходил в соседнюю ветвь через
    `0x0055b887 je` и давал ложную находку. Сошедшаяся ветвь продолжается
    ходом от цели, и её исход -- исход этого хода; точку схода и собственное
    содержание найдёт `_before_merge`.

    Правило взято только для безусловного `jmp`. Проход сквозь условный
    переход назад -- отдельный вопрос устройства `_walk` (ход идёт по
    проходу вниз, а не по переходу), и глобальные правила витка --
    доминаторы, предки обхода в глубину, конец цикла по тексту -- пробованы
    и отвергнуты замером: на циклах, в которые GCC входит переходом на
    условие или посреди тела, они давали до тринадцати ложных находок либо
    теряли сверенные места (`FindByAttribValue_5e3980`: `continue` в
    приращение, стоящее перед головой).
    """
    if label != "loop" or not path:
        return label, path
    _va, mnem, ops = insns[path[-1]]
    if mnem != "jmp":
        return label, path
    target = _branch_target(ops)
    if target is None or target not in at:
        return label, path
    more_label, more = _walk(insns, at, succ, seen, at[target])
    if fork is not None and fork in more:
        return label, path
    # Сход считается только внутри цикла: общий эпилог за выходом из него
    # (`AllocateWithRetry_7d4b20`: повтор `jmp 0x7d4b2e` и ветвь «ноль»
    # сходятся лишь на `ret`) -- это не середина витка, а конец тела.
    sibling = set(other)
    meet = next((index for index in more if index in sibling), None)
    if meet is None or not _on_cycle(succ, meet, seen):
        return label, path
    # Новый виток по дороге к соседней ветви снова проверяет условие цикла:
    # проходит условный переход вон из цикла. У `FindByWord_69b8a0` переход
    # `jmp 0xc23c13` ведёт через `add ebx,0x1; call; cmp; jae 0xc23c70` (выход)
    # в ту же выборку, что и ветвь «ноль», -- это следующий виток, а не сход.
    # Вынесенная ветвь возвращается в свой виток, условия не касаясь.
    for index in more[:more.index(meet)]:
        _va, jmnem, jops = insns[index]
        if not jmnem.startswith("j") or jmnem == "jmp":
            continue
        away = _branch_target(jops)
        if (away is not None and away in at
                and not _on_cycle(succ, at[away], seen)):
            return label, path
    return more_label, path + more


def _before_merge(path: list[int], other: list[int]) -> list[int]:
    """Часть пути, принадлежащая ветви одной: до схода с соседней."""
    stop = set(other)
    out: list[int] = []
    for index in path:
        if index in stop:
            break
        out.append(index)
    return out


# Запись числа в поле объекта. Кадр сюда не входит: `mov DWORD PTR
# [esp],0x14` -- это аргумент, положенный на стек, а не признак ветви, и
# смещения кадра у двух компиляторов не сравнимы вовсе.
_STORE = re.compile(
    r"^[A-Z]+ PTR \[(?!esp|ebp)([a-z]{2,3})(?:\+0x([0-9a-f]+))?\]"
    r",0x([0-9a-f]+)$")


def _first_store(insns, path: list[int]) -> str | None:
    """Первая запись числа в поле объекта: смещение и значение.

    Смещение поля сравнимо между двумя компиляторами так же, как адрес игры:
    база едет в разных регистрах, а `+0x1a4` у обоих одно и то же.
    """
    for index in path:
        _va, mnem, ops = insns[index]
        if mnem != "mov":
            continue
        m = _STORE.match(ops)
        if m is None:
            continue
        offset = int(m.group(2), 16) if m.group(2) else 0
        value = int(m.group(3), 16)
        if value < _FLAG_LIMIT:
            return f"store:{offset:#x}={value}"
    return None


def _first_call(targets: dict[int, int], path: list[int]) -> str | None:
    for index in path:
        target = targets.get(index)
        if target is not None:
            return f"call:{target:#x}"
    return None


def _idle(insn) -> bool:
    """Инструкция, которой ветвь ничего не делает: переход, набивка, эпилог."""
    _va, mnem, ops = insn
    if mnem in ("jmp", "nop", "xchg", "pop", "leave") or mnem.startswith("ret"):
        return True
    return mnem == "add" and ops.startswith("esp,")


def _own_label(insns, targets, own: list[int], tail: bool = False) -> str:
    """Чем ветвь занята до схода с соседней.

    Виды пробуются в одном и том же порядке у обеих сторон, иначе ярлыки не
    сойдутся не по существу, а по тому, что у одной стороны первой стои́т
    запись, а у другой вызов.
    """
    call = _first_call(targets, own)
    if call is not None:
        return call
    store = _first_store(insns, own)
    if store is not None:
        return store
    if all(_idle(insns[index]) for index in own):
        return "пусто"
    # Ветвь своего содержания не показала, зато дошла до `ret` или витка уже
    # за точкой слияния: это общий хвост, и обе стороны обычно говорят о нём
    # одно и то же. Сверкой это не считается -- различать полярность нечем, --
    # но и долгом разбора не является: разбор дошёл, просто смотреть не на что.
    if tail:
        return "хвост"
    return "далее"


def _first_literal(insns, path: list[int]):
    """Первый признак, который ветвь кладёт в регистр: (регистр, значение).

    Числа крупнее флага сюда не берутся: `mov eax,0x536c00` -- это адрес
    строки или объекта, а не ответ развилки, и ярлык по нему сравнивал бы
    расположение данных вместо полярности.
    """
    for index in path:
        _va, mnem, ops = insns[index]
        if mnem == "xor":
            m = _TEST_SELF.match(ops)
            if m is not None:
                return _wide_name(m.group(1)), 0
        elif mnem == "mov":
            m = _IMM.match(ops)
            if m is not None and int(m.group(2), 16) < _FLAG_LIMIT:
                return _wide_name(m.group(1)), int(m.group(2), 16)
    return None


def _value_labels(insns, zown: list[int], nown: list[int]):
    """Ярлыки развилки, которая решает не куда идти, а что положить.

    Так записана половина ветвлений MSVC: `mov bl,1` на одной ветви, `xor
    bl,bl` на другой, слияние инструкцией ниже. Исхода в смысле `ret` или
    витка у такой развилки нет вовсе, и до правила она вся уходила в долг --
    а это ровно та полярность, о которой проверка и спрашивает: какое
    значение достаётся нулю чужого ответа.

    Требуется один и тот же регистр у обеих ветвей: разные регистры значат
    разные величины, и сравнивать их числа нечем.
    """
    left = _first_literal(insns, zown)
    right = _first_literal(insns, nown)
    if left is None or right is None or left[0] != right[0]:
        return None
    # Одно и то же число на обеих ветвях их не различает вовсе: так выглядит
    # адрес строки, загружаемый и там, и там, -- и ярлык по нему сравнивал бы
    # не полярность, а совпадение литералов.
    if left[1] == right[1]:
        return None
    return f"val:{left[1]}", f"val:{right[1]}"


def _branch_labels(insns, at, succ, seen, targets, zero: int, nonzero: int,
                   fork: int | None = None):
    """Ярлыки обеих ветвей развилки, считанные вместе.

    Вместе -- потому, что вторым признаком ветви служит вызов, который
    принадлежит ей одной: первый прямой вызов на её пути **до схода** с
    соседней ветвью. Сам по себе первый вызов признаком не годится -- ниже
    точки слияния он общий обеим, и ярлык сравнивал бы расположение блоков
    вместо смысла, -- а выше неё он содержателен и, в отличие от `далее`,
    сравним между двумя компиляторами: адреса игры у обеих сторон одни и те
    же, а наши вызовы по имени переведены в них же (`replacement_starts`).

    Берётся он только там, где сильного исхода у ветви нет: `ret` и `loop`
    говорят о ветви больше, чем её первый вызов.
    """
    zlabel, zpath = _walk(insns, at, succ, seen, zero)
    nlabel, npath = _walk(insns, at, succ, seen, nonzero)
    zlabel, zpath, nlabel, npath = (
        *_into_sibling(insns, at, succ, seen, zlabel, zpath, npath, fork),
        *_into_sibling(insns, at, succ, seen, nlabel, npath, zpath, fork))
    zown = _before_merge(zpath, npath)
    nown = _before_merge(npath, zpath)

    # Исход, до которого ветвь добралась уже **за** точкой слияния, принадлежит
    # не ей, а общему хвосту: `ret` там стои́т один на обе, и пара
    # `(ret:?, ret:?)` говорит лишь «обе кончаются возвратом». Так у
    # `AIPerpVehicle_SetHeat` разбор объявлял сверенным место, где вся разница
    # -- какое число ветвь кладёт в `bl`, и ровно об этом проверка и спрашивает.
    ztail = zlabel is not None and len(zown) != len(zpath)
    ntail = nlabel is not None and len(nown) != len(npath)
    if ztail:
        zlabel = None
    if ntail:
        nlabel = None
    # Два одинаковых сильных исхода ветви не различают, и слияния при этом
    # может не быть вовсе: GCC дублирует эпилог, так что у `Get_cc320329` обе
    # ветви кончаются своим `ret`, тогда как MSVC сводит их в один. Пара
    # `(ret:?, ret:?)` в обоих случаях говорит лишь «обе возвращают», а пара
    # `(loop, loop)` -- лишь «обе идут на новый виток»; смотреть надо, что
    # ветвь делает до этого.
    if (zlabel is not None and nlabel is not None
            and _alike(zlabel, nlabel)):
        ztail = ntail = True
        zlabel = nlabel = None

    if zlabel is not None and nlabel is not None:
        return zlabel, nlabel
    if zlabel is None and nlabel is None:
        values = _value_labels(insns, zown, nown)
        if values is not None:
            return values
    return (zlabel or _own_label(insns, targets, zown, ztail),
            nlabel or _own_label(insns, targets, nown, ntail))


def replacement_starts(bodies, resolved, ours_by_address) -> dict[int, int]:
    """Начало нашего тела в модуле -> адрес игры, который оно подменяет.

    Без этого сверять почти нечего, и не по мелкой причине. Оригинал зовёт
    соседа прямым `call 0x454810`, а наше тело зовёт ту же подмену **по
    имени**, и в модуле это `call` на адрес внутри нас. Прочитанное как есть,
    оно не совпадает с целью оригинала ни при каком разборе, и место уходит в
    долг с пометкой «вызова у нас нет»: на выборке из 601 тела так терялось
    470 мест из 522, то есть девять десятых всего долга.

    Имя, стоящее за несколькими регистрациями (шаблон, инстанцированный на
    много адресов), сюда не берётся: адреса у него неоднозначны, и подставить
    один значило бы угадывать.
    """
    owners: dict[str, list[int]] = {}
    for address, name in ours_by_address.items():
        owners.setdefault(name, []).append(address)
    out: dict[int, int] = {}
    for name, addresses in owners.items():
        if len(addresses) != 1:
            continue
        for symbol in resolved.get(name, ()):
            body = bodies.get(symbol)
            if body:
                out[body[0][0]] = addresses[0]
    return out


_SHIFT_BASE = 0x40000000
_SHIFT_STEP = 0x00100000
_EXPAND_DEPTH = 3
_EXPAND_BUDGET = 8000


def bodies_by_start(bodies) -> dict[int, list]:
    """Начало тела в модуле -> само тело. Ключ развёртки помощников."""
    out: dict[int, list] = {}
    for _name, insns in bodies.items():
        if insns:
            out.setdefault(insns[0][0], insns)
    return out


def expand_helpers(insns, by_start, skip, depth: int = _EXPAND_DEPTH):
    """Наше тело с развёрнутыми внутрь него помощниками своего файла.

    Без этого сверять нечего у целого класса тел, и причина не в разборе, а в
    том, что наша нарезка на функции другая. MSVC разворачивал одно обращение
    девять раз подряд, а у нас оно написано помощником (`Widget`,
    `MakeCurrent`, `ToggleFilter`), и GCC его не сложил: места вызова цели
    лежат **внутри помощника**, и тело подмены их не содержит вовсе. У
    `UpdateFilterScreen_554df0` так терялось пятьдесят мест из шестидесяти
    четырёх.

    Развёртка не копия текста, а модель исполнения: `ret` помощника
    превращается в переход на инструкцию **за** вызовом, поэтому ветвь,
    которая у нас кончается его `return nullptr`, продолжается у вызывающего
    ровно там же, где продолжается у оригинала, и ярлыки снова сравнимы.
    Адреса копии сдвигаются в свой диапазон, чтобы две копии одного помощника
    не слиплись в одну.

    **Подмены не разворачиваются.** Там, где оригинал делает `call`, вызов
    обязан остаться вызовом: развёрнутая подмена подставила бы вместо одного
    места целое чужое тело и его места впридачу.
    """
    out: list[tuple[int, str, str]] = []
    state = {"nonce": 0, "left": _EXPAND_BUDGET}
    _emit(insns, 0, out, by_start, skip, depth, state, frozenset(), None)
    return out


def _emit(body, shift: int, out, by_start, skip, depth: int, state,
          active: frozenset, ret_to: int | None) -> None:
    low, high = body[0][0], body[-1][0]
    for index, (va, mnem, ops) in enumerate(body):
        nva = va + shift
        after = (body[index + 1][0] + shift) if index + 1 < len(body) else ret_to

        if mnem.startswith("ret"):
            if ret_to is None:
                out.append((nva, mnem, ops))
            else:
                out.append((nva, "jmp", f"0x{ret_to:x}"))
            continue

        if mnem == "call":
            target = _branch_target(ops)
            helper = by_start.get(target) if target is not None else None
            if (helper is not None and target not in skip and depth > 0
                    and target not in active and after is not None
                    and state["left"] > len(helper)):
                state["nonce"] += 1
                state["left"] -= len(helper)
                hshift = (_SHIFT_BASE + state["nonce"] * _SHIFT_STEP
                          - helper[0][0])
                _emit(helper, hshift, out, by_start, skip, depth - 1, state,
                      active | {target}, after)
                continue
            out.append((nva, mnem, ops))
            continue

        if mnem.startswith("j") and shift:
            target = _branch_target(ops)
            if target is not None and low <= target <= high:
                out.append((nva, mnem, f"0x{target + shift:x}"))
                continue

        out.append((nva, mnem, ops))


def wrapper_starts(bodies, aliases) -> dict[int, int]:
    """Начало нашей обёртки в модуле -> адрес чужой функции, которую она зовёт.

    Второй по величине вид пропавшего места, и пропадает он не по нашей вине.
    Оригинал MSVC разворачивает одно и то же обращение девять раз подряд, а у
    нас оно написано хелпером рядом с телом-потребителем (`Hit`, `Counters`),
    и в модуле вызов цели лежит **внутри хелпера**: само тело зовёт хелпер.
    Прочитанное как есть, место уходит в долг с пометкой «вызова цели у нас
    нет», хотя ответ цели проверен ровно там, где его проверяет оригинал.

    Обёрткой считается **только прозрачное** тело: ни одного перехода, ровно
    один вызов, цель его лежит в образе игры, а от вызова до `ret` идут лишь
    инструкции, которые ответа не переворачивают. Ветвление внутри хелпера
    запрещено намеренно: `sete` вместо `setne` перевернул бы полярность
    внутри обёртки, а вызывающий перевернул бы её обратно, и проверка
    объявила бы находкой согласие сторон -- ровно та ложная находка, ради
    запрета которой правило и написано.
    """
    out: dict[int, int] = {}
    for _name, insns in bodies.items():
        if not insns or insns[0][0] in aliases:
            continue
        target = _wrapped_target(insns)
        if target is not None:
            out[insns[0][0]] = target
    return out


def _wrapped_target(insns) -> int | None:
    held: dict[str, int] = {}
    target: int | None = None
    for index, (_va, mnem, ops) in enumerate(insns):
        if mnem == "call":
            if target is not None:
                return None
            direct = _branch_target(ops)
            if direct is None:
                register = ops.strip()
                if not register.isalpha():
                    return None
                direct = held.get(register)
            if direct is None or not _IN_IMAGE[0] <= direct <= _IN_IMAGE[1]:
                return None
            target = direct
            if not _transparent_tail(insns, index + 1):
                return None
            continue
        if mnem.startswith("j") or mnem.startswith("loop"):
            return None
        if mnem == "mov":
            m = _IMM.match(ops)
            if m is not None:
                held[m.group(1)] = int(m.group(2), 16)
                continue
            spoiled = _target_register(ops)
            if spoiled is not None:
                held.pop(spoiled, None)
    return target


def _transparent_tail(insns, start: int) -> bool:
    """Идёт ли от вызова до `ret` дорога, ответа не меняющая."""
    for _va, mnem, ops in insns[start:]:
        if mnem.startswith("ret"):
            return True
        if mnem not in _CLEAN:
            return False
        if mnem == "mov" and _IMM.match(ops) is not None:
            return False
    return False


def call_targets(insns, reaching, aliases=None) -> dict[int, int]:
    """Индекс инструкции `call` -> адрес цели, для прямых и через регистр.

    `call 0x4109c0` у оригинала и `mov eax,0x4109c0; call eax` у нас -- одно и
    то же обращение, записанное двумя компиляторами по-разному. Второе
    читается только по потоку управления, поэтому состояние регистров берётся
    у `calls._reaching`, а не собирается линейным проходом.
    """
    out: dict[int, int] = {}
    known = aliases or {}
    for index, (_va, mnem, ops) in enumerate(insns):
        if mnem != "call":
            continue
        direct = _branch_target(ops)
        if direct is not None:
            out[index] = known.get(direct, direct)
            continue
        register = ops.strip()
        if not register.isalpha():
            continue
        state = reaching[index] if index < len(reaching) else None
        if not state:
            continue
        values = state.get(register)
        if values is not None and len(values) == 1:
            value = next(iter(values))
            out[index] = known.get(value, value)
    return out


def _cmov_labels(insns, at, succ, seen, index: int, mnem: str, ops: str,
                 held: set[str]):
    """Ярлыки ветвей у выбора, записанного условной пересылкой.

    `test edx,edx; cmove eax,edx` -- это две ветви без единого перехода: при
    нулевом ответе `eax` берёт `edx`, то есть тот самый ноль, а иначе остаётся
    посчитанное раньше. У MSVC на том же месте стоя́т настоящие `je` и два
    выхода, и сравнивать их иначе нечем.

    Ярлыки даются только когда пересылка пишет в `eax` и путь за ней ведёт к
    `ret`: тогда ответ вызванной функции и есть ответ нашей, а это ровно тот
    случай, ради которого правило заведено. Всё прочее (пересылка в чужой
    регистр, пересылка посреди цикла) отдаётся в долг неразобранным.
    """
    parts = [p.strip() for p in ops.split(",")]
    if len(parts) != 2 or parts[0] != "eax":
        return None
    tail = _label(insns, at, succ, seen, index + 1)
    if not tail.startswith("ret"):
        return None
    # На ветви, где условие взято, `eax` получает источник. Источник из тех
    # регистров, где лежит ответ, на этой ветви равен нулю -- о том и условие.
    taken = "ret:0" if _same_register(parts[1], held) else "ret:?"
    if mnem in _CMOV_ZERO:
        return taken, "ret:?"
    return "ret:?", taken


def verdicts(insns, targets: dict[int, int]) -> list[tuple[int, str, str]]:
    """Пары «ярлык при нуле, ярлык при не-нуле» для каждого разобранного места.

    Ответ -- список в порядке вызовов: (адрес цели, ярлык нуля, ярлык не-нуля).
    Вызов, чей ответ не проверен на ноль сразу же, в список не попадает вовсе:
    у него нет полярности, о которой можно спрашивать.
    """
    at = {va: i for i, (va, _m, _o) in enumerate(insns)}
    succ = successors(insns, at)
    seen: dict[int, bool] = {}
    out: list[tuple[int, str, str]] = []

    for index, (_va, mnem, _ops) in enumerate(insns):
        if mnem != "call":
            continue
        target = targets.get(index)
        if target is None:
            continue

        # Проверка ответа: ищем её сразу за вызовом, пока ответ цел.
        held = {"eax"}
        probe = index + 1
        found = -1
        while probe < len(insns) and probe - index <= _TO_TEST:
            _pva, pmnem, pops = insns[probe]
            if _zero_test(pmnem, pops, held):
                found = probe
                break
            alias = _answer_alias(pmnem, pops)
            if alias is not None:
                held.add(alias)
            elif pmnem not in _BETWEEN:
                break
            else:
                # Затёртый регистр выбывает, а копия живёт дальше: GCC считает
                # `p + 0x2c` прямо в `eax`, пока ответ лежит в `edx`, и разбор,
                # сдававшийся на первой же записи в `eax`, терял всё место.
                spoiled = _target_register(pops)
                if spoiled is not None:
                    held.discard(spoiled)
                    held.discard(_wide_name(spoiled))
                if not held:
                    break
            probe += 1
        if found < 0:
            continue

        jump = found + 1
        while jump < len(insns) and jump - found <= _TO_JUMP:
            if insns[jump][1] in _QUIET:
                jump += 1
                continue
            break
        if jump >= len(insns) or jump - found > _TO_JUMP:
            continue
        _jva, jmnem, jops = insns[jump]

        # `test al,al; sete al` -- то же ветвление без перехода, только
        # ответом служит само число: GCC пишет так там, где MSVC разводит
        # `mov bl,1` и `xor bl,bl` по двум блокам.
        if jmnem in _SET_ZERO:
            out.append((target, "val:1", "val:0"))
            continue
        if jmnem in _SET_NONZERO:
            out.append((target, "val:0", "val:1"))
            continue

        if jmnem in _CMOV_ZERO or jmnem in _CMOV_NONZERO:
            pair = _cmov_labels(insns, at, succ, seen, jump, jmnem, jops, held)
            if pair is not None:
                out.append((target, pair[0], pair[1]))
            continue

        if jmnem not in _ZERO_JUMPS and jmnem not in _NONZERO_JUMPS:
            continue
        away = _branch_target(jops)
        if away is None or away not in at:
            continue

        taken = at[away]
        fell = jump + 1
        if jmnem in _ZERO_JUMPS:
            zero, nonzero = taken, fell
        else:
            zero, nonzero = fell, taken

        labels = _branch_labels(insns, at, succ, seen, targets, zero, nonzero,
                                jump)
        out.append((target, labels[0], labels[1]))

    return out


# Ярлык, не утверждающий ничего: исход достигнут за точкой схода ветвей либо
# разбор до него не дошёл. Такому подходит любой ярлык другой стороны, но
# сверкой пара становится лишь тогда, когда сошлась другая её половина.
_JOKER = ("хвост", "далее")


def _answer(label: str) -> str | None:
    """Число, которым ветвь отвечает, либо None."""
    for kind in ("ret:", "val:"):
        if label.startswith(kind) and label[len(kind):] != "?":
            return label[len(kind):]
    return None


def _alike(one: str, other: str) -> bool:
    """Совместимы ли два ярлыка.

    `ret:?` подходит любому возврату. `ret:N` и `val:N` -- одно и то же:
    ветвь отвечает числом N, оригинал прямо своим `ret`, мы через регистр и
    общий возврат ниже точки схода ветвей.
    """
    if one == other:
        return True
    if one.startswith("ret:") and other.startswith("ret:"):
        return "ret:?" in (one, other)
    values = (_answer(one), _answer(other))
    return None not in values and values[0] == values[1]


def _compat(one: str, other: str) -> bool:
    """Не противоречат ли два ярлыка; ярлык-джокер не противоречит ничему."""
    return one in _JOKER or other in _JOKER or _alike(one, other)


def _soft(one: str, other: str) -> bool:
    """То же, что `_compat`, но пустая ветвь не противоречит содержанию.

    Ветвь, у которой до точки схода нет ничего, и наша ветвь с вызовом --
    это расхождение НАРЕЗКИ, а не полярности: общий код у MSVC стои́т ниже
    слияния, а GCC его туда же и дублирует. Спрашивать про это должна
    `make calls`, у которой такой долг и заведён; здесь же вопрос один --
    какая ветвь достаётся нулю, -- и на него отвечает вторая половина пары.

    Мягкость эта применяется ТОЛЬКО после проверки на перестановку: пара
    `(пусто, call:A)` против `(call:A, пусто)` -- настоящая находка, и
    съесть её мягким сравнением значило бы обменять находку на счётчик.
    """
    return _compat(one, other) or "пусто" in (one, other)


def _strong(theirs: tuple[str, str], ours: tuple[str, str]) -> bool:
    """Есть ли ветвь, где обе стороны сказали своё и сказали одно."""
    return any(mine not in _JOKER and yours not in _JOKER
               and _alike(mine, yours)
               for mine, yours in zip(theirs, ours))


def compare(theirs: list[tuple[int, str, str]],
            ours: list[tuple[int, str, str]],
            our_calls: set[int] | None = None,
            sink: list[tuple[int, str]] | None = None):
    """Сверить два набора. Ответ: (находки, сверено, общий хвост, долг, причины).

    Находка -- только перестановка ярлыков: оригинал `(A, B)`, мы `(B, A)`,
    `A != B`. Прочее несовпадение -- долг разбора: расположение блоков у двух
    компиляторов разное, и ярлык `далее` против `ret:0` говорит о том, что
    разбор не дошёл, а не о том, что полярность перевёрнута.
    """
    debt: Counter[str] = Counter()

    def owe(reason: str, target: int, count: int = 1) -> None:
        debt[reason] += count
        if sink is not None:
            sink.extend([(target, reason)] * count)

    mine: dict[int, list[tuple[str, str]]] = {}
    for target, zero, nonzero in theirs:
        mine.setdefault(target, []).append((zero, nonzero))
    yours: dict[int, list[tuple[str, str]]] = {}
    for target, zero, nonzero in ours:
        yours.setdefault(target, []).append((zero, nonzero))

    found: list[tuple[int, str, str, str, str]] = []
    checked = 0
    merged = 0
    unparsed = 0
    extra = 0

    for target, theirsite in mine.items():
        oursite = yours.get(target)
        if oursite is None:
            # Две причины разной природы, и мешать их нельзя. Вызова нет
            # вовсе -- расхождение нарезки: GCC сложил цель внутрь нашего
            # тела, и проверять там нечего, ответа как значения не существует.
            # Вызов есть, а места нет -- это место, где оригинал ветвится по
            # чужому ответу, а мы его не читаем; такое разбирается глазами.
            if our_calls is not None and target in our_calls:
                owe("вызов есть, проверки ответа у нас нет", target,
                    len(theirsite))
            else:
                owe("вызова цели у нас нет: GCC сложил её внутрь", target,
                    len(theirsite))
            unparsed += len(theirsite)
            continue

        # Сопоставляются не позиции, а сами пары ярлыков. Порядок вызовов
        # одной цели у двух компиляторов совпадать не обязан, а число их тем
        # более: GCC выносит флаг из цикла и удваивает вызов, а свёрнутый
        # помощник, наоборот, оставляет один там, где MSVC развернул таблицу.
        # Требование «столько же и в том же порядке» держало в долгу 919 мест
        # при полном согласии сторон по существу.
        left = list(oursite)
        # Два прохода: сперва пары, сошедшиеся обеими половинами, и только
        # потом те, где одна половина не утверждает ничего. Иначе джокер
        # съедает наше место, нужное соседнему месту той же цели.
        rest = list(theirsite)
        for exact in (True, False):
            keep: list[tuple[str, str]] = []
            for pair in rest:
                for index, ours_pair in enumerate(left):
                    fit = _alike if exact else _compat
                    if not (fit(pair[0], ours_pair[0])
                            and fit(pair[1], ours_pair[1])):
                        continue
                    left.pop(index)
                    # Сверка -- там, где ветви оригинала вообще различимы
                    # (два одинаковых ярлыка не различают их ничем) и где
                    # хоть одна из них сошлась с нашей по существу.
                    if pair[0] != pair[1] and _strong(pair, ours_pair):
                        checked += 1
                    else:
                        merged += 1
                    break
                else:
                    keep.append(pair)
            rest = keep
        unmatched = rest

        still: list[tuple[str, str]] = []
        for tz, tn in unmatched:
            for index, (oz, on) in enumerate(left):
                # Перестановка доказуема только там, где место у цели одно
                # с обеих сторон. Тело, зовущее цель дважды с противоположной
                # полярностью, законно: `Reputation_Update` спрашивает
                # `FEngIsScriptSet` до списка и после, и ветви у этих двух
                # мест зеркальны по существу. Неточность ярлыка в одном из
                # них тогда «находит» перестановку со вторым -- при полном
                # согласии сторон.
                swapped = (len(theirsite) == 1 and len(oursite) == 1
                           and _compat(tz, on) and _compat(tn, oz)
                           and _strong((tz, tn), (on, oz))
                           and not _alike(tz, tn))
                if swapped and (tz.startswith("val:")
                                or oz.startswith("val:")):
                    # Перестановка чисел -- ещё не перевёрнутая полярность:
                    # величина, названная у нас обратным именем и обратно же
                    # прочитанная ниже, даёт ту же перестановку при полном
                    # согласии сторон. Такое печатается отдельной строкой и
                    # разбирается глазами, а не объявляется находкой.
                    owe(f"перестановка значений: ({tz},{tn}) против "
                        f"({oz},{on})", target)
                    left.pop(index)
                    unparsed += 1
                    break
                if swapped:
                    found.append((target, tz, tn, oz, on))
                    left.pop(index)
                    checked += 1
                    break
            else:
                still.append((tz, tn))

        # Только теперь, когда перестановки разобраны и находки взяты, --
        # пары, где одна ветвь оригинала пуста, а на своём месте обе
        # стороны сказали одно и то же.
        for tz, tn in still:
            for index, (oz, on) in enumerate(left):
                if (_soft(tz, oz) and _soft(tn, on)
                        and _strong((tz, tn), (oz, on))):
                    left.pop(index)
                    checked += 1
                    break
            else:
                if "хвост" in (tz, tn):
                    owe("у оригинала общий хвост, у нас содержание", target)
                elif "далее" in (tz, tn):
                    owe("исход у оригинала не дочитан", target)
                elif left:
                    oz, on = left[0]
                    owe(f"ярлыки не сводятся: ({tz},{tn}) против "
                        f"({oz},{on})", target)
                else:
                    owe("места у нас нет: ответ не проверен или свёрнут",
                        target)
                unparsed += 1

        # Место, которому у оригинала пары нет, знаменателя проверки не
        # составляет: спрашиваем мы про ветви **его** мест. Наших бывает
        # больше по двум законным причинам сразу -- GCC выносит флаг из цикла
        # и удваивает вызов, а наш помощник, развёрнутый в тело, приносит свои
        # проверки туда, где MSVC написал их однажды.
        extra += len(left)

    return found, checked, merged, unparsed, extra, debt


def load_baseline(path: Path) -> set[tuple[int, int]]:
    """Разобранный остаток: пары «адрес нашей подмены, адрес цели вызова»."""
    out: set[tuple[int, int]] = set()
    if not path.exists():
        return out
    for line in path.read_text(encoding="utf-8").splitlines():
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        parts = line.split()
        if len(parts) >= 2:
            try:
                out.add((int(parts[0], 16), int(parts[1], 16)))
            except ValueError:
                continue
    return out

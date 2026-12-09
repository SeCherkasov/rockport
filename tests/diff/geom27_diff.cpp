#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom27.cpp — двух подмен двадцать седьмой полосы:
// обращения аффинного четыре-на-четыре по минорам и смешивания двух поворотов
// с приведением к единичной длине.
//
// Наружу полоса не зовёт. Из образа берётся единица по 0x0089096C.
//
// Что здесь надо проверить нарочно:
//
// **Округление, которого в исходнике не было вовсе.** У обращения одиннадцать
// величин из тринадцати оригинал кладёт в слот кадра и перечитывает оттуда —
// `fstp [esp+0x1c]` на 0x0045E369 и десять таких же, — а две держит на стеке
// во всю ширину: первый минор (0x0045E344, живёт до 0x0045E3A0) и последний
// (`fst [eax+0x28]` на 0x0045E464, который снимает копию в память и оставляет
// широкое значение в st(0) для строки места). У смешивания то же деление:
// четыре разности живут на стеке от 0x005D2BA5 до длины, а четыре суммы и
// восемь взвешенных слагаемых уходят в слоты. Слышно это только на неудобных
// числах, и решётка десятичных долей здесь поэтому обязательна.
//
// **Полярность выбора у смешивания.** Сравнение стои́т маской 0x1 с `jne`
// (0x005D2C74): C0 взведён и у «меньше», и у «несравнимы», так что обе уходят
// в ветку разности, а всё прочее падает насквозь. Это обычное `>=`. Пара, у
// которой одна из длин не-число, проверяется намеренно.
//
// **Приёмник поверх источника.** Обе подмены вычитывают всё, что читают, до
// первой записи: у обращения последнее чтение источника стои́т на 0x0045E341, а
// первая запись — на 0x0045E362; у смешивания последнее чтение на 0x005D2C2A,
// первая запись на 0x005D2C87. Поэтому приёмник законно кладётся и поверх
// источника, и со сдвигом внутрь него — и сдвиг здесь ловит то, чего полное
// совпадение не ловит.
//
// **Вырожденный определитель.** Матрица с двумя одинаковыми строками даёт
// нуль, и деление на него у оригинала есть: ответ уходит в бесконечность и в
// не-число целыми строками. Такие матрицы в наборе стоя́т.

namespace nfs::math {

void InvertAffine(void* result, const void* source);
void BlendTurns(const void* first, const void* second, void* result,
                float amount);

}  // namespace nfs::math

namespace {

using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::Twin;

Twin<0x80> g_source;
Twin<0x80> g_result;
Twin<0x40> g_first;
Twin<0x40> g_second;

const float kPlain[] = {0.1f,  0.35f, 0.7f,  1.0f,  1.5f, 2.0f,
                        2.5f,  3.7f,  -0.3f, -1.0f, 0.0f, 0.75f,
                        -2.5f, 0.9f,  4.0f,  0.25f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

// Двенадцать ячеек, которые обращение читает: три строки поворота и место.
// Четвёртый столбец и четвёртая строка источника не читаются вовсе.
const unsigned kReadCells[] = {0x00, 0x04, 0x08, 0x10, 0x14, 0x18,
                               0x20, 0x24, 0x28, 0x30, 0x34, 0x38};
const unsigned kReadCellCount = sizeof(kReadCells) / sizeof(kReadCells[0]);

void SeedMatrix(unsigned base) {
    g_source.Fill(0xcd);
    for (unsigned cell = 0; cell < kReadCellCount; ++cell) {
        g_source.Seed(kReadCells[cell],
                      kPlain[(base + cell * 5) % kPlainCount]);
    }
    g_source.Seed(0x0c, 0.0f);
    g_source.Seed(0x1c, 0.0f);
    g_source.Seed(0x2c, 0.0f);
    g_source.Seed(0x3c, 1.0f);
}

// Матрица, у которой вторая строка повторяет первую: определитель нуль.
void SeedSingular(unsigned base) {
    SeedMatrix(base);
    for (unsigned cell = 0; cell < 3; ++cell) {
        g_source.Seed(0x10 + cell * 4, kPlain[(base + cell * 5) % kPlainCount]);
    }
}

// ---------------------------------------------------------- 0x0045E300

int RunInvert(unsigned& label, int& bad, const char* what) {
    using Fn = void(void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045e300u);
    char name[80];

    // Приёмник врозь.
    snprintf(name, sizeof name, "%s.apart[%u]", what, label);
    g_result.Fill(0x3c);
    nfs::math::InvertAffine(g_result.Ours(), g_source.Ours());
    original(g_result.Theirs(), g_source.Theirs());
    bad += g_result.Compare(name);
    bad += g_source.Compare(name);
    ++label;
    return bad;
}

int InvertAffineCase() {
    using Fn = void(void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045e300u);

    int bad = 0;
    unsigned label = 0;
    char name[80];

    for (unsigned base = 0; base < kPlainCount; ++base) {
        SeedMatrix(base);
        RunInvert(label, bad, "InvertAffine");

        SeedSingular(base);
        RunInvert(label, bad, "InvertAffine.singular");
    }

    // Приёмник поверх источника и со сдвигом внутрь него: обе подмены
    // вычитывают источник целиком до первой записи, и это единственная
    // проверка, которая на том настаивает.
    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned shift = 0; shift < 4; ++shift) {
            SeedMatrix(base);
            const unsigned offset = shift * 4;
            nfs::math::InvertAffine(
                static_cast<char*>(g_source.Ours()) + offset, g_source.Ours());
            original(static_cast<char*>(g_source.Theirs()) + offset,
                     g_source.Theirs());
            snprintf(name, sizeof name, "InvertAffine.over[%u.%u]", base,
                     shift);
            bad += g_source.Compare(name);
        }
    }

    // Особые значения по одной ячейке на прогон.
    for (unsigned cell = 0; cell < kReadCellCount; ++cell) {
        for (unsigned value = 0; value < kValueCount; ++value) {
            SeedMatrix(value % kPlainCount);
            g_source.Seed(kReadCells[cell], kValues[value]);
            g_result.Fill(0x3c);
            nfs::math::InvertAffine(g_result.Ours(), g_source.Ours());
            original(g_result.Theirs(), g_source.Theirs());
            snprintf(name, sizeof name, "InvertAffine.special[%u.%u]", cell,
                     value);
            bad += g_result.Compare(name);
            bad += g_source.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x005D2B90

void SeedTurns(unsigned base, unsigned spread) {
    g_first.Fill(0xcd);
    g_second.Fill(0xcd);
    for (unsigned part = 0; part < 4; ++part) {
        g_first.Seed(part * 4, kPlain[(base + part * 3) % kPlainCount]);
        g_second.Seed(part * 4,
                      kPlain[(base + spread + part * 7) % kPlainCount]);
    }
}

int BlendTurnsCase() {
    using Fn = void(const void*, const void*, void*, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x005d2b90u);

    int bad = 0;
    char name[80];

    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned spread = 0; spread < 4; ++spread) {
            for (unsigned weight = 0; weight < kPlainCount; ++weight) {
                SeedTurns(base, spread);
                g_result.Fill(0x3c);
                nfs::math::BlendTurns(g_first.Ours(), g_second.Ours(),
                                      g_result.Ours(), kPlain[weight]);
                original(g_first.Theirs(), g_second.Theirs(), g_result.Theirs(),
                         kPlain[weight]);
                snprintf(name, sizeof name, "BlendTurns[%u.%u.%u]", base,
                         spread, weight);
                bad += g_result.Compare(name);
                bad += g_first.Compare(name);
                bad += g_second.Compare(name);
            }
        }
    }

    // Поворот против собственного отрицания: ровно тот случай, ради которого
    // выбирается ветвь, и обе длины там сходятся к своим краям.
    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned weight = 0; weight < kPlainCount; ++weight) {
            g_first.Fill(0xcd);
            g_second.Fill(0xcd);
            for (unsigned part = 0; part < 4; ++part) {
                const float value = kPlain[(base + part * 3) % kPlainCount];
                g_first.Seed(part * 4, value);
                g_second.Seed(part * 4, -value);
            }
            g_result.Fill(0x3c);
            nfs::math::BlendTurns(g_first.Ours(), g_second.Ours(),
                                  g_result.Ours(), kPlain[weight]);
            original(g_first.Theirs(), g_second.Theirs(), g_result.Theirs(),
                     kPlain[weight]);
            snprintf(name, sizeof name, "BlendTurns.opposite[%u.%u]", base,
                     weight);
            bad += g_result.Compare(name);
        }
    }

    // Приёмник поверх каждого из источников и со сдвигом внутрь первого.
    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned shift = 0; shift < 4; ++shift) {
            SeedTurns(base, 1);
            const unsigned offset = shift * 4;
            nfs::math::BlendTurns(
                g_first.Ours(), g_second.Ours(),
                static_cast<char*>(g_first.Ours()) + offset, kPlain[base]);
            original(g_first.Theirs(), g_second.Theirs(),
                     static_cast<char*>(g_first.Theirs()) + offset,
                     kPlain[base]);
            snprintf(name, sizeof name, "BlendTurns.overFirst[%u.%u]", base,
                     shift);
            bad += g_first.Compare(name);
            bad += g_second.Compare(name);

            SeedTurns(base, 2);
            nfs::math::BlendTurns(
                g_first.Ours(), g_second.Ours(),
                static_cast<char*>(g_second.Ours()) + offset, kPlain[base]);
            original(g_first.Theirs(), g_second.Theirs(),
                     static_cast<char*>(g_second.Theirs()) + offset,
                     kPlain[base]);
            snprintf(name, sizeof name, "BlendTurns.overSecond[%u.%u]", base,
                     shift);
            bad += g_first.Compare(name);
            bad += g_second.Compare(name);
        }
    }

    // Особые значения: по одной составляющей каждого поворота и в весе.
    for (unsigned slot = 0; slot < 9; ++slot) {
        for (unsigned value = 0; value < kValueCount; ++value) {
            SeedTurns(value % kPlainCount, 1);
            float weight = kPlain[value % kPlainCount];
            if (slot < 4) {
                g_first.Seed(slot * 4, kValues[value]);
            } else if (slot < 8) {
                g_second.Seed((slot - 4) * 4, kValues[value]);
            } else {
                weight = kValues[value];
            }
            g_result.Fill(0x3c);
            nfs::math::BlendTurns(g_first.Ours(), g_second.Ours(),
                                  g_result.Ours(), weight);
            original(g_first.Theirs(), g_second.Theirs(), g_result.Theirs(),
                     weight);
            snprintf(name, sizeof name, "BlendTurns.special[%u.%u]", slot,
                     value);
            bad += g_result.Compare(name);
            bad += g_first.Compare(name);
            bad += g_second.Compare(name);
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0045e300, "InvertAffine", InvertAffineCase);
NFS_DIFF_CASE(0x005d2b90, "BlendTurns", BlendTurnsCase);

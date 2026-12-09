#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom25.cpp — двух подмен двадцать пятой полосы:
// переноса выровненной коробки через кадр и взвешенного ската по шестнадцати
// слотам.
//
// Наружу полоса не зовёт. Из образа берутся семнадцать вещественных констант
// ската — 0x008B2AEC и шестнадцать множителей за ней.
//
// Что здесь надо проверить нарочно:
//
// **Асимметрия округления у переноса.** Из каждой пары произведений большее
// уходит в слот кадра (`fstp DWORD PTR [esp+0x20]` на 0x006BE84E, 0x006BE878 и
// 0x006BE8A0) и оттуда читается всеми тремя своими потребителями — сравнением
// и обеими суммами, — а меньшее живёт на стеке сопроцессора во всю ширину до
// самого конца. Шесть накопителей тоже широкие: они загружаются в прологе
// (0x006BE807 … 0x006BE830) и снимаются только шестью `fstp` хвоста. Услышать
// разницу можно единственно на неудобных числах, поэтому решётка десятичных
// долей здесь обязательна, а степеней двойки одних мало.
//
// **Полярность выбора.** `fcom [esp+0x20]` на 0x006BE852 с маской 0x5 и `jp`:
// маска берёт C0 и C2, и «больше», «равно» и «несравнимы» уходят по одной
// чётности вместе, а насквозь падает только упорядоченное «меньше». Это
// обычное `<`, и пара, у которой одно из произведений не-число, проверяется
// намеренно: у неё оригинал идёт в ветку «иначе».
//
// **Приёмник поверх приёмника.** Оригинал держит верхний угол смещением от
// нижнего (`sub esi,ebx` на 0x006BE83C) и читает оба внутри цикла, а пишет
// все шесть значений только в хвосте, начиная с 0x006BE8CF. Поэтому два угла
// законно кладутся в одно место и со сдвигом друг в друга; вырожденный случай
// «нижний и верхний — один и тот же угол» стои́т в наборе.
//
// **Скат целиком широкий.** У ската ни одного промежуточного `fst` нет: шаг
// живёт на стеке от 0x008227B1 до 0x008228D5, и каждый слот сужается ровно
// один раз — при записи в свой итог. Проверяется это тем же способом, что и
// перенос: неудобными числами, на которых лишнее округление слышно.
//
// **Итоги поверх весов.** Скат читает вес, читает итог и пишет итог, слот за
// слотом; поэтому веса и итоги законно совпадают, и совпадающая пара в наборе
// есть.

namespace nfs::math {

void TransformBoundsInPlace(const void* frame, void* lowest, void* highest);
void AddWeightedRamp(float first, float last, const void* weights,
                     void* totals);

}  // namespace nfs::math

namespace {

using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::ResetCoprocessor;
using ::nfs::diff::Twin;

Twin<0x40> g_frame;
Twin<0x20> g_lowest;
Twin<0x20> g_highest;
Twin<0x40> g_pair;

Twin<0x40> g_weights;
Twin<0x40> g_totals;
Twin<0x80> g_shared;

const float kPlain[] = {0.1f,  0.35f, 0.7f,  1.0f,  1.5f, 2.0f,
                        2.5f,  3.7f,  -0.3f, -1.0f, 0.0f, 0.75f,
                        -2.5f, 0.9f,  4.0f,  0.25f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

// Двенадцать ячеек кадра, которые перенос читает: три строки по три и место.
// Четвёртый столбец каждой строки не читается вовсе.
const unsigned kFrameCells[] = {0x00, 0x04, 0x08, 0x10, 0x14, 0x18,
                                0x20, 0x24, 0x28, 0x30, 0x34, 0x38};
const unsigned kFrameCellCount = sizeof(kFrameCells) / sizeof(kFrameCells[0]);

// ---------------------------------------------------------- 0x006BE800

void SeedFrame(unsigned base) {
    g_frame.Fill(0xcd);
    for (unsigned cell = 0; cell < kFrameCellCount; ++cell) {
        g_frame.Seed(kFrameCells[cell], kPlain[(base + cell * 5) % kPlainCount]);
    }
    g_frame.Seed(0x0c, 0.0f);
    g_frame.Seed(0x1c, 0.0f);
    g_frame.Seed(0x2c, 0.0f);
    g_frame.Seed(0x3c, 1.0f);
}

// Пролёт коробки. `spread` разводит углы: при нуле они совпадают, при прочих
// нижний оказывается то ниже верхнего, то выше, и обе ветки выбора идут в
// дело.
void SeedCorners(unsigned base, unsigned spread) {
    g_lowest.Fill(0xcd);
    g_highest.Fill(0xcd);
    for (unsigned part = 0; part < 3; ++part) {
        g_lowest.Seed(part * 4, kPlain[(base + part * 3) % kPlainCount]);
        g_highest.Seed(part * 4,
                       kPlain[(base + spread + part * 7) % kPlainCount]);
    }
}

int TransformBoundsCase() {
    using Fn = void(const void*, void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x006be800u);

    int bad = 0;
    char name[80];

    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned spread = 0; spread < kPlainCount; ++spread) {
            SeedFrame(base);
            SeedCorners(base, spread);
            ResetCoprocessor();
            nfs::math::TransformBoundsInPlace(g_frame.Ours(), g_lowest.Ours(),
                                              g_highest.Ours());
            ResetCoprocessor();
            original(g_frame.Theirs(), g_lowest.Theirs(), g_highest.Theirs());
            snprintf(name, sizeof name, "TransformBounds[%u.%u]", base, spread);
            bad += g_lowest.Compare(name);
            bad += g_highest.Compare(name);
            bad += g_frame.Compare(name);
        }
    }

    // Два угла в одном блоке: врозь, друг на друге и со сдвигом на слово и на
    // два. Верхний угол оригинал адресует смещением от нижнего, а пишет всё в
    // хвосте, так что наложение законно на любом сдвиге.
    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned shift = 0; shift < 4; ++shift) {
            SeedFrame(base);
            g_pair.Fill(0xcd);
            for (unsigned part = 0; part < 6; ++part) {
                g_pair.Seed(part * 4, kPlain[(base + part * 3) % kPlainCount]);
            }
            const unsigned offset = shift * 4;
            nfs::math::TransformBoundsInPlace(
                g_frame.Ours(), g_pair.Ours(),
                static_cast<char*>(g_pair.Ours()) + offset);
            original(g_frame.Theirs(), g_pair.Theirs(),
                     static_cast<char*>(g_pair.Theirs()) + offset);
            snprintf(name, sizeof name, "TransformBounds.over[%u.%u]", base,
                     shift);
            bad += g_pair.Compare(name);
            bad += g_frame.Compare(name);
        }
    }

    // Особые значения по одной ячейке кадра на прогон.
    for (unsigned cell = 0; cell < kFrameCellCount; ++cell) {
        for (unsigned value = 0; value < kValueCount; ++value) {
            SeedFrame(value % kPlainCount);
            SeedCorners(value % kPlainCount, cell % kPlainCount);
            g_frame.Seed(kFrameCells[cell], kValues[value]);
            ResetCoprocessor();
            nfs::math::TransformBoundsInPlace(g_frame.Ours(), g_lowest.Ours(),
                                              g_highest.Ours());
            ResetCoprocessor();
            original(g_frame.Theirs(), g_lowest.Theirs(), g_highest.Theirs());
            snprintf(name, sizeof name, "TransformBounds.frame[%u.%u]", cell,
                     value);
            bad += g_lowest.Compare(name);
            bad += g_highest.Compare(name);
            bad += g_frame.Compare(name);
        }
    }

    // То же по одной ячейке углов: не-число в конце пролёта уводит сравнение
    // в «несравнимы», а это ветка «иначе».
    for (unsigned part = 0; part < 6; ++part) {
        for (unsigned value = 0; value < kValueCount; ++value) {
            SeedFrame(value % kPlainCount);
            SeedCorners(value % kPlainCount, part % kPlainCount);
            if (part < 3) {
                g_lowest.Seed(part * 4, kValues[value]);
            } else {
                g_highest.Seed((part - 3) * 4, kValues[value]);
            }
            ResetCoprocessor();
            nfs::math::TransformBoundsInPlace(g_frame.Ours(), g_lowest.Ours(),
                                              g_highest.Ours());
            ResetCoprocessor();
            original(g_frame.Theirs(), g_lowest.Theirs(), g_highest.Theirs());
            snprintf(name, sizeof name, "TransformBounds.corner[%u.%u]", part,
                     value);
            bad += g_lowest.Compare(name);
            bad += g_highest.Compare(name);
            bad += g_frame.Compare(name);
        }
    }
    return bad;
}

// ---------------------------------------------------------- 0x0082279F

void SeedRamp(unsigned base) {
    g_weights.Fill(0xcd);
    g_totals.Fill(0xcd);
    for (unsigned slot = 0; slot < 16; ++slot) {
        g_weights.Seed(slot * 4, kPlain[(base + slot * 3) % kPlainCount]);
        g_totals.Seed(slot * 4, kPlain[(base + slot * 7 + 5) % kPlainCount]);
    }
}

int AddWeightedRampCase() {
    using Fn = void(float, float, const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0082279fu);

    int bad = 0;
    char name[80];

    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned span = 0; span < kPlainCount; ++span) {
            SeedRamp(base);
            const float first = kPlain[base];
            const float last = kPlain[span];
            ResetCoprocessor();
            nfs::math::AddWeightedRamp(first, last, g_weights.Ours(),
                                       g_totals.Ours());
            ResetCoprocessor();
            original(first, last, g_weights.Theirs(), g_totals.Theirs());
            snprintf(name, sizeof name, "AddWeightedRamp[%u.%u]", base, span);
            bad += g_totals.Compare(name);
            bad += g_weights.Compare(name);
        }
    }

    // Веса и итоги в одном блоке: совпадающие, и со сдвигом на слот и на два.
    // Оригинал читает вес, читает итог и пишет итог — слот за слотом, — так
    // что порядок чтений и записей у сдвинутой пары существен.
    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned shift = 0; shift < 3; ++shift) {
            g_shared.Fill(0xcd);
            for (unsigned slot = 0; slot < 32; ++slot) {
                g_shared.Seed(slot * 4, kPlain[(base + slot * 3) % kPlainCount]);
            }
            const unsigned offset = shift * 4;
            const float first = kPlain[base];
            const float last = kPlain[(base + 7) % kPlainCount];
            nfs::math::AddWeightedRamp(
                first, last, g_shared.Ours(),
                static_cast<char*>(g_shared.Ours()) + offset);
            original(first, last, g_shared.Theirs(),
                     static_cast<char*>(g_shared.Theirs()) + offset);
            snprintf(name, sizeof name, "AddWeightedRamp.over[%u.%u]", base,
                     shift);
            bad += g_shared.Compare(name);
        }
    }

    // Особые значения по обоим концам ската.
    for (unsigned end = 0; end < 2; ++end) {
        for (unsigned value = 0; value < kValueCount; ++value) {
            SeedRamp(value % kPlainCount);
            const float other = kPlain[value % kPlainCount];
            const float first = end == 0 ? kValues[value] : other;
            const float last = end == 0 ? other : kValues[value];
            ResetCoprocessor();
            nfs::math::AddWeightedRamp(first, last, g_weights.Ours(),
                                       g_totals.Ours());
            ResetCoprocessor();
            original(first, last, g_weights.Theirs(), g_totals.Theirs());
            snprintf(name, sizeof name, "AddWeightedRamp.end[%u.%u]", end,
                     value);
            bad += g_totals.Compare(name);
            bad += g_weights.Compare(name);
        }
    }

    // И по одной ячейке веса и итога на прогон.
    for (unsigned slot = 0; slot < 16; ++slot) {
        for (unsigned value = 0; value < kValueCount; ++value) {
            for (unsigned side = 0; side < 2; ++side) {
                SeedRamp(value % kPlainCount);
                if (side == 0) {
                    g_weights.Seed(slot * 4, kValues[value]);
                } else {
                    g_totals.Seed(slot * 4, kValues[value]);
                }
                const float first = kPlain[value % kPlainCount];
                const float last = kPlain[(value + slot) % kPlainCount];
                ResetCoprocessor();
                nfs::math::AddWeightedRamp(first, last, g_weights.Ours(),
                                           g_totals.Ours());
                ResetCoprocessor();
                original(first, last, g_weights.Theirs(), g_totals.Theirs());
                snprintf(name, sizeof name, "AddWeightedRamp.slot[%u.%u.%u]",
                         slot, value, side);
                bad += g_totals.Compare(name);
                bad += g_weights.Compare(name);
            }
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x006be800, "TransformBoundsInPlace", TransformBoundsCase);
NFS_DIFF_CASE(0x0082279f, "AddWeightedRamp", AddWeightedRampCase);

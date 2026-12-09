#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разборы для src/game/math/legacy/geom22.cpp — трёх подмен двадцать второй полосы:
// определителя четыре на четыре, сборки кватерниона из трёх строк и поворота
// вектора кватернионом через три векторных произведения.
//
// Наружу полоса не зовёт вовсе. Из образа берутся ноль по 0x00890968,
// единица по 0x0089096C и половина по 0x008933D4.
//
// Что здесь надо проверить нарочно:
//
// **Ширина ответа у определителя.** Двадцать четыре слагаемых по четыре
// множителя, и ни одно промежуточное значение оригинал в память не кладёт:
// единственный `fst` во всём теле — это `fstp st(1)`, снятие со стека.
// Ответ поэтому уходит в st(0) во всю ширину, и сравнивать его надо десятью
// байтами, а не четырьмя. Порядок сложения при этом — часть ответа: сложение
// вещественных не ассоциативно, и переставленное слагаемое видно младшим
// битом только на неудобных числах.
//
// **Выбор ветви у сборки кватерниона.** След сравнивается маской 0x41 с
// `jne` (0x0045EFB7) — обычное «больше нуля», не-число уходит во вторую
// ветвь. Два выбора наибольшей диагонали (0x0045F00D и 0x0045F022) устроены
// так же. Проверка корня на ноль стои́т особняком: маска 0x44 с `jnp`
// (0x0045F076), то есть делим всегда, кроме точного нуля, и не-число тоже
// делится. Набор входов гоняет все три диагонали по очереди в наибольшие и
// подсовывает строки, у которых корень выходит ровно нулём.
//
// **Обход по остаткам от деления на три.** Оригинал считает индексы двумя
// `idiv` (0x0045F035 и 0x0045F042), и порядок ячеек у каждого из трёх
// возможных начал свой. Ловится это только тем, что все три начала пройдены.
//
// **Слово против прохода по сопроцессору.** Первая составляющая ответа
// кладётся через `fld`/`fstp` (0x0045F0CA), три остальные — словом
// (0x0045F0C7, 0x0045F0D3, 0x0045F0D6). Сигнальное не-число до них не
// доходит — любая арифметика гасит его в тихое, — но набор его подаёт.
//
// **Округление у поворота.** Из семнадцати величин оригинал держит на стеке
// пять и двенадцать кладёт в слоты кадра; слышно это только на решётке
// десятичных долей.

namespace nfs::math {

long double fDeterminant(const void* rows);
void QuaternionFromRows(void* result, const void* rows);
void RotateByQuaternion(const void* turn, const void* vector, void* result);

}  // namespace nfs::math

namespace {

using ::nfs::diff::CompareWords;
using ::nfs::diff::kValueCount;
using ::nfs::diff::kValues;
using ::nfs::diff::Twin;

Twin<0x80> g_rows;
Twin<0x100> g_block;

const float kPlain[] = {0.1f,  -0.3f, 0.35f, 0.7f,  0.75f, -2.5f,
                        1.0f,  -1.0f, 0.5f,  3.0f,  -7.5f, 0.0f,
                        0.9f,  1e-8f, 0.45f, 0.55f, 2.25f, 0.25f};
const unsigned kPlainCount = sizeof(kPlain) / sizeof(kPlain[0]);

int CompareWide(const char* what, unsigned index, long double ours,
                long double theirs) {
    char label[80];
    snprintf(label, sizeof label, "%s[%u]", what, index);
    return CompareWords(label, &ours, &theirs, 10);
}

// ------------------------------------------------------------- 0x0045E4D0

int DeterminantFourCase() {
    using Fn = long double(const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045e4d0u);

    int bad = 0;
    unsigned label = 0;

    for (unsigned base = 0; base < kPlainCount; ++base) {
        for (unsigned step = 1; step < 6; ++step) {
            g_rows.Fill(0xcd);
            for (unsigned cell = 0; cell < 16; ++cell) {
                g_rows.Seed(cell * 4,
                            kPlain[(base + cell * step) % kPlainCount]);
            }
            bad += CompareWide("fDeterminant", label++,
                               nfs::math::fDeterminant(g_rows.Ours()),
                               original(g_rows.Theirs()));
            bad += g_rows.Compare("fDeterminant");
        }
    }

    // Единичная матрица и две вырожденные: определитель у них точен, и любое
    // расхождение здесь — это уже не округление.
    for (unsigned shape = 0; shape < 3; ++shape) {
        g_rows.Fill(0x00);
        for (unsigned cell = 0; cell < 16; ++cell) { g_rows.Seed(cell * 4, 0.0f); }
        if (shape != 2) {
            for (unsigned turn = 0; turn < 4; ++turn) {
                g_rows.Seed(turn * 0x14, shape == 0 ? 1.0f : 2.0f);
            }
        }
        if (shape == 1) { g_rows.Seed(0x14, 0.0f); }
        bad += CompareWide("fDeterminant.exact", label++,
                           nfs::math::fDeterminant(g_rows.Ours()),
                           original(g_rows.Theirs()));
    }

    for (unsigned cell = 0; cell < 16; ++cell) {
        for (unsigned base = 0; base < kValueCount; ++base) {
            g_rows.Fill(0xcd);
            for (unsigned other = 0; other < 16; ++other) {
                g_rows.Seed(other * 4, kPlain[(base + other) % kPlainCount]);
            }
            g_rows.Seed(cell * 4, kValues[base]);
            bad += CompareWide("fDeterminant.special", label++,
                               nfs::math::fDeterminant(g_rows.Ours()),
                               original(g_rows.Theirs()));
        }
    }
    return bad;
}

// ------------------------------------------------------------- 0x0045EFA0

int QuaternionFromRowsCase() {
    using Fn = void(void*, const void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045efa0u);

    // Ячейки строк: три строки по три, шаг между строками шестнадцать.
    const unsigned kCells[] = {0x00, 0x04, 0x08, 0x10, 0x14,
                               0x18, 0x20, 0x24, 0x28};
    const unsigned kCellCount = sizeof(kCells) / sizeof(kCells[0]);

    // Диагонали, разложенные так, чтобы наибольшей по очереди была каждая, и
    // так, чтобы след уходил и выше нуля, и ниже.
    const float kDiagonals[][3] = {
        {1.0f, 0.0f, 0.0f},   {0.0f, 1.0f, 0.0f},   {0.0f, 0.0f, 1.0f},
        {-1.0f, -0.5f, -0.25f}, {-0.25f, -1.0f, -0.5f}, {-0.5f, -0.25f, -1.0f},
        {-1.0f, -1.0f, -1.0f}, {0.3f, 0.3f, 0.3f},   {-0.5f, 0.2f, 0.2f},
        // След ровно ноль и корень ровно ноль: первая ветвь не берётся, а
        // делить нельзя.
        {0.0f, 0.0f, 0.0f},   {1.0f, -0.5f, -0.5f}, {-1.0f, 0.0f, 0.0f},
    };
    const unsigned kDiagonalCount =
        sizeof(kDiagonals) / sizeof(kDiagonals[0]);

    // Приёмник врозь, поверх строк и со сдвигом внутрь них.
    const unsigned kPlaces[] = {0x40, 0x00, 0x04};

    int bad = 0;
    char name[80];

    for (unsigned place = 0; place < 3; ++place) {
        for (unsigned diagonal = 0; diagonal < kDiagonalCount; ++diagonal) {
            for (unsigned base = 0; base < kPlainCount; ++base) {
                g_block.Fill(0xcd);
                for (unsigned cell = 0; cell < kCellCount; ++cell) {
                    g_block.Seed(kCells[cell],
                                 kPlain[(base + cell * 3) % kPlainCount]);
                }
                for (unsigned turn = 0; turn < 3; ++turn) {
                    g_block.Seed(turn * 0x14, kDiagonals[diagonal][turn]);
                }

                char* const ours = static_cast<char*>(g_block.Ours());
                char* const theirs = static_cast<char*>(g_block.Theirs());
                nfs::math::QuaternionFromRows(ours + kPlaces[place], ours);
                original(theirs + kPlaces[place], theirs);
                snprintf(name, sizeof name, "QuaternionFromRows[%u.%u.%u]",
                         place, diagonal, base);
                bad += g_block.Compare(name);
            }
        }
    }

    for (unsigned cell = 0; cell < kCellCount; ++cell) {
        for (unsigned base = 0; base < kValueCount; ++base) {
            g_block.Fill(0xcd);
            for (unsigned other = 0; other < kCellCount; ++other) {
                g_block.Seed(kCells[other],
                             kPlain[(base + other) % kPlainCount]);
            }
            g_block.Seed(kCells[cell], kValues[base]);

            char* const ours = static_cast<char*>(g_block.Ours());
            char* const theirs = static_cast<char*>(g_block.Theirs());
            nfs::math::QuaternionFromRows(ours + 0x40, ours);
            original(theirs + 0x40, theirs);
            snprintf(name, sizeof name, "QuaternionFromRows.special[%u.%u]",
                     cell, base);
            bad += g_block.Compare(name);
        }
    }
    return bad;
}

// ------------------------------------------------------------- 0x005CAEA0

int RotateByQuaternionCase() {
    using Fn = void(const void*, const void*, void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005caea0u);

    // Поворот по 0x00, вектор по 0x10, приёмник врозь, поверх вектора и со
    // сдвигом внутрь него: все чтения оригинала стоя́т выше первой записи, и
    // наложение обязано быть безразличным.
    const unsigned kPlaces[] = {0x40, 0x10, 0x14};

    int bad = 0;
    char name[80];

    for (unsigned place = 0; place < 3; ++place) {
        for (unsigned base = 0; base < kPlainCount; ++base) {
            g_block.Fill(0xcd);
            for (unsigned part = 0; part < 4; ++part) {
                g_block.Seed(part * 4, kPlain[(base + part * 3) % kPlainCount]);
                g_block.Seed(0x10 + part * 4,
                             kPlain[(base + part * 5 + 1) % kPlainCount]);
            }

            char* const ours = static_cast<char*>(g_block.Ours());
            char* const theirs = static_cast<char*>(g_block.Theirs());
            nfs::math::RotateByQuaternion(ours, ours + 0x10,
                                          ours + kPlaces[place]);
            original(theirs, theirs + 0x10, theirs + kPlaces[place]);
            snprintf(name, sizeof name, "RotateByQuaternion[%u.%u]", place,
                     base);
            bad += g_block.Compare(name);
        }
    }

    for (unsigned where = 0; where < 8; ++where) {
        for (unsigned base = 0; base < kValueCount; ++base) {
            g_block.Fill(0xcd);
            for (unsigned part = 0; part < 4; ++part) {
                g_block.Seed(part * 4, kPlain[(base + part) % kPlainCount]);
                g_block.Seed(0x10 + part * 4,
                             kPlain[(base + part + 5) % kPlainCount]);
            }
            g_block.Seed(where < 4 ? where * 4 : 0x10 + (where - 4) * 4,
                         kValues[base]);

            char* const ours = static_cast<char*>(g_block.Ours());
            char* const theirs = static_cast<char*>(g_block.Theirs());
            nfs::math::RotateByQuaternion(ours, ours + 0x10, ours + 0x40);
            original(theirs, theirs + 0x10, theirs + 0x40);
            snprintf(name, sizeof name, "RotateByQuaternion.special[%u.%u]",
                     where, base);
            bad += g_block.Compare(name);
        }
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0045e4d0, "fDeterminant", DeterminantFourCase);
NFS_DIFF_CASE(0x0045efa0, "QuaternionFromRows", QuaternionFromRowsCase);
NFS_DIFF_CASE(0x005caea0, "RotateByQuaternion", RotateByQuaternionCase);

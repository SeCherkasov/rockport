#include <stdio.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x006ED740 — отрезок против повёрнутой коробки.
//
// Тело зовёт четыре чужие функции — корень, поворот с переносом, приведение к
// единичной длине и рассечение отрезка плоскостью, — и все четыре лежат в
// образе; таблица шести единичных нормалей тоже (0x008B04D0). Игрового
// состояния оно не трогает, так что стенду хватает шести буферов.
//
// Проверять здесь надо не столько арифметику, сколько порядок обхода: побеждает
// ПЕРВАЯ грань, прошедшая все проверки, и порядок у граней жёсткий — +X, −X,
// +Y, −Y, +Z, −Z. Отрезок, входящий в угол, попадает сразу в две грани, и
// какая из них назовётся ответом, решает только этот порядок. Поэтому в наборе
// есть начала ровно по диагоналям коробки.
//
// Второе — длина отрезка. Она строится из двух корней, и только первый из них
// проходит через слот; второй остаётся на стеке сопроцессора во всю ширину, и
// сумма тоже. Дальний конец делится на это в рассечении плоскостью, так что
// младший бит отсюда доходит до ответа.
//
// Третье — знак. Грань, чья нормаль смотрит по ходу, пропускается по строгому
// `> 0`, а проекция берётся по модулю через строгое `< 0`; не-число ни того,
// ни другого не проходит и потому сохраняет знак. Особые значения идут по
// одному на прогон в каждую ячейку входа.

namespace nfs::math {
bool SegmentAgainstOrientedBox_6ed740(const float* start, const float* direction,
                                      const float* centre, const void* matrix,
                                      const float* extents, float* hit);
}  // namespace nfs::math

namespace {

using nfs::diff::CompareBool;
using nfs::diff::kValueCount;
using nfs::diff::kValues;
using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using Fn = bool(const float*, const float*, const float*, const void*,
                const float*, float*);

// 0x00 начало, 0x10 ход, 0x20 центр, 0x40 матрица (четыре строки),
// 0x90 полуразмеры, 0xa0 приёмник.
Twin<0x100> g_arena;

float* Ours(unsigned offset) {
    return reinterpret_cast<float*>(static_cast<char*>(g_arena.Ours()) +
                                    offset);
}

float* Theirs(unsigned offset) {
    return reinterpret_cast<float*>(static_cast<char*>(g_arena.Theirs()) +
                                    offset);
}

void SeedTriple(unsigned offset, const float* value) {
    for (unsigned i = 0; i < 3; ++i) {
        g_arena.Seed(offset + i * 4, value[i]);
    }
}

void SeedMatrix(const float* value) {
    for (unsigned i = 0; i < 16; ++i) {
        g_arena.Seed(0x40 + i * 4, value[i]);
    }
}

int Run(const char* what, unsigned label) {
    char name[96];
    snprintf(name, sizeof name, "%s[%u]", what, label);

    ResetCoprocessor();
    const bool ours = nfs::math::SegmentAgainstOrientedBox_6ed740(
        Ours(0x00), Ours(0x10), Ours(0x20), Ours(0x40), Ours(0x90),
        Ours(0xa0));
    ResetCoprocessor();
    const bool theirs = nfs::OriginalAt<Fn>(0x006ed740u)(
        Theirs(0x00), Theirs(0x10), Theirs(0x20), Theirs(0x40), Theirs(0x90),
        Theirs(0xa0));

    int bad = g_arena.Compare(name);
    bad += CompareBool(what, label, ours, theirs);
    return bad;
}

// Четыре строки по четыре: три оси и перенос.
const float kMatrices[][16] = {
    // Единичная.
    {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f,
     0.0f, 0.0f, 0.0f, 1.0f},
    // Четверть оборота вокруг второй оси.
    {0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
     0.0f, 0.0f, 0.0f, 1.0f},
    // Восьмая оборота вокруг третьей, с переносом.
    {0x1.6a09e6p-1f, 0x1.6a09e6p-1f, 0.0f, 0.0f, -0x1.6a09e6p-1f,
     0x1.6a09e6p-1f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.5f, -0.25f, 0.1f,
     1.0f},
    // Неортогональная и неединичная: приведение к длине здесь работает.
    {0.3f, 0.7f, 0.1f, 0.0f, -0.1f, 0.35f, 0.7f, 0.0f, 0.7f, 0.1f, -0.3f, 0.0f,
     -2.0f, 3.0f, 0.5f, 1.0f},
};
const unsigned kMatrixCount = sizeof(kMatrices) / sizeof(kMatrices[0]);

// Начала. Диагональные стоя́т нарочно: с них отрезок входит сразу в две грани,
// и ответ выбирается порядком обхода, а не геометрией.
const float kStarts[][3] = {
    {-10.0f, 0.0f, 0.0f},   {10.0f, 0.0f, 0.0f},
    {0.0f, -10.0f, 0.0f},   {0.0f, 0.0f, 10.0f},
    {-10.0f, -10.0f, 0.0f}, {-10.0f, -10.0f, -10.0f},
    {10.0f, 10.0f, 10.0f},  {0.0f, 0.0f, 0.0f},
    {0.35f, -0.1f, 0.3f},   {-1e6f, 0.1f, 0.3f},
};
const unsigned kStartCount = sizeof(kStarts) / sizeof(kStarts[0]);

// Ходы: единичные оси, диагонали, нулевой и ненормированный.
const float kDirections[][3] = {
    {1.0f, 0.0f, 0.0f},
    {-1.0f, 0.0f, 0.0f},
    {0.0f, 1.0f, 0.0f},
    {0.0f, 0.0f, -1.0f},
    {0x1.6a09e6p-1f, 0x1.6a09e6p-1f, 0.0f},
    {0x1.279a74p-1f, 0x1.279a74p-1f, 0x1.279a74p-1f},
    {0.0f, 0.0f, 0.0f},
    {0.1f, 0.3f, 0.7f},
};
const unsigned kDirectionCount = sizeof(kDirections) / sizeof(kDirections[0]);

const float kCentres[][3] = {
    {0.0f, 0.0f, 0.0f},
    {0.5f, -0.25f, 0.1f},
};

const float kExtents[][3] = {
    {1.0f, 1.0f, 1.0f},
    {2.0f, 0.5f, 0.35f},
    {0x1p-20f, 0x1p-20f, 0x1p-20f},
};

void Prepare(unsigned matrix, unsigned start, unsigned direction,
             unsigned centre, unsigned extent) {
    g_arena.Fill(0x6b);
    SeedTriple(0x00, kStarts[start]);
    SeedTriple(0x10, kDirections[direction]);
    SeedTriple(0x20, kCentres[centre]);
    SeedMatrix(kMatrices[matrix]);
    SeedTriple(0x90, kExtents[extent]);
}

int SegmentAgainstOrientedBoxCase() {
    int bad = 0;
    unsigned label = 0;

    for (unsigned m = 0; m < kMatrixCount; ++m) {
        for (unsigned s = 0; s < kStartCount; ++s) {
            for (unsigned d = 0; d < kDirectionCount; ++d) {
                for (unsigned c = 0; c < 2; ++c) {
                    Prepare(m, s, d, c, (s + d) % 3);
                    bad += Run("коробка", label++);
                }
            }
        }
    }

    // Все три полуразмера на диагональных началах: угол коробки решается
    // порядком обхода граней, и он же меняется вместе с размером.
    for (unsigned e = 0; e < 3; ++e) {
        for (unsigned s = 4; s < 7; ++s) {
            for (unsigned d = 4; d < 6; ++d) {
                Prepare(0, s, d, 0, e);
                bad += Run("угол", label++);
            }
        }
    }

    // Особые значения по одному на прогон: начало, ход, центр, полуразмеры и
    // три строки матрицы.
    static const unsigned kCells[] = {0x00, 0x04, 0x08, 0x10, 0x14, 0x18,
                                      0x20, 0x24, 0x28, 0x90, 0x94, 0x98,
                                      0x40, 0x44, 0x50, 0x60, 0x70};
    const unsigned kCellCount = sizeof(kCells) / sizeof(kCells[0]);
    for (unsigned c = 0; c < kCellCount; ++c) {
        for (unsigned v = 0; v < kValueCount; ++v) {
            Prepare(2, 4, 4, 1, 1);
            g_arena.Seed(kCells[c], kValues[v]);
            bad += Run("особое", label++);
        }
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x006ed740, "SegmentAgainstOrientedBox",
              SegmentAgainstOrientedBoxCase);

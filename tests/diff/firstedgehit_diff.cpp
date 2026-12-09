#include <stdio.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x00723030 — первое ребро, которое встречает луч.
//
// Наружу тело зовёт две функции, обе в образе: приведение пары к единичной
// длине и сравнение двух пар с допуском. Больше ничего ему не нужно.
//
// Три вещи здесь стоят набора.
//
// Ветвь совпавших направлений выбирается точным равенством скалярного
// произведения единице — не близостью, а именно равенством, — и попасть в неё
// можно только лучом, в точности сонаправленным ребру. Поэтому в наборе есть
// лучи, построенные по самим рёбрам многоугольника, и в обе стороны: у
// противоположного произведение равно минус единице и в ветвь не идёт.
//
// Отсев почти-параллельных идёт двумя порогами сразу, и порог этот не
// симметричен: снизу одна константа, сверху другая. Лучи, дающие знаменатель
// в узкой полосе вокруг нуля, подобраны отдельно.
//
// И главное: ответом остаётся ПЕРВОЕ найденное пересечение, а не ближайшее.
// Луч, протыкающий многоугольник насквозь, встречает два ребра, и какое из них
// попадёт в ответ, решает только порядок обхода. Такие лучи в наборе есть, и
// многоугольники к ним заданы обоими обходами — по часовой и против.

namespace nfs::math {
bool NFS_THISCALL FirstEdgeHit_723030(void* self, float* answer,
                                      const float* origin,
                                      const float* direction);
}  // namespace nfs::math

namespace {

using nfs::diff::CompareBool;
using nfs::diff::kValueCount;
using nfs::diff::kValues;
using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using Fn = bool NFS_THISCALL(void*, float*, const float*, const float*);

// 0x000 объект, 0x200 ответ, 0x210 начало, 0x220 ход.
Twin<0x300> g_arena;

float* Ours(unsigned offset) {
    return reinterpret_cast<float*>(static_cast<char*>(g_arena.Ours()) +
                                    offset);
}

float* Theirs(unsigned offset) {
    return reinterpret_cast<float*>(static_cast<char*>(g_arena.Theirs()) +
                                    offset);
}

int Run(const char* what, unsigned label) {
    char name[96];
    snprintf(name, sizeof name, "%s[%u]", what, label);

    ResetCoprocessor();
    const bool ours = nfs::math::FirstEdgeHit_723030(
        g_arena.Ours(), Ours(0x200), Ours(0x210), Ours(0x220));
    ResetCoprocessor();
    const bool theirs = nfs::OriginalAt<Fn>(0x00723030u)(
        g_arena.Theirs(), Theirs(0x200), Theirs(0x210), Theirs(0x220));

    int bad = g_arena.Compare(name);
    bad += CompareBool(what, label, ours, theirs);
    return bad;
}

// Многоугольники: пары координат, оба обхода у первых двух.
const float kShapes[][16] = {
    {0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f},
    {0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 2.0f, 0.0f, 0.0f, 2.0f},
    {0.1f, 0.3f, 0.7f, 0.35f, 0.35f, 0.7f, 0.1f, 0.7f},
    {-100.0f, -0.5f, 100.0f, -0.5f, 100.0f, 0.5f, -100.0f, 0.5f},
    // Вырожденный: две вершины совпали, ребро нулевой длины.
    {0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f},
};
const unsigned kShapeCount = sizeof(kShapes) / sizeof(kShapes[0]);
const int kShapeCorners[] = {4, 4, 3, 4, 4, 4};

void Prepare(unsigned shape, int count) {
    g_arena.Fill(0x3a);
    g_arena.SeedShort(0x40, static_cast<short>(count));
    for (unsigned i = 0; i < 16; ++i) {
        g_arena.Seed(0x44 + i * 4, kShapes[shape][i]);
    }
}

void SeedRay(float x, float y, float dx, float dy) {
    g_arena.Seed(0x210, x);
    g_arena.Seed(0x214, y);
    g_arena.Seed(0x220, dx);
    g_arena.Seed(0x224, dy);
}

// Лучи: поперёк, вдоль рёбер в обе стороны, по диагонали, почти параллельные,
// нулевой и ненормированный.
const float kRays[][4] = {
    {0.5f, 0.5f, 1.0f, 0.0f},     {0.5f, 0.5f, -1.0f, 0.0f},
    {0.5f, 0.5f, 0.0f, 1.0f},     {-1.0f, 0.5f, 1.0f, 0.0f},
    {-1.0f, 0.0f, 1.0f, 0.0f},    {-1.0f, -1.0f, 1.0f, 1.0f},
    {0.5f, 0.5f, 1.0f, 1.0f},     {-1.0f, 0.5f, 1.0f, 0x1p-20f},
    {-1.0f, 0.5f, 1.0f, -0x1p-20f}, {0.5f, 0.5f, 0.0f, 0.0f},
    {0.5f, 0.5f, 3.0f, 4.0f},     {0.1f, 0.3f, 0.7f, 0.35f},
    {2.0f, 2.0f, -1.0f, -1.0f},   {0.0f, 0.0f, 1.0f, 0.0f},
    {1e6f, 0.5f, -1.0f, 0.0f},
};
const unsigned kRayCount = sizeof(kRays) / sizeof(kRays[0]);

int FirstEdgeHitCase() {
    int bad = 0;
    unsigned label = 0;

    for (unsigned s = 0; s < kShapeCount; ++s) {
        for (unsigned r = 0; r < kRayCount; ++r) {
            Prepare(s, kShapeCorners[s]);
            SeedRay(kRays[r][0], kRays[r][1], kRays[r][2], kRays[r][3]);
            bad += Run("луч", label++);
        }
    }

    // Число вершин: ноль, отрицательное, единица и больше, чем посажено.
    static const int kCounts[] = {0, -1, 1, 2, 3, 4, 6, 8};
    for (unsigned c = 0; c < 8; ++c) {
        for (unsigned r = 0; r < kRayCount; ++r) {
            Prepare(0, kCounts[c]);
            SeedRay(kRays[r][0], kRays[r][1], kRays[r][2], kRays[r][3]);
            bad += Run("число вершин", label++);
        }
    }

    // Луч, начинающийся ровно в вершине и идущий ровно вдоль ребра: только так
    // скалярное произведение выходит в точности единицей.
    for (unsigned s = 0; s < kShapeCount; ++s) {
        const int corners = kShapeCorners[s];
        for (int i = 0; i < corners; ++i) {
            const int next = (i + 1) % corners;
            const float vx = kShapes[s][2 * i];
            const float vy = kShapes[s][2 * i + 1];
            const float sx = vx - kShapes[s][2 * next];
            const float sy = vy - kShapes[s][2 * next + 1];
            Prepare(s, corners);
            SeedRay(vx, vy, sx, sy);
            bad += Run("вдоль ребра", label++);
            Prepare(s, corners);
            SeedRay(vx, vy, -sx, -sy);
            bad += Run("против ребра", label++);
            // То же начало, но сдвинутое с вершины: сравнение с допуском тогда
            // отвечает иначе.
            Prepare(s, corners);
            SeedRay(vx + 0.25f, vy - 0.25f, sx, sy);
            bad += Run("вдоль ребра со сдвигом", label++);
        }
    }

    // Особые значения по одному на прогон: начало, ход и первая вершина.
    static const unsigned kCells[] = {0x210, 0x214, 0x220, 0x224, 0x44, 0x48};
    for (unsigned c = 0; c < 6; ++c) {
        for (unsigned v = 0; v < kValueCount; ++v) {
            Prepare(0, 4);
            SeedRay(-1.0f, 0.5f, 1.0f, 0.0f);
            g_arena.Seed(kCells[c], kValues[v]);
            bad += Run("особое", label++);
        }
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00723030, "FirstEdgeHit", FirstEdgeHitCase);

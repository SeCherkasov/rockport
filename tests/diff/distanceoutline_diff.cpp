#include <stdio.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x007248A0 — расстояние до ближайшего ребра многоугольника.
//
// Наружу тело зовёт три функции, и все три лежат в образе: проверка попадания
// в коробку, проверка попадания в сам многоугольник и приведение пары к
// единичной длине. Больше ему ничего не нужно, так что стенду хватает объекта
// и точки.
//
// Проверяются четыре вещи.
//
// Два выхода нулём: точка вне коробки и точка вне многоугольника. Ноль здесь
// значит «не здесь», а не «на ребре», и потому набор идёт и по точкам ровно на
// границе коробки, и по точкам ровно в вершинах.
//
// Обход рёбер: дальний конец берётся по остатку от числа вершин, а само число
// перечитывается в конце каждого витка. Число вершин — знаковый байт, поэтому
// в наборе есть и ноль, и отрицательные: при них цикл не начинается вовсе, и
// ответом остаётся расстояние до первой вершины.
//
// Длина ребра берётся ДО приведения к единичной длине, и на вырожденном ребре
// (две совпавшие вершины) приведение отдаёт нули — тогда и проекция, и
// поперечина обращаются в ноль, а сравнение с длиной идёт против нуля же.
// Такие вершины в наборе есть.
//
// И три ветви выбора расстояния — до ближнего конца, до дальнего и поперёк, —
// у которых границы стоя́т на нуле и на длине ребра ровно.

namespace nfs::math {
float NFS_THISCALL DistanceToOutline_7248a0(void* self, const float* point);
}  // namespace nfs::math

namespace {

using nfs::diff::CompareOne;
using nfs::diff::kValueCount;
using nfs::diff::kValues;
using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using Fn = float NFS_THISCALL(void*, const float*);

// 0x000 объект, 0x100 точка.
Twin<0x200> g_arena;

int Run(const char* what, unsigned label) {
    char name[96];
    snprintf(name, sizeof name, "%s[%u]", what, label);

    ResetCoprocessor();
    const float ours = nfs::math::DistanceToOutline_7248a0(
        g_arena.Ours(),
        reinterpret_cast<const float*>(static_cast<char*>(g_arena.Ours()) +
                                       0x100));
    ResetCoprocessor();
    const float theirs = nfs::OriginalAt<Fn>(0x007248a0u)(
        g_arena.Theirs(),
        reinterpret_cast<const float*>(static_cast<char*>(g_arena.Theirs()) +
                                       0x100));

    int bad = g_arena.Compare(name);
    bad += CompareOne(what, label, ours, theirs);
    return bad;
}

// Многоугольники: пары координат по вершинам.
const float kShapes[][16] = {
    // Единичный квадрат.
    {0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f},
    // Треугольник.
    {0.0f, 0.0f, 2.0f, 0.0f, 0.0f, 2.0f},
    // Квадрат с повторённой вершиной: ребро нулевой длины.
    {0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f},
    // Неудобные десятичные.
    {0.1f, 0.3f, 0.7f, 0.35f, 0.35f, 0.7f, 0.1f, 0.7f},
    // Вытянутый и крупный.
    {-100.0f, -0.5f, 100.0f, -0.5f, 100.0f, 0.5f, -100.0f, 0.5f},
    // Совсем мелкий: длины ребра под разрешением приведения.
    {0.0f, 0.0f, 0x1p-20f, 0.0f, 0x1p-20f, 0x1p-20f, 0.0f, 0x1p-20f},
};
const unsigned kShapeCount = sizeof(kShapes) / sizeof(kShapes[0]);
const int kShapeCorners[] = {4, 3, 5, 4, 4, 4};

void Prepare(unsigned shape, int corners, float lowX, float lowY, float highX,
             float highY) {
    g_arena.Fill(0x4e);
    g_arena.SeedByte(0x0a, static_cast<unsigned char>(corners));
    g_arena.Seed(0x0c, lowX);
    g_arena.Seed(0x10, lowY);
    g_arena.Seed(0x14, highX);
    g_arena.Seed(0x18, highY);
    for (unsigned i = 0; i < 16; ++i) {
        g_arena.Seed(0x24 + i * 4, kShapes[shape][i]);
    }
}

void SeedPoint(float x, float y, float z) {
    g_arena.Seed(0x100, x);
    g_arena.Seed(0x104, y);
    g_arena.Seed(0x108, z);
}

// Точки: внутри, на рёбрах, в вершинах, за коробкой и рядом с её границей.
const float kPoints[][2] = {
    {0.5f, 0.5f},   {0.0f, 0.0f},   {1.0f, 0.0f},   {1.0f, 1.0f},
    {0.5f, 0.0f},   {0.0f, 0.5f},   {0.25f, 0.75f}, {-0.5f, 0.5f},
    {1.5f, 0.5f},   {0.5f, -0.5f},  {0.5f, 1.5f},   {0.1f, 0.3f},
    {0.35f, 0.7f},  {2.0f, 2.0f},   {0x1p-40f, 0x1p-40f},
};
const unsigned kPointCount = sizeof(kPoints) / sizeof(kPoints[0]);

int DistanceToOutlineCase() {
    int bad = 0;
    unsigned label = 0;

    // Все многоугольники против всех точек, с коробкой пошире самого шире.
    for (unsigned s = 0; s < kShapeCount; ++s) {
        for (unsigned p = 0; p < kPointCount; ++p) {
            Prepare(s, kShapeCorners[s], -200.0f, -200.0f, 200.0f, 200.0f);
            SeedPoint(kPoints[p][0], kPoints[p][1], 0.0f);
            bad += Run("многоугольник", label++);
        }
    }

    // Число вершин: ноль, единица, больше, чем есть, и отрицательное.
    // Верхнего края у знакового байта тут нет нарочно: при 127 обход уходит
    // за последнюю посаженную вершину, то есть за арену, и стороны читают
    // соседние блоки — расхождение показалось бы там, где его нет. Больше
    // вершин, чем посажено, проверяет восьмёрка при шести парах.
    static const int kCorners[] = {0, 1, 2, 4, 6, 8, -1, -128};
    for (unsigned c = 0; c < 8; ++c) {
        for (unsigned p = 0; p < kPointCount; ++p) {
            Prepare(0, kCorners[c], -200.0f, -200.0f, 200.0f, 200.0f);
            SeedPoint(kPoints[p][0], kPoints[p][1], 0.0f);
            bad += Run("число вершин", label++);
        }
    }

    // Коробка ровно по многоугольнику: точка на её границе решается тем, как
    // 0x0045F9F0 берёт края.
    static const float kBoxes[][4] = {
        {0.0f, 0.0f, 1.0f, 1.0f},   {0.25f, 0.25f, 0.75f, 0.75f},
        {1.0f, 1.0f, 0.0f, 0.0f},   {-1.0f, -1.0f, 2.0f, 2.0f},
        {0.5f, 0.5f, 0.5f, 0.5f},
    };
    for (unsigned b = 0; b < 5; ++b) {
        for (unsigned p = 0; p < kPointCount; ++p) {
            Prepare(0, 4, kBoxes[b][0], kBoxes[b][1], kBoxes[b][2],
                    kBoxes[b][3]);
            SeedPoint(kPoints[p][0], kPoints[p][1], 0.0f);
            bad += Run("коробка", label++);
        }
    }

    // Особые значения по одному на прогон: обе координаты точки, обе пары
    // коробки и первая вершина.
    static const unsigned kCells[] = {0x0c, 0x10, 0x14, 0x18, 0x24, 0x28};
    for (unsigned c = 0; c < 6; ++c) {
        for (unsigned v = 0; v < kValueCount; ++v) {
            Prepare(0, 4, -200.0f, -200.0f, 200.0f, 200.0f);
            SeedPoint(0.25f, 0.75f, 0.0f);
            g_arena.Seed(kCells[c], kValues[v]);
            bad += Run("особое в объекте", label++);
        }
    }
    for (unsigned v = 0; v < kValueCount; ++v) {
        Prepare(0, 4, -200.0f, -200.0f, 200.0f, 200.0f);
        SeedPoint(kValues[v], 0.75f, 0.0f);
        bad += Run("особое в точке", label++);
        Prepare(0, 4, -200.0f, -200.0f, 200.0f, 200.0f);
        SeedPoint(0.25f, kValues[v], 0.0f);
        bad += Run("особое поперёк", label++);
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x007248a0, "DistanceToOutline", DistanceToOutlineCase);

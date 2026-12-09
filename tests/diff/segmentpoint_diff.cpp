#include <stdio.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор двух функций отрезка: ближайшая точка на нём (0x0076DF10) и проверка
// «точка рядом с отрезком» (0x00770960).
//
// Обе зовут чужой код, и весь он лежит в образе: приведение к единичной длине,
// корень, вычитание троек и проекция на отрезок.
//
// У первой ответ — это то, что оставил `fdiv` на 0x0076E0BC, и снимать его
// надо во всю ширину регистра: сузив обе стороны до четырёх байт, стенд
// округлит нашу сам и погасит ровно то расхождение, ради которого спрашивает.
//
// Проверяются три её границы. Зажим включён и выключен; при включённом ход
// садится и на сам конец отрезка, и за него, и в ноль. Направление подобрано
// так, чтобы квадрат длины падал под 1e-6 — тогда первое приведение зануляет
// тройку, и второе, которое выглядит лишним, зануление сохраняет.
//
// У второй три сравнения, и каждое читается по своей паре «маска и условие»:
// два обычных и одно, записанное отрицанием строгого. Не-число поэтому идёт
// в каждую из трёх ячеек по одному на прогон.

namespace nfs::math {
long double NFS_STDCALL WRoadNetwork_GetLinePointIntersect(const float* from,
                                                     const float* to,
                                                     const float* point,
                                                     float* out,
                                                     unsigned char clamp);
bool PointNearSegment_770960(const float* a, const float* b,
                             const float* point);
}  // namespace nfs::math

namespace {

using nfs::diff::CompareBool;
using nfs::diff::CompareWords;
using nfs::diff::kValueCount;
using nfs::diff::kValues;
using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using ClosestFn = long double NFS_STDCALL(const float*, const float*,
                                          const float*, float*, unsigned char);
using NearFn = bool(const float*, const float*, const float*);

// 0x00 первый конец, 0x10 второй, 0x20 точка, 0x30 приёмник.
Twin<0x80> g_arena;

int CompareWide(const char* what, unsigned index, long double ours,
                long double theirs) {
    char label[80];
    snprintf(label, sizeof label, "%s[%u]", what, index);
    return CompareWords(label, &ours, &theirs, 10);
}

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

// Концы и точки. Первая половина — обычная геометрия, вторая ставит отрезок
// в вырождение: нулевой длины, короче 1e-3 (квадрат под 1e-6, на котором
// приведение зануляет), и с огромным разбросом.
const float kTriples[][3] = {
    {0.0f, 0.0f, 0.0f},
    {1.0f, 0.0f, 0.0f},
    {0.0f, 1.0f, 0.0f},
    {0.0f, 0.0f, 1.0f},
    {1.0f, 2.0f, 3.0f},
    {-1.0f, -2.0f, -3.0f},
    {0.1f, 0.3f, 0.7f},
    {0.35f, -0.1f, 0.3f},
    {100.0f, -50.0f, 25.0f},
    {0x1p-11f, 0x1p-11f, 0x1p-11f},
    {0x1p-40f, 0.0f, 0x1p-40f},
    {1e20f, 1e20f, -1e20f},
    {0x1p-80f, -0x1.8p-80f, 0x1p-80f},
};
const unsigned kTripleCount = sizeof(kTriples) / sizeof(kTriples[0]);

void Prepare(unsigned from, unsigned to, unsigned point) {
    g_arena.Fill(0x3c);
    SeedTriple(0x00, kTriples[from]);
    SeedTriple(0x10, kTriples[to]);
    SeedTriple(0x20, kTriples[point]);
}

int RunClosest(const char* what, unsigned label, unsigned char clamp,
               unsigned outOffset) {
    char name[96];
    snprintf(name, sizeof name, "%s[%u]", what, label);

    ResetCoprocessor();
    const long double ours = nfs::math::WRoadNetwork_GetLinePointIntersect(
        Ours(0x00), Ours(0x10), Ours(0x20), Ours(outOffset), clamp);
    ResetCoprocessor();
    const long double theirs = nfs::OriginalAt<ClosestFn>(0x0076df10u)(
        Theirs(0x00), Theirs(0x10), Theirs(0x20), Theirs(outOffset), clamp);

    int bad = g_arena.Compare(name);
    bad += CompareWide(what, label, ours, theirs);
    return bad;
}

int ClosestPointOnSegmentCase() {
    int bad = 0;
    unsigned label = 0;

    // Все тройки против всех, зажим в обе стороны.
    for (unsigned from = 0; from < kTripleCount; ++from) {
        for (unsigned to = 0; to < kTripleCount; ++to) {
            for (unsigned p = 0; p < kTripleCount; p += 3) {
                for (unsigned c = 0; c < 2; ++c) {
                    Prepare(from, to, p);
                    bad += RunClosest("ближайшая", label++,
                                      static_cast<unsigned char>(c), 0x30);
                }
            }
        }
    }

    // Ход ровно на конце отрезка и ровно в нуле: обе границы зажима берутся
    // нестрого, и точка на конце обязана уйти в ту же ветвь, что и за концом.
    static const float kOnTheLine[][3] = {
        {0.0f, 0.0f, 0.0f},   {1.0f, 2.0f, 3.0f},
        {2.0f, 4.0f, 6.0f},   {-1.0f, -2.0f, -3.0f},
        {0.5f, 1.0f, 1.5f},
    };
    for (unsigned i = 0; i < 5; ++i) {
        for (unsigned c = 0; c < 2; ++c) {
            g_arena.Fill(0x3c);
            SeedTriple(0x00, kTriples[0]);
            SeedTriple(0x10, kTriples[4]);
            SeedTriple(0x20, kOnTheLine[i]);
            bad += RunClosest("на прямой", label++,
                              static_cast<unsigned char>(c), 0x30);
        }
    }

    // Особые значения по одному на прогон, во все девять ячеек входа.
    for (unsigned cell = 0; cell < 9; ++cell) {
        for (unsigned v = 0; v < kValueCount; ++v) {
            Prepare(4, 6, 7);
            g_arena.Seed(cell < 3 ? cell * 4
                                  : (cell < 6 ? 0x10 + (cell - 3) * 4
                                              : 0x20 + (cell - 6) * 4),
                         kValues[v]);
            bad += RunClosest("особое", label++, 1, 0x30);
        }
    }

    // Приёмник поверх любого из входов.
    static const unsigned kPlaces[] = {0x00, 0x10, 0x20, 0x30};
    for (unsigned p = 0; p < 4; ++p) {
        for (unsigned from = 0; from < kTripleCount; ++from) {
            Prepare(from, (from + 4) % kTripleCount, 6);
            bad += RunClosest("приёмник поверх", label++, 1, kPlaces[p]);
        }
    }

    // Признак зажима — байт, и оригинал сверяет его с нулём целиком.
    static const unsigned char kFlags[] = {0, 1, 2, 0x80, 0xff};
    for (unsigned f = 0; f < 5; ++f) {
        Prepare(4, 8, 7);
        bad += RunClosest("признак", label++, kFlags[f], 0x30);
    }

    return bad;
}

int RunNear(const char* what, unsigned label) {
    ResetCoprocessor();
    const bool ours =
        nfs::math::PointNearSegment_770960(Ours(0x00), Ours(0x10), Ours(0x20));
    ResetCoprocessor();
    const bool theirs = nfs::OriginalAt<NearFn>(0x00770960u)(
        Theirs(0x00), Theirs(0x10), Theirs(0x20));

    char name[96];
    snprintf(name, sizeof name, "%s.буфер[%u]", what, label);
    int bad = g_arena.Compare(name);
    bad += CompareBool(what, label, ours, theirs);
    return bad;
}

int PointNearSegmentCase() {
    int bad = 0;
    unsigned label = 0;

    for (unsigned a = 0; a < kTripleCount; ++a) {
        for (unsigned b = 0; b < kTripleCount; ++b) {
            for (unsigned p = 0; p < kTripleCount; ++p) {
                Prepare(a, b, p);
                bad += RunNear("рядом", label++);
            }
        }
    }

    // Точка ровно на отрезке, на его концах и чуть в стороне: три сравнения
    // тела берутся нестрого, строго и отрицанием строгого, и различить их
    // можно только на самой границе.
    static const float kNear[][3] = {
        {0.0f, 0.0f, 0.0f},  {1.0f, 2.0f, 3.0f},  {0.5f, 1.0f, 1.5f},
        {2.0f, 4.0f, 6.0f},  {-1.0f, -2.0f, -3.0f},
        {0.5f, 1.0f, 1.5f + 0x1p-20f},
        {0.5f, 1.0f + 1e6f, 1.5f},
    };
    for (unsigned i = 0; i < 7; ++i) {
        g_arena.Fill(0x3c);
        SeedTriple(0x00, kTriples[0]);
        SeedTriple(0x10, kTriples[4]);
        SeedTriple(0x20, kNear[i]);
        bad += RunNear("на границе", label++);
    }

    for (unsigned cell = 0; cell < 9; ++cell) {
        for (unsigned v = 0; v < kValueCount; ++v) {
            Prepare(4, 6, 7);
            g_arena.Seed(cell < 3 ? cell * 4
                                  : (cell < 6 ? 0x10 + (cell - 3) * 4
                                              : 0x20 + (cell - 6) * 4),
                         kValues[v]);
            bad += RunNear("особое", label++);
        }
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0076df10, "ClosestPointOnSegment", ClosestPointOnSegmentCase);
NFS_DIFF_CASE(0x00770960, "PointNearSegment", PointNearSegmentCase);

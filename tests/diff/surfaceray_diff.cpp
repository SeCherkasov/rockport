#include <stdio.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x00418200 — точка выхода луча на поверхности шара.
//
// Наружу тело зовёт две функции, обе в образе: корень (0x005C5E80) и меньшее
// из двух чисел (0x00401DA0). Больше ничего ему не нужно, и стенду довольно
// четырёх векторов.
//
// Набор обязан загнать тело в шесть исходов, и все шесть выбираются числами,
// а не флагом:
//
//   * плоская длина курса не больше 1e-5 — курс смотрит вверх или никуда,
//     и ответ бросается сразу;
//   * |lead| = |len² − r²| не больше 1e-5 — квадратное уравнение выродилось,
//     и берётся единственный корень −tail/(2·mid). Ловится радиусом, равным
//     плоской длине курса, поэтому в наборе есть пары «курс и его же длина»;
//   * дискриминант отрицателен — луч мимо шара;
//   * оба корня отрицательны — шар позади;
//   * один корень отрицателен — начало внутри шара;
//   * оба неотрицательны — выбор идёт через 0x00401DA0.
//
// Брошенный ответ проверяется наравне с остальными, и это здесь главное. Все
// пути отказа сходятся к одному чтению слота кадра, и слот этот обнулён в
// прологе: тело отвечает точкой на поверхности по направлению от центра к
// началу луча. Если бы он и вправду был неинициализированным, как читалось
// сперва, две стороны отвечали бы разное на каждом отказе — их кадры разной
// высоты, — и ноль расхождений на брошенных сценах и есть доказательство
// того, что слот обнулён.
//
// Округления здесь односторонние, и набор их слышит только на неудобных
// числах: десятичные доли и пары, у которых два произведения почти равны.

namespace nfs::math {
void AISteer_Ram(float* answer, const float* centre,
                                 float radius, const float* origin,
                                 const float* heading);
}  // namespace nfs::math

namespace {

using nfs::diff::kValueCount;
using nfs::diff::kValues;
using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using Fn = void(float*, const float*, float, const float*, const float*);

// 0x00 ответ, 0x20 центр, 0x40 начало, 0x60 курс.
Twin<0x80> g_arena;

float* Ours(unsigned offset) {
    return reinterpret_cast<float*>(static_cast<char*>(g_arena.Ours()) +
                                    offset);
}

float* Theirs(unsigned offset) {
    return reinterpret_cast<float*>(static_cast<char*>(g_arena.Theirs()) +
                                    offset);
}

int Run(const char* what, unsigned label, float radius) {
    char name[96];
    snprintf(name, sizeof name, "%s[%u]", what, label);

    ResetCoprocessor();
    nfs::math::AISteer_Ram(Ours(0x00), Ours(0x20), radius,
                                           Ours(0x40), Ours(0x60));
    ResetCoprocessor();
    nfs::OriginalAt<Fn>(0x00418200u)(Theirs(0x00), Theirs(0x20), radius,
                                     Theirs(0x40), Theirs(0x60));

    return g_arena.Compare(name);
}

void Seed3(unsigned offset, const float* value) {
    g_arena.Seed(offset + 0x0, value[0]);
    g_arena.Seed(offset + 0x4, value[1]);
    g_arena.Seed(offset + 0x8, value[2]);
}

void Prepare(const float* centre, const float* origin, const float* heading) {
    g_arena.Fill(0x5c);
    Seed3(0x20, centre);
    Seed3(0x40, origin);
    Seed3(0x60, heading);
}

const float kCentres[][3] = {
    {0.0f, 0.0f, 0.0f},
    {1.0f, 2.0f, 3.0f},
    {-0.3f, 0.7f, 0.35f},
    {100.0f, -0.5f, 0.1f},
};
const unsigned kCentreCount = sizeof(kCentres) / sizeof(kCentres[0]);

const float kOrigins[][3] = {
    {5.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 5.0f},
    {0.1f, 0.3f, 0.7f},
    {0.0f, 0.0f, 0.0f},
    {-2.0f, 1.0f, -2.0f},
    {0.35f, 0.35f, 0.35f},
};
const unsigned kOriginCount = sizeof(kOrigins) / sizeof(kOrigins[0]);

const float kHeadings[][3] = {
    {-1.0f, 0.0f, 0.0f},
    {1.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, -1.0f},
    {0.6f, 0.8f, 0.0f},
    // Плоская длина нулевая: курс смотрит вверх. Ответ бросается.
    {0.0f, 1.0f, 0.0f},
    {0.0f, 0.0f, 0.0f},
    // Плоская длина на самом пороге и рядом с ним.
    {1e-5f, 0.0f, 0.0f},
    {1e-6f, 0.0f, 1e-6f},
    {0.7f, -0.35f, 0.1f},
    {3.0f, 4.0f, 5.0f},
    {-0.1f, 0.3f, -0.7f},
};
const unsigned kHeadingCount = sizeof(kHeadings) / sizeof(kHeadings[0]);

const float kRadii[] = {1.0f, 0.5f, 2.5f, 0.1f, 0.0f, -1.0f, 0.35f};
const unsigned kRadiusCount = sizeof(kRadii) / sizeof(kRadii[0]);

int SurfaceRayCase() {
    int bad = 0;
    unsigned label = 0;

    for (unsigned c = 0; c < kCentreCount; ++c) {
        for (unsigned o = 0; o < kOriginCount; ++o) {
            for (unsigned h = 0; h < kHeadingCount; ++h) {
                for (unsigned r = 0; r < kRadiusCount; ++r) {
                    Prepare(kCentres[c], kOrigins[o], kHeadings[h]);
                    bad += Run("сцена", label++, kRadii[r]);
                }
            }
        }
    }

    // Вырожденное уравнение: радиус в точности равен плоской длине курса, и
    // тогда len² − r² обращается в ноль. Отдельно берётся радиус чуть в
    // сторону, чтобы порог 1e-5 был пройден с обеих сторон.
    static const float kNudge[] = {0.0f, 1e-4f, -1e-4f, 1e-7f, -1e-7f};
    for (unsigned c = 0; c < kCentreCount; ++c) {
        for (unsigned o = 0; o < kOriginCount; ++o) {
            for (unsigned h = 0; h < kHeadingCount; ++h) {
                const float x = kHeadings[h][0];
                const float z = kHeadings[h][2];
                const float span = __builtin_sqrtf(x * x + z * z);
                for (unsigned n = 0; n < 5; ++n) {
                    Prepare(kCentres[c], kOrigins[o], kHeadings[h]);
                    bad += Run("вырожденное", label++, span + kNudge[n]);
                }
            }
        }
    }

    // Начало ровно в центре: смещение выходит нулевым, и ответ — нулевой
    // вектор по второй ветви хвоста.
    for (unsigned c = 0; c < kCentreCount; ++c) {
        for (unsigned h = 0; h < kHeadingCount; ++h) {
            Prepare(kCentres[c], kCentres[c], kHeadings[h]);
            bad += Run("начало в центре", label++, 0.0f);
            Prepare(kCentres[c], kCentres[c], kHeadings[h]);
            bad += Run("начало в центре", label++, 1.0f);
        }
    }

    // Особые значения по одному на прогон: центр, начало, курс и радиус.
    static const unsigned kCells[] = {0x20, 0x24, 0x28, 0x40, 0x44,
                                      0x48, 0x60, 0x64, 0x68};
    for (unsigned k = 0; k < sizeof(kCells) / sizeof(kCells[0]); ++k) {
        for (unsigned v = 0; v < kValueCount; ++v) {
            Prepare(kCentres[2], kOrigins[2], kHeadings[8]);
            g_arena.Seed(kCells[k], kValues[v]);
            bad += Run("особое", label++, 0.35f);
        }
    }
    for (unsigned v = 0; v < kValueCount; ++v) {
        Prepare(kCentres[2], kOrigins[2], kHeadings[8]);
        bad += Run("особый радиус", label++, kValues[v]);
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00418200, "SurfacePointAlongRay", SurfaceRayCase);

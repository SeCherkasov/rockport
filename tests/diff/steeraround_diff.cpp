#include <stdio.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x00418590 — с какой стороны обходить помеху.
//
// Наружу тело зовёт три вещи, и все три в образе: корень (0x005C5E80),
// приведение к единичной длине (0x0040FE20) и вопрос о встрече отрезка с
// кругом (0x00767400). Ни одна из трёх не трогает состояния игры.
//
// Набор обязан развести четыре вещи, и каждая из них — своя часть тела.
//
// Первое: отказ. 0x00767400 отвечает «нет», и тогда ответом становятся три
// слова по 0x008A2FB4, а не направление. Лучи мимо помехи в наборе есть, и
// радиус помехи среди них берётся нулевым — тогда отвечает «нет» почти всё.
//
// Второе: выбор из двух мест. Побеждает ближайшее, сравнение строгое, и на
// равных расстояниях выигрывает дальнее. Симметричные постановки — помеха
// ровно по курсу, стоящий на её оси — в наборе есть именно ради этого края.
//
// Третье: наложение. Ответ разрешено класть туда же, откуда читается точка
// стояния: оригинал держит все три составляющие до первой записи. Такие
// прогоны идут отдельным заходом, с одним и тем же адресом в двух аргументах.
//
// Четвёртое: округления. Курс участвует дважды и по-разному — сплющенным для
// вопроса о встрече и целым для перпендикуляра, — а расстояния до двух мест
// спилены по-разному: ближнее по слову, дальнее не спилено вовсе. Слышно это
// только на неудобных числах, и они здесь десятичные.

namespace nfs::math {
void SteerAroundObstacle_418590(float* answer, const float* from,
                                const float* heading, float reach,
                                float clearance, const float* around,
                                float radius);
}  // namespace nfs::math

namespace {

using nfs::diff::kValueCount;
using nfs::diff::kValues;
using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using Fn = void(float*, const float*, const float*, float, float, const float*,
                float);

// 0x00 ответ, 0x20 точка стояния, 0x40 курс, 0x60 помеха.
Twin<0x80> g_arena;

float* Ours(unsigned offset) {
    return reinterpret_cast<float*>(static_cast<char*>(g_arena.Ours()) +
                                    offset);
}

float* Theirs(unsigned offset) {
    return reinterpret_cast<float*>(static_cast<char*>(g_arena.Theirs()) +
                                    offset);
}

int Run(const char* what, unsigned label, unsigned answerAt, float reach,
        float clearance, float radius) {
    char name[96];
    snprintf(name, sizeof name, "%s[%u]", what, label);

    ResetCoprocessor();
    nfs::math::SteerAroundObstacle_418590(Ours(answerAt), Ours(0x20),
                                          Ours(0x40), reach, clearance,
                                          Ours(0x60), radius);
    ResetCoprocessor();
    nfs::OriginalAt<Fn>(0x00418590u)(Theirs(answerAt), Theirs(0x20),
                                     Theirs(0x40), reach, clearance,
                                     Theirs(0x60), radius);

    return g_arena.Compare(name);
}

void Seed3(unsigned offset, const float* value) {
    g_arena.Seed(offset + 0x0, value[0]);
    g_arena.Seed(offset + 0x4, value[1]);
    g_arena.Seed(offset + 0x8, value[2]);
}

void Prepare(const float* from, const float* heading, const float* around) {
    g_arena.Fill(0x71);
    Seed3(0x20, from);
    Seed3(0x40, heading);
    Seed3(0x60, around);
}

const float kFroms[][3] = {
    {0.0f, 0.0f, 0.0f},
    {0.1f, 0.3f, 0.7f},
    {-10.0f, 0.5f, 2.5f},
    {100.25f, -3.5f, 0.35f},
};
const unsigned kFromCount = sizeof(kFroms) / sizeof(kFroms[0]);

const float kHeadings[][3] = {
    {1.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 1.0f},
    {0.6f, 0.8f, 0.0f},
    {0.35f, 0.1f, 0.7f},
    // Сплющенный курс вырожден, целый — нет: приведение к единичной длине
    // спрашивается о двух разных векторах.
    {0.0f, 1.0f, 0.0f},
    {0.0f, 0.0f, 0.0f},
    {3.0f, -4.0f, 5.0f},
};
const unsigned kHeadingCount = sizeof(kHeadings) / sizeof(kHeadings[0]);

const float kArounds[][3] = {
    {5.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 5.0f},
    {2.5f, 1.0f, 2.5f},
    {0.35f, 0.35f, 0.35f},
    // Помеха ровно там, где стоим: обе стороны выходят на равные расстояния.
    {0.0f, 0.0f, 0.0f},
};
const unsigned kAroundCount = sizeof(kArounds) / sizeof(kArounds[0]);

// Дальность, зазор, радиус.
const float kSizes[][3] = {
    {10.0f, 1.0f, 1.0f},   {1.0f, 0.0f, 0.0f},   {0.35f, 0.7f, 0.1f},
    {100.0f, 2.5f, 0.5f},  {0.0f, 1.0f, 1.0f},   {10.0f, -1.0f, 1.0f},
};
const unsigned kSizeCount = sizeof(kSizes) / sizeof(kSizes[0]);

int SteerAroundCase() {
    int bad = 0;
    unsigned label = 0;

    for (unsigned f = 0; f < kFromCount; ++f) {
        for (unsigned h = 0; h < kHeadingCount; ++h) {
            for (unsigned a = 0; a < kAroundCount; ++a) {
                for (unsigned s = 0; s < kSizeCount; ++s) {
                    Prepare(kFroms[f], kHeadings[h], kArounds[a]);
                    bad += Run("обход", label++, 0x00, kSizes[s][0],
                               kSizes[s][1], kSizes[s][2]);
                }
            }
        }
    }

    // Помеха ровно по курсу: два места выходят зеркальными, и выбор решает
    // строгое сравнение.
    for (unsigned f = 0; f < kFromCount; ++f) {
        for (unsigned h = 0; h < kHeadingCount; ++h) {
            float ahead[3];
            for (unsigned i = 0; i < 3; ++i) {
                ahead[i] = kFroms[f][i] + kHeadings[h][i] * 4.0f;
            }
            for (unsigned s = 0; s < kSizeCount; ++s) {
                Prepare(kFroms[f], kHeadings[h], ahead);
                bad += Run("по курсу", label++, 0x00, kSizes[s][0],
                           kSizes[s][1], kSizes[s][2]);
            }
        }
    }

    // Ответ кладётся туда же, откуда читается точка стояния.
    for (unsigned h = 0; h < kHeadingCount; ++h) {
        for (unsigned a = 0; a < kAroundCount; ++a) {
            for (unsigned s = 0; s < kSizeCount; ++s) {
                Prepare(kFroms[1], kHeadings[h], kArounds[a]);
                bad += Run("ответ поверх точки", label++, 0x20, kSizes[s][0],
                           kSizes[s][1], kSizes[s][2]);
            }
        }
    }

    // Особые значения по одному на прогон: точка, курс, помеха и все три
    // числа.
    static const unsigned kCells[] = {0x20, 0x24, 0x28, 0x40, 0x44,
                                      0x48, 0x60, 0x64, 0x68};
    for (unsigned k = 0; k < sizeof(kCells) / sizeof(kCells[0]); ++k) {
        for (unsigned v = 0; v < kValueCount; ++v) {
            Prepare(kFroms[1], kHeadings[3], kArounds[2]);
            g_arena.Seed(kCells[k], kValues[v]);
            bad += Run("особое", label++, 0x00, 10.0f, 1.0f, 1.0f);
        }
    }
    for (unsigned v = 0; v < kValueCount; ++v) {
        Prepare(kFroms[1], kHeadings[3], kArounds[2]);
        bad += Run("особая дальность", label++, 0x00, kValues[v], 1.0f, 1.0f);
        Prepare(kFroms[1], kHeadings[3], kArounds[2]);
        bad += Run("особый зазор", label++, 0x00, 10.0f, kValues[v], 1.0f);
        Prepare(kFroms[1], kHeadings[3], kArounds[2]);
        bad += Run("особый радиус", label++, 0x00, 10.0f, 1.0f, kValues[v]);
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x00418590, "SteerAroundObstacle", SteerAroundCase);

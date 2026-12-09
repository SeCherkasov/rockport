#include <stdio.h>

#include "case.h"
#include "core/original.h"
#include "twin.h"

// Разбор 0x005B54D0 — поворот по короткой дуге и умножение на третий кватернион.
//
// Тело зовёт пять чужих функций — арксинус, синус, умножение четвёрки на число,
// приведение к единичной длине и произведение кватернионов, — и все пять лежат
// в образе, так что стенду достаточно четырёх буферов.
//
// Проверять здесь надо три границы, и все три ветвятся по скалярному
// произведению.
//
// Первая — знак. Отрицательное произведение переворачивает КОПИЮ дальнего
// конца, а не сам конец, и прямая ветвь ниже читает конец из памяти
// вызывающего, непереверну́тым. Поэтому в наборе есть пары, у которых
// произведение отрицательно И по модулю больше 0.999: только на них видно, что
// переворот до прямой ветви не доходит.
//
// Вторая — сам порог 0.999. Пары подобраны так, чтобы произведение садилось по
// обе стороны от него на расстоянии младшего бита, а не на глаз.
//
// Третья — где именно широкое значение падает во float. Сравнение идёт по
// широкому произведению, а арксинусу отдаётся уже упавшее, и это разные числа.
//
// Отдельно проверяется, что приёмник может совпадать с любым из источников:
// ответ собирается в кадре и выкладывается последним делом.

namespace nfs::math {
void SlerpThenTurn_5b54d0(const float* from, const float* to, float mix,
                          const float* turn, float* out);
}  // namespace nfs::math

namespace {

using nfs::diff::kValues;
using nfs::diff::ResetCoprocessor;
using nfs::diff::Twin;

using Fn = void(const float*, const float*, float, const float*, float*);

// 0x00 ближний, 0x10 дальний, 0x20 поворот, 0x30 приёмник.
Twin<0x80> g_arena;

float* Ours(unsigned offset) {
    return reinterpret_cast<float*>(static_cast<char*>(g_arena.Ours()) +
                                    offset);
}

int Run(const char* what, unsigned label, float mix, unsigned outOffset) {
    char name[96];
    snprintf(name, sizeof(name), "%s[%u]", what, label);

    ResetCoprocessor();
    nfs::math::SlerpThenTurn_5b54d0(Ours(0x00), Ours(0x10), mix, Ours(0x20),
                                    Ours(outOffset));
    ResetCoprocessor();
    float* const theirs =
        reinterpret_cast<float*>(static_cast<char*>(g_arena.Theirs()) + 0x00);
    nfs::OriginalAt<Fn>(0x005b54d0u)(
        theirs, theirs + 4, mix, theirs + 8,
        reinterpret_cast<float*>(static_cast<char*>(g_arena.Theirs()) +
                                 outOffset));
    return g_arena.Compare(name);
}

void SeedQuad(unsigned offset, const float* quad) {
    for (unsigned i = 0; i < 4; ++i) {
        g_arena.Seed(offset + i * 4, quad[i]);
    }
}

// Кватернионы. Первые восемь единичной длины и стоя́т парами так, чтобы
// произведение соседей ложилось по обе стороны порога; дальше идут
// ненормированные, отрицательные и нулевой.
const float kQuads[][4] = {
    {0.0f, 0.0f, 0.0f, 1.0f},
    {0.0f, 0.0f, 0.0f, -1.0f},
    // cos/sin четверти оборота: произведение с единичным равно 0x1.6a09e6p-1.
    {0.0f, 0.0f, 0x1.6a09e6p-1f, 0x1.6a09e6p-1f},
    // Произведение с единичным ровно под порогом 0.999: 0x1.ff7ceap-1.
    {0.0f, 0x1.4e6ffap-5f, 0.0f, 0x1.ff7ceap-1f},
    // И ровно над ним: 0x1.ff7cf2p-1.
    {0.0f, 0x1.4e60p-5f, 0.0f, 0x1.ff7cf2p-1f},
    // Те же две, перевёрнутые: произведение отрицательно и по модулю за
    // порогом, так что прямая ветвь получает конец без переворота.
    {0.0f, -0x1.4e6ffap-5f, 0.0f, -0x1.ff7ceap-1f},
    {0.0f, -0x1.4e60p-5f, 0.0f, -0x1.ff7cf2p-1f},
    {0x1.0p-1f, 0x1.0p-1f, 0x1.0p-1f, 0x1.0p-1f},
    {-0x1.0p-1f, 0x1.0p-1f, -0x1.0p-1f, 0x1.0p-1f},
    // Неудобные десятичные: округление посреди выражения слышно только на них.
    {0.1f, 0.3f, 0.7f, 0.35f},
    {-0.7f, 0.35f, 0.1f, 0.3f},
    {0.35f, -0.1f, -0.3f, 0.7f},
    // Ненормированные и вырожденные.
    {0.0f, 0.0f, 0.0f, 0.0f},
    {1.0f, 1.0f, 1.0f, 1.0f},
    {0x1p-80f, 0x1p-80f, 0x1p-80f, 0x1p-80f},
    {1e20f, -1e20f, 1e20f, -1e20f},
};
const unsigned kQuadCount = sizeof(kQuads) / sizeof(kQuads[0]);

// Доли. Порог берётся и на концах, и вне отрезка: оригинал долю не зажимает.
const float kMixes[] = {0.0f,  1.0f,  0.5f,  0.1f,  0.3f,
                        0.7f,  0.35f, -0.25f, 1.25f, 0x1p-80f};
const unsigned kMixCount = sizeof(kMixes) / sizeof(kMixes[0]);

void Prepare(unsigned from, unsigned to, unsigned turn) {
    g_arena.Fill(0x5a);
    SeedQuad(0x00, kQuads[from]);
    SeedQuad(0x10, kQuads[to]);
    SeedQuad(0x20, kQuads[turn]);
}

int SlerpThenTurnCase() {
    int bad = 0;
    unsigned label = 0;

    // Все пары концов на трёх поворотах и трёх долях.
    static const unsigned kTurns[] = {0, 7, 9};
    static const unsigned kSomeMixes[] = {2, 3, 6};
    for (unsigned from = 0; from < kQuadCount; ++from) {
        for (unsigned to = 0; to < kQuadCount; ++to) {
            for (unsigned t = 0; t < 3; ++t) {
                Prepare(from, to, kTurns[t]);
                bad += Run("концы", label++, kMixes[kSomeMixes[t]], 0x30);
            }
        }
    }

    // Вся решётка долей на парах, стоя́щих по обе стороны порога.
    static const unsigned kEdges[][2] = {{0, 3}, {0, 4}, {0, 5},
                                         {0, 6}, {3, 4}, {5, 6}};
    for (unsigned e = 0; e < 6; ++e) {
        for (unsigned m = 0; m < kMixCount; ++m) {
            Prepare(kEdges[e][0], kEdges[e][1], 9);
            bad += Run("порог", label++, kMixes[m], 0x30);
        }
    }

    // Особые значения по одному на прогон, в каждой из двенадцати ячеек входа.
    for (unsigned cell = 0; cell < 12; ++cell) {
        for (unsigned v = 0; v < nfs::diff::kValueCount; ++v) {
            Prepare(9, 3, 7);
            g_arena.Seed(cell * 4, kValues[v]);
            bad += Run("особое во входе", label++, 0.35f, 0x30);
        }
    }

    // Особые значения в доле.
    for (unsigned v = 0; v < nfs::diff::kValueCount; ++v) {
        Prepare(9, 3, 7);
        bad += Run("особое в доле", label++, kValues[v], 0x30);
        Prepare(0, 5, 7);
        bad += Run("особое в доле за порогом", label++, kValues[v], 0x30);
    }

    // Приёмник поверх любого из источников.
    static const unsigned kPlaces[] = {0x00, 0x10, 0x20, 0x30};
    for (unsigned p = 0; p < 4; ++p) {
        for (unsigned e = 0; e < 6; ++e) {
            for (unsigned m = 0; m < 4; ++m) {
                Prepare(kEdges[e][0], kEdges[e][1], 7);
                bad += Run("приёмник поверх", label++, kMixes[m], kPlaces[p]);
            }
        }
    }

    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x005b54d0, "SlerpThenTurn", SlerpThenTurnCase);

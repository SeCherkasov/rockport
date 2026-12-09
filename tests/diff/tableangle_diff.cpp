#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "game/math/scalar/sine.h"

// Разборы для src/game/math/scalar/tableangle.cpp.
//
// Все четыре функции — чистая арифметика над константами и таблицей из
// .rdata, никуда за пределы образа не уходят: корень 0x005c5e80, синус
// 0x0045db30 и таблица арктангенсов 0x008ECB70 лежат внутри.
//
// У TableAngle при неотрицательных входах оригинал отвечает через
// `mov ax,cx` — старшая половина eax там не определена (в ветке равенства
// это остаток пути вычисления). Scrubbed читает только ax; остальные
// потребители ещё не полностью сверены. Поэтому этот разбор
// разбор всегда сравнивает младшие шестнадцать бит, а полные тридцать два —
// лишь когда хоть один вход отрицателен: те ветки кладут eax целиком.

namespace nfs::math {
float* NormaliseIntoGated(const float* src, float* dst);
int TableAngle(float a, float b);
long double TableAngleScrubbed(float first, float second);
}  // namespace nfs::math

namespace {

// Битовая соседка: тот же float на один ulp вверх или вниз по модулю.
float NudgeBits(float value, int step) {
    unsigned bits;
    memcpy(&bits, &value, sizeof(bits));
    bits += static_cast<unsigned>(step);
    float out;
    memcpy(&out, &bits, sizeof(out));
    return out;
}

float FromBits(unsigned bits) {
    float out;
    memcpy(&out, &bits, sizeof(out));
    return out;
}

// ---------------------------------------------------- нормализация

int NormaliseCase() {
    using Fn = float*(const float*, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0040fe20);

    // Порог сидит на квадрате длины, поэтому соседи строятся из его же
    // константы: множители 0.9 и 1.1 уводят по обе стороны, не полагаясь
    // на то, как округлится квадрат компоненты.
    const float gate = *reinterpret_cast<const float*>(0x00890518);
    const float kNaN = FromBits(0x7fc00000u);
    const float kInf = FromBits(0x7f800000u);
    const float kDenorm = FromBits(0x00000001u);

    float seeds[][3] = {
        {1.0f, 0.0f, 0.0f},          // уже единичный
        {0.0f, -1.0f, 0.0f},         // знак должен пережить нормализацию
        {3.0f, 4.0f, 0.0f},          // 3-4-5, точный корень
        {1.5f, -2.5f, 4.0f},         // произвольный
        {1e18f, 1e18f, 1e18f},       // квадрат уходит в бесконечность
        {0.0f, 0.0f, 0.0f},          // нулевая длина — масштаб ноль
        {-0.0f, 0.0f, -0.0f},        // минус нули под нулевым масштабом
        {1e-25f, 0.0f, 0.0f},        // глубоко под порогом
        {0.0f, kDenorm, 0.0f},       // денормал: квадрат — ноль
        {kInf, 1.0f, 0.0f},          // бесконечность в квадрате
        {-kInf, 0.0f, 0.0f},
        {0.0f, 0.0f, 0.0f},          // два места под соседей порога
        {0.0f, 0.0f, 0.0f},
        {kNaN, 1.0f, 0.0f},          // NaN: маска fcomp ловит unordered
    };
    // len2 получится квадратом компоненты; сторона порога известна, потому
    // что 0.9 и 1.1 в квадрате уводят на десятки процентов, а не на ulp.
    seeds[11][0] = gate * 0.9f;
    seeds[12][0] = gate * 1.1f;

    int bad = 0;
    for (unsigned i = 0; i < sizeof(seeds) / sizeof(seeds[0]); ++i) {
        float ours_dst[3], theirs_dst[3];
        float* const ours_ret = nfs::math::NormaliseIntoGated(seeds[i], ours_dst);
        float* const theirs_ret = original(seeds[i], theirs_dst);

        char what[64];
        snprintf(what, sizeof(what), "normalise[%u]", i);
        bad += nfs::diff::CompareFloats(what, ours_dst, theirs_dst, 3);
        const unsigned off_a = static_cast<unsigned>(ours_ret - ours_dst);
        const unsigned off_b = static_cast<unsigned>(theirs_ret - theirs_dst);
        bad += nfs::diff::CompareWords("normalise возврат", &off_a, &off_b,
                                       sizeof(off_a));
    }

    // Вызов на месте: оригинал читает компоненту прямо перед записью её же
    // слота, и наша копия обязана делать так же.
    float ours_in[3] = {3.0f, -4.0f, 12.0f};
    float theirs_in[3] = {3.0f, -4.0f, 12.0f};
    nfs::math::NormaliseIntoGated(ours_in, ours_in);
    original(theirs_in, theirs_in);
    bad += nfs::diff::CompareFloats("normalise на месте", ours_in, theirs_in,
                                    3);

    // The wide squared length exceeds the gate, but its float rounding is
    // exactly the gate. Comparing before the original's DWORD store would
    // produce a unit vector instead of three positive zeroes.
    const float boundary[3] = {FromBits(0x3a83126eu), FromBits(0x34cca749u), 0.0f};
    const float zero[3] = {0.0f, 0.0f, 0.0f};
    float ours_boundary[3], theirs_boundary[3];
    nfs::math::NormaliseIntoGated(boundary, ours_boundary);
    original(boundary, theirs_boundary);
    bad += nfs::diff::CompareWords("normalise rounded gate", ours_boundary,
                                   theirs_boundary, sizeof(ours_boundary));
    bad += nfs::diff::CompareWords("normalise original gate zero", theirs_boundary,
                                   zero, sizeof(theirs_boundary));
    memcpy(ours_boundary, boundary, sizeof(boundary));
    memcpy(theirs_boundary, boundary, sizeof(boundary));
    nfs::math::NormaliseIntoGated(ours_boundary, ours_boundary);
    original(theirs_boundary, theirs_boundary);
    bad += nfs::diff::CompareWords("normalise rounded gate in place", ours_boundary,
                                   theirs_boundary, sizeof(ours_boundary));
    return bad;
}

// ---------------------------------------------------- табличный угол

int TableAngleCase() {
    using Fn = int(float, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045ded0);

    const float kDenorm = FromBits(0x00000001u);
    const float kNaN = FromBits(0x7fc00000u);

    // Все четыре квадранта на каждое из трёх соотношений |a| и |b|, нули
    // обоих знаков, точные кратные 1/256 (дробная часть интерполяции — ноль)
    // и отношение вплотную к единице — старший индекс 255 читает t[256].
    const float kPairs[][2] = {
        {1.0f, 0.0f},        {0.0f, 1.0f},        {0.0f, 0.0f},
        {-0.0f, 0.0f},       {0.0f, -0.0f},       {-0.0f, -0.0f},
        {5.0f, 3.0f},        {3.0f, 5.0f},        {4.0f, 4.0f},
        {-5.0f, 3.0f},       {-3.0f, 5.0f},       {-4.0f, 4.0f},
        {5.0f, -3.0f},       {3.0f, -5.0f},       {4.0f, -4.0f},
        {-5.0f, -3.0f},      {-3.0f, -5.0f},      {-4.0f, -4.0f},
        {-1.0f, 0.0f},       {0.0f, -1.0f},       {-1.0f, -1.0f},
        {256.0f, 1.0f},      {256.0f, 255.0f},    {512.0f, 2.0f},
        {65536.0f, 65535.0f},                     // отношение у самой единицы
        {1.0f, NudgeBits(1.0f, -1)},              // ...и ещё ближе
        {1e30f, 1e-30f},     {1e-30f, 1e30f},     // масштабы врозь
        {kDenorm, 1.0f},     {1.0f, kDenorm},     // денормал в делении
        {kDenorm, kDenorm},                       // равенство денормалов
        {1e38f, 1e38f},
        {kNaN, 1.0f},        {1.0f, kNaN},       // unordered — ветка равенства
        {kNaN, kNaN},        {kNaN, -1.0f},      // NaN не отрицателен
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kPairs) / sizeof(kPairs[0]); ++i) {
        const int ours = nfs::math::TableAngle(kPairs[i][0], kPairs[i][1]);
        const int theirs = original(kPairs[i][0], kPairs[i][1]);
        char what[64];
        snprintf(what, sizeof(what), "angle[%u] (%g, %g)", i,
                 static_cast<double>(kPairs[i][0]),
                 static_cast<double>(kPairs[i][1]));
        const unsigned short ours16 = static_cast<unsigned short>(ours);
        const unsigned short theirs16 = static_cast<unsigned short>(theirs);
        bad += nfs::diff::CompareWords(what, &ours16, &theirs16,
                                       sizeof(ours16));
        // Отрицательный вход (NaN не отрицателен) — квадрант не нулевой,
        // и обе стороны кладут все тридцать два бита.
        if (kPairs[i][0] < 0.0f || kPairs[i][1] < 0.0f) {
            bad += nfs::diff::CompareWords(what, &ours, &theirs,
                                           sizeof(ours));
        }
    }
    return bad;
}

// ---------------------------------------------------- гашеный угол

int ScrubbedCase() {
    using Fn = long double(float, float);
    Fn* const original = nfs::OriginalAt<Fn>(0x005cb5d0);

    const float gate = *reinterpret_cast<const float*>(0x008a2f9c);
    const float kNaN = FromBits(0x7fc00000u);
    const float kInf = FromBits(0x7f800000u);

    // Порог здесь сравнивается с самим модулем, поэтому соседи в один ulp
    // осмысленны: на пороге — гасится (неравенство строгое), на ulp выше —
    // уже нет.
    const float kPairs[][2] = {
        {1.0f, 1.0f},        {-1.0f, 1.0f},      {1.0f, -1.0f},
        {-1.0f, -1.0f},      {0.0f, 0.0f},       {-0.0f, 0.0f},
        {3.0f, 4.0f},        {4.0f, 3.0f},       // порядок аргументов
        {kNaN, 1.0f},        {1.0f, kNaN},       {kNaN, kNaN},
        {kInf, 1.0f},        {1.0f, -kInf},
        {gate, 1.0f},        {NudgeBits(gate, 1), 1.0f},
        {-gate, 1.0f},       {-NudgeBits(gate, 1), 1.0f},
        {1.0f, gate},        {1.0f, NudgeBits(gate, 1)},
        {NudgeBits(gate, -1), NudgeBits(gate, 1)},
        {1e30f, 1e-30f},     {-1e30f, 1e30f},
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kPairs) / sizeof(kPairs[0]); ++i) {
        const float ours =
            nfs::math::TableAngleScrubbed(kPairs[i][0], kPairs[i][1]);
        const float theirs = original(kPairs[i][0], kPairs[i][1]);
        char what[64];
        snprintf(what, sizeof(what), "scrubbed[%u]", i);
        bad += nfs::diff::CompareFloats(what, &ours, &theirs, 1);
    }
    return bad;
}

// ---------------------------------------------------- синус радиан

int SineRadiansCase() {
    using Fn = decltype(::nfs::math::SineOfRadians);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045dbd0);

    const float kNaN = FromBits(0x7fc00000u);
    const float kInf = FromBits(0x7f800000u);

    // Вне диапазона и NaN — не крайние случаи, а смысл разбора: _ftol на
    // них выдаёт 64-битный integer indefinite 0x8000000000000000;
    // его младшее слово — ноль — обязан дать
    // тот же ноль и у нас.
    const float kSeeds[] = {
        0.0f,      -0.0f,      1.0f,       -1.0f,
        1.5707964f, -1.5707964f,           // ±пи/2
        3.1415927f, -3.1415927f,           // ±пи
        6.2831855f, 12.566371f,            // полный оборот и два
        100.0f,    -100.0f,                // много оборотов
        0.0001f,   -0.0001f,
        1e30f,     -1e30f,                 // далеко за диапазоном _ftol
        kNaN,      kInf,      -kInf,
    };

    int bad = 0;
    for (unsigned i = 0; i < sizeof(kSeeds) / sizeof(kSeeds[0]); ++i) {
        const float ours = nfs::math::SineOfRadians(kSeeds[i]);
        const float theirs = original(kSeeds[i]);
        char what[64];
        snprintf(what, sizeof(what), "sine[%u] (%g)", i,
                 static_cast<double>(kSeeds[i]));
        bad += nfs::diff::CompareFloats(what, &ours, &theirs, 1);
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0040fe20, "NormaliseIntoGated", NormaliseCase);
NFS_DIFF_CASE(0x0045ded0, "TableAngle", TableAngleCase);
NFS_DIFF_CASE(0x005cb5d0, "TableAngleScrubbed", ScrubbedCase);
NFS_DIFF_CASE(0x0045dbd0, "SineOfRadians", SineRadiansCase);

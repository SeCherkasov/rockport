#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"

// Разборы для src/game/math/scalar/scalar.cpp — той его части, которой не нужен
// объект: она считает из аргументов и констант образа и ничего больше не
// трогает.
//
// Здесь два отдельных повода. Первый общий: почти всё в этом файле — выбор
// между ветками по сравнению с плавающей точкой, а сравнение у x87 отвечает
// тремя способами, и «не больше» с «меньше» расходятся ровно на том, которого
// нет. Поэтому в наборе есть и он, и обе бесконечности, и оба нуля.
//
// Второй частный: SignedByFlags по адресам 0x00572300 и 0x00572330 стоит на
// пути отрисовки радара, и его читали глазами. Чтение — не доказательство;
// здесь он сверен на всех шестнадцати сочетаниях флагов.

namespace nfs::math {

int FloorToInt(float value);
int CeilingToInt(float value);
float AbsoluteValue(float value);
float Larger(float left, float right);
float Smaller(float left, float right);
float LargerThrough(const float* left, const float* right);
float SmallerThrough(const float* left, const float* right);
float NFS_STDCALL ExpandByte(const float* table, unsigned char value);
float NFS_STDCALL ExpandShort(const float* table, unsigned short value);
float LerpTowards(float from, float to, float amount);
void LerpThroughPointers(float* result, float amount, const float* from,
                         const float* to);
void LerpWithBias(float from, float to, float amount, const float* bias,
                  float* result);
float CubicHorner(float t, float constant, float linear, float quadratic,
                  float cubic);
float ClampToMargins(float centre, float value, float above, float below);
float ClampToMargin(float centre, float value, float margin);
float LargerThenCapped(float left, float right, float cap);
bool WithinMargin(float centre, float value, float margin);
int NFS_STDCALL StrictlyWithinMargin(float value, float centre, float margin);
template <unsigned Margin>
bool WithinFixedMargin(float centre, float value);
void NFS_THISCALL MakeLineThroughPoints(float* self, float x1, float y1,
                                        float x2, float y2);
template <unsigned Positive, unsigned Negative, unsigned Scale>
float NFS_STDCALL SignedByFlags(unsigned char flags, float value);
template <unsigned Bias, unsigned Scale>
long double NFS_STDCALL NegatedBiasedLerp(float amount, float from, float to);
template <unsigned FirstCounter, unsigned FirstBias, unsigned SecondCounter,
          unsigned SecondBias>
void ReadBiasedCounters(float* first, float* second);

}  // namespace nfs::math

namespace {

const float kSeeds[] = {
    0.0f,   -0.0f,  1.0f,   -1.0f,      0.5f,
    -0.5f,  3.25f,  -7.75f, 1e30f,      1e-30f,
    1234.5f, -1234.5f, 0.001f, __builtin_nanf(""), __builtin_inff(),
    -__builtin_inff(),
};
constexpr unsigned kCount = sizeof kSeeds / sizeof kSeeds[0];

float Seed(unsigned index) { return kSeeds[index % kCount]; }

int SameFloat(const char* what, unsigned address, float ours, float theirs) {
    if (memcmp(&ours, &theirs, sizeof ours) == 0) { return 0; }
    printf("    0x%08x %s: оригинал %08x, наша %08x\n", address, what,
           __builtin_bit_cast(unsigned, theirs),
           __builtin_bit_cast(unsigned, ours));
    return 1;
}

// Ответ, который оригинал оставляет в st(0) неокруглённым, снимается во всю
// ширину регистра: значащих байт у `long double` на i386 десять.
int SameWide(const char* what, unsigned address, long double ours,
             long double theirs) {
    if (memcmp(&ours, &theirs, 10) == 0) { return 0; }
    printf("    0x%08x %s: ширина ответа разошлась\n", address, what);
    return 1;
}

int SameInt(const char* what, unsigned address, int ours, int theirs) {
    if (ours == theirs) { return 0; }
    printf("    0x%08x %s: оригинал %d, наша %d\n", address, what, theirs,
           ours);
    return 1;
}

// --- то, ради чего разбор заведён сейчас -----------------------------------

int SignedByFlagsCase() {
    using Fn = float NFS_STDCALL(unsigned char, float);
    int bad = 0;
    for (unsigned flags = 0; flags < 16; ++flags) {
        for (unsigned seed = 0; seed < kCount; ++seed) {
            const float value = Seed(seed);
            const unsigned char byte = static_cast<unsigned char>(flags);
            char what[64];
            snprintf(what, sizeof what, "флаги %x, значение %08x", flags,
                     __builtin_bit_cast(unsigned, value));
            bad += SameFloat(
                what, 0x00572300,
                nfs::math::SignedByFlags<0x1u, 0x2u, 0x891068u>(byte, value),
                nfs::OriginalAt<Fn>(0x00572300)(byte, value));
            bad += SameFloat(
                what, 0x00572330,
                nfs::math::SignedByFlags<0x4u, 0x8u, 0x891068u>(byte, value),
                nfs::OriginalAt<Fn>(0x00572330)(byte, value));
        }
    }
    return bad;
}

// --- округления ------------------------------------------------------------

int RoundingCase() {
    using Fn = int(float);
    int bad = 0;
    // Целые и полуцелые в обе стороны: пол и потолок расходятся с округлением
    // к ближайшему именно на них.
    static const float kExtra[] = {
        2.5f, -2.5f, 1.5f, -1.5f, 0.5f, -0.5f, 2.0f, -2.0f, 0.4999999f,
        -0.4999999f, 1e7f + 0.5f,
    };
    for (unsigned seed = 0; seed < kCount; ++seed) {
        const float value = Seed(seed);
        char what[48];
        snprintf(what, sizeof what, "%08x", __builtin_bit_cast(unsigned,
                                                               value));
        bad += SameInt(what, 0x004e1020, nfs::math::FloorToInt(value),
                       nfs::OriginalAt<Fn>(0x004e1020)(value));
        bad += SameInt(what, 0x004e0ff0, nfs::math::CeilingToInt(value),
                       nfs::OriginalAt<Fn>(0x004e0ff0)(value));
    }
    for (float value : kExtra) {
        char what[48];
        snprintf(what, sizeof what, "%08x", __builtin_bit_cast(unsigned,
                                                               value));
        bad += SameInt(what, 0x004e1020, nfs::math::FloorToInt(value),
                       nfs::OriginalAt<Fn>(0x004e1020)(value));
        bad += SameInt(what, 0x004e0ff0, nfs::math::CeilingToInt(value),
                       nfs::OriginalAt<Fn>(0x004e0ff0)(value));
    }
    return bad;
}

// --- выбор одного из двух --------------------------------------------------

int ChoiceCase() {
    using Unary = float(float);
    using Binary = float(float, float);
    using Through = float(const float*, const float*);
    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        const float value = Seed(seed);
        char what[48];
        snprintf(what, sizeof what, "%08x", __builtin_bit_cast(unsigned,
                                                               value));
        bad += SameFloat(what, 0x004692f0, nfs::math::AbsoluteValue(value),
                         nfs::OriginalAt<Unary>(0x004692f0)(value));

        for (unsigned other = 0; other < kCount; ++other) {
            const float right = Seed(other);
            char pair[64];
            snprintf(pair, sizeof pair, "%08x и %08x",
                     __builtin_bit_cast(unsigned, value),
                     __builtin_bit_cast(unsigned, right));
            bad += SameFloat(pair, 0x00469360, nfs::math::Larger(value, right),
                             nfs::OriginalAt<Binary>(0x00469360)(value, right));
            bad += SameFloat(pair, 0x00469380, nfs::math::Smaller(value, right),
                             nfs::OriginalAt<Binary>(0x00469380)(value, right));
            bad += SameFloat(
                pair, 0x00762be0, nfs::math::LargerThrough(&value, &right),
                nfs::OriginalAt<Through>(0x00762be0)(&value, &right));
            bad += SameFloat(
                pair, 0x00762bc0, nfs::math::SmallerThrough(&value, &right),
                nfs::OriginalAt<Through>(0x00762bc0)(&value, &right));
        }
    }
    return bad;
}

int CapCase() {
    using Fn3 = float(float, float, float);
    using Fn4 = float(float, float, float, float);
    int bad = 0;
    for (unsigned a = 0; a < kCount; ++a) {
        for (unsigned b = 0; b < kCount; ++b) {
            const float left = Seed(a);
            const float right = Seed(b);
            const float third = Seed(a + b + 3);
            const float fourth = Seed(a + b + 7);
            char what[80];
            snprintf(what, sizeof what, "%08x %08x %08x",
                     __builtin_bit_cast(unsigned, left),
                     __builtin_bit_cast(unsigned, right),
                     __builtin_bit_cast(unsigned, third));
            bad += SameFloat(
                what, 0x004693c0,
                nfs::math::LargerThenCapped(left, right, third),
                nfs::OriginalAt<Fn3>(0x004693c0)(left, right, third));
            bad += SameFloat(
                what, 0x004b7b00,
                nfs::math::ClampToMargin(left, right, third),
                nfs::OriginalAt<Fn3>(0x004b7b00)(left, right, third));
            bad += SameFloat(
                what, 0x004b7ac0,
                nfs::math::ClampToMargins(left, right, third, fourth),
                nfs::OriginalAt<Fn4>(0x004b7ac0)(left, right, third, fourth));
        }
    }
    return bad;
}

// --- «в пределах» ----------------------------------------------------------

int MarginCase() {
    using Fn = bool(float, float, float);
    using Std = int NFS_STDCALL(float, float, float);
    using Fixed = bool(float, float);
    int bad = 0;
    for (unsigned a = 0; a < kCount; ++a) {
        for (unsigned b = 0; b < kCount; ++b) {
            const float centre = Seed(a);
            const float value = Seed(b);
            const float margin = Seed(a + b + 5);
            char what[80];
            snprintf(what, sizeof what, "%08x %08x %08x",
                     __builtin_bit_cast(unsigned, centre),
                     __builtin_bit_cast(unsigned, value),
                     __builtin_bit_cast(unsigned, margin));
            bad += SameInt(what, 0x005b10f0,
                           nfs::math::WithinMargin(centre, value, margin),
                           nfs::OriginalAt<Fn>(0x005b10f0)(centre, value,
                                                           margin));
            bad += SameInt(
                what, 0x0078e790,
                nfs::math::StrictlyWithinMargin(centre, value, margin),
                nfs::OriginalAt<Std>(0x0078e790)(centre, value, margin));
            bad += SameInt(
                what, 0x0056fc80,
                nfs::math::WithinFixedMargin<0x89f704u>(centre, value),
                nfs::OriginalAt<Fixed>(0x0056fc80)(centre, value));
        }
    }
    return bad;
}

// --- интерполяции и многочлен ----------------------------------------------

int LerpCase() {
    using Fn3 = float(float, float, float);
    using Through = void(float*, float, const float*, const float*);
    using Bias = void(float, float, float, const float*, float*);
    using Negated = long double NFS_STDCALL(float, float, float);
    int bad = 0;
    for (unsigned a = 0; a < kCount; ++a) {
        const float from = Seed(a);
        const float to = Seed(a + 5);
        const float amount = Seed(a + 9);
        const float bias = Seed(a + 2);
        char what[80];
        snprintf(what, sizeof what, "%08x %08x %08x",
                 __builtin_bit_cast(unsigned, from),
                 __builtin_bit_cast(unsigned, to),
                 __builtin_bit_cast(unsigned, amount));

        bad += SameFloat(what, 0x006e8f30,
                         nfs::math::LerpTowards(from, to, amount),
                         nfs::OriginalAt<Fn3>(0x006e8f30)(from, to, amount));

        float ours = 0.0f;
        float theirs = 0.0f;
        nfs::math::LerpThroughPointers(&ours, amount, &from, &to);
        nfs::OriginalAt<Through>(0x00768ec0)(&theirs, amount, &from, &to);
        bad += SameFloat(what, 0x00768ec0, ours, theirs);

        ours = 0.0f;
        theirs = 0.0f;
        nfs::math::LerpWithBias(from, to, amount, &bias, &ours);
        nfs::OriginalAt<Bias>(0x005aeb40)(from, to, amount, &bias, &theirs);
        bad += SameFloat(what, 0x005aeb40, ours, theirs);

        // Ответ снимается во всю ширину: 0x00568ec0 кончается на `fchs`
        // сразу за `fadd`, то есть в st(0) остаётся неокруглённое значение.
        bad += SameWide(
            what, 0x00568ec0,
            nfs::math::NegatedBiasedLerp<0x895084u, 0x8916ccu>(amount, from,
                                                               to),
            nfs::OriginalAt<Negated>(0x00568ec0)(amount, from, to));
    }
    return bad;
}

int CubicCase() {
    using Fn = float(float, float, float, float, float);
    int bad = 0;
    for (unsigned a = 0; a < kCount; ++a) {
        const float t = Seed(a);
        const float c0 = Seed(a + 1);
        const float c1 = Seed(a + 4);
        const float c2 = Seed(a + 7);
        const float c3 = Seed(a + 11);
        char what[48];
        snprintf(what, sizeof what, "t=%08x", __builtin_bit_cast(unsigned, t));
        bad += SameFloat(what, 0x00762360,
                         nfs::math::CubicHorner(t, c0, c1, c2, c3),
                         nfs::OriginalAt<Fn>(0x00762360)(t, c0, c1, c2, c3));
    }
    return bad;
}

// --- распаковка и прямая ---------------------------------------------------

int ExpandCase() {
    using Byte = float NFS_STDCALL(const float*, unsigned char);
    using Short = float NFS_STDCALL(const float*, unsigned short);
    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        const float table[2] = {Seed(seed), Seed(seed + 6)};
        static const unsigned kBytes[] = {0u, 1u, 127u, 128u, 255u};
        for (unsigned value : kBytes) {
            char what[48];
            snprintf(what, sizeof what, "набор %u, байт %u", seed, value);
            bad += SameFloat(
                what, 0x00494f80,
                nfs::math::ExpandByte(table,
                                      static_cast<unsigned char>(value)),
                nfs::OriginalAt<Byte>(0x00494f80)(
                    table, static_cast<unsigned char>(value)));
        }
        static const unsigned kShorts[] = {0u, 1u, 32767u, 32768u, 65535u};
        for (unsigned value : kShorts) {
            char what[48];
            snprintf(what, sizeof what, "набор %u, слово %u", seed, value);
            bad += SameFloat(
                what, 0x00494f60,
                nfs::math::ExpandShort(table,
                                       static_cast<unsigned short>(value)),
                nfs::OriginalAt<Short>(0x00494f60)(
                    table, static_cast<unsigned short>(value)));
        }
    }
    return bad;
}

int LineCase() {
    using Fn = void NFS_THISCALL(float*, float, float, float, float);
    int bad = 0;
    for (unsigned a = 0; a < kCount; ++a) {
        float ours[2] = {0.0f, 0.0f};
        float theirs[2] = {0.0f, 0.0f};
        const float x1 = Seed(a);
        const float y1 = Seed(a + 3);
        const float x2 = Seed(a + 8);
        const float y2 = Seed(a + 12);
        nfs::math::MakeLineThroughPoints(ours, x1, y1, x2, y2);
        nfs::OriginalAt<Fn>(0x00653ef0)(theirs, x1, y1, x2, y2);
        char what[80];
        snprintf(what, sizeof what, "(%08x,%08x)-(%08x,%08x)",
                 __builtin_bit_cast(unsigned, x1),
                 __builtin_bit_cast(unsigned, y1),
                 __builtin_bit_cast(unsigned, x2),
                 __builtin_bit_cast(unsigned, y2));
        bad += SameFloat(what, 0x00653ef0, ours[0], theirs[0]);
        bad += SameFloat(what, 0x00653ef0, ours[1], theirs[1]);
    }
    return bad;
}

// Счётчики читаются из образа: у обеих сторон он один и тот же, поэтому
// ответы обязаны совпасть побайтно, каким бы ни было содержимое.
int CountersCase() {
    using Fn = void(float*, float*);
    float ours[2] = {0.0f, 0.0f};
    float theirs[2] = {0.0f, 0.0f};
    nfs::math::ReadBiasedCounters<0x987f54u, 0x894b40u, 0x987f58u, 0x894b38u>(
        ours, ours + 1);
    nfs::OriginalAt<Fn>(0x00515960)(theirs, theirs + 1);
    return SameFloat("первый", 0x00515960, ours[0], theirs[0]) +
           SameFloat("второй", 0x00515960, ours[1], theirs[1]);
}

}  // namespace

NFS_DIFF_CASE(0x00572300, "math::SignedByFlags", SignedByFlagsCase);
NFS_DIFF_CASE(0x004e1020, "math::Floor/CeilingToInt", RoundingCase);
NFS_DIFF_CASE(0x004692f0, "math::Absolute/Larger/Smaller", ChoiceCase);
NFS_DIFF_CASE(0x004b7ac0, "math::ClampToMargin(s)", CapCase);
NFS_DIFF_CASE(0x005b10f0, "math::WithinMargin", MarginCase);
NFS_DIFF_CASE(0x006e8f30, "math::Lerp", LerpCase);
NFS_DIFF_CASE(0x00762360, "math::CubicHorner", CubicCase);
NFS_DIFF_CASE(0x00494f80, "math::ExpandByte/Short", ExpandCase);
NFS_DIFF_CASE(0x00653ef0, "math::MakeLineThroughPoints", LineCase);
NFS_DIFF_CASE(0x00515960, "math::ReadBiasedCounters", CountersCase);

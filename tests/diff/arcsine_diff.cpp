#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "game/math/scalar/fixedangle.h"

// Разборы для двух углов из src/game/math/scalar/arcsine.cpp: арксинус
// 0x0045DD10 и арктангенс двух чисел 0x004628B0, который его зовёт.
//
// Сравнивается ВСЁ слово eax, а не шестнадцать бит угла. Вызывающие оригинала
// читают его целиком (`sub ecx,eax` на 0x004623C5, `mov [esp+0x1c],eax` на
// 0x00462956), а у арксинуса на положительной ветви старшая половина — это
// остаток второго усечения, `mov ax,cx` её не трогает. Короткий ответ
// подмены терял 0xC000 и 0x10000; сравнение одного `ax` этого не видело.

namespace nfs::math {
int ArcSine_45dd10(float sine);
}  // namespace nfs::math

namespace nfs::dead {
int ArcTangent2_4628b0(float across, float up);
}  // namespace nfs::dead

namespace {

float FromBits(unsigned bits) {
    float out;
    memcpy(&out, &bits, sizeof(out));
    return out;
}

// Особые значения и неудобные десятичные доли: границы ±1, знаковый ноль,
// не-число, бесконечности, денормаль и точки, где таблица меняет уровень.
const float kSines[] = {
    0.0f, -0.0f, 1.0f, -1.0f, 1.0000001f, -1.0000001f, 0.5f, -0.5f,
    0.1f, -0.1f, 0.3f, -0.7f, 0.99f, -0.99f, 0.999f, 0.9999f, -0.99999f,
    0.70710677f, -0.70710677f, 0.8660254f, 0.2f, 0.33333334f, -0.6f,
    1e-6f, -1e-6f, 1e-38f, 0.49999997f, 0.75f, 0.875f, 0.9375f, 0.96875f,
    0.984375f, 0.9921875f, 2.0f, -3.5f,
};

int ArcSineCase() {
    using Fn = int(float);
    int bad = 0;
    unsigned label = 0;
    char name[64];
    const unsigned specials[] = {0x7fc00000u, 0xffc00000u, 0x7f800000u,
                                 0xff800000u, 0x00000001u, 0x80000001u};
    float inputs[sizeof(kSines) / sizeof(kSines[0]) + 6];
    unsigned count = 0;
    for (float v : kSines) {
        inputs[count++] = v;
    }
    for (unsigned bits : specials) {
        inputs[count++] = FromBits(bits);
    }
    for (unsigned k = 0; k < count; ++k) {
        const int ours = ::nfs::math::ArcSine_45dd10(inputs[k]);
        const int theirs = ::nfs::OriginalAt<Fn>(0x0045dd10u)(inputs[k]);
        snprintf(name, sizeof(name), "ArcSine[%u]", label++);
        bad += ::nfs::diff::CompareWords(name, &ours, &theirs, 4);
    }
    // Мелкий шаг по всему отрезку: каждый уровень и каждая шестнадцатая.
    for (int k = -2100; k <= 2100; ++k) {
        const float sine = static_cast<float>(k) * 0.00047619f;
        const int ours = ::nfs::math::ArcSine_45dd10(sine);
        const int theirs = ::nfs::OriginalAt<Fn>(0x0045dd10u)(sine);
        snprintf(name, sizeof(name), "ArcSine[%u]", label++);
        bad += ::nfs::diff::CompareWords(name, &ours, &theirs, 4);
    }
    return bad;
}

int ArcTangent2Case() {
    using Fn = int(float, float);
    const float values[] = {0.0f, -0.0f, 1.0f, -1.0f, 0.3f, -0.7f, 2.5f,
                            -13.1f, 1e-5f, -1e-5f, 1e-3f, 100.0f, -0.1f,
                            FromBits(0x7fc00000u), FromBits(0x7f800000u)};
    int bad = 0;
    unsigned label = 0;
    char name[64];
    for (float across : values) {
        for (float up : values) {
            const int ours =
                ::nfs::dead::ArcTangent2_4628b0(across, up);
            const int theirs =
                ::nfs::OriginalAt<Fn>(0x004628b0u)(across, up);
            snprintf(name, sizeof(name), "ArcTangent2[%u]", label++);
            bad += ::nfs::diff::CompareWords(name, &ours, &theirs, 4);
        }
    }
    return bad;
}

// Integer witnesses for adjacent WORD samples, threshold neighbours, all
// quadrants and the wide product in FixATan2. INT_MIN is excluded from the
// direct lookup; (0, INT_MIN) would forward that unsafe lookup too. The
// explicit INT_MIN pairs below either take the gate or have a safe ratio.
const int kFixedMagnitudes[] = {
    0x0, 0x1, 0x7ff, 0x800, 0x801, 0xfff,
    0x1000, 0x1001, 0x3f7ff, 0x3f800, 0x3ffff, 0x40000,
    0x40001, 0x43fff, 0x44000, 0x44001, 0x1fbfff, 0x1fc000,
    0x1fffff, 0x200000, 0x200001, 0x2000ff, 0x200100, 0x7fffff,
    0x800000, 0xfffffe, 0xffffff, 0x1000000, 0x1000001, 0x7fffffff,
};
const int kFixedPairs[][2] = {
    {0, 0}, {0, 1}, {1, 0},
    {1, 1}, {1, 4}, {1, 5},
    {1, 31}, {1, 32}, {1, 33},
    {1, 255}, {1, 256}, {1, 257},
    {1, 16383}, {1, 16384}, {1, 16385},
    {2, 32767}, {2, 32768}, {2, 32769},
    {65536, 262144}, {65536, 262153}, {65536, 65536},
    {65536, 131072}, {131071, 2147483647}, {131072, 2147483647},
    {2147483647, 2147483647},
};
const int kFixedSafeEdges[][2] = {
    {(-2147483647 - 1), 0},
    {(-2147483647 - 1), 1},
    {(-2147483647 - 1), -1},
    {(-2147483647 - 1), (-2147483647 - 1)},
    {1, (-2147483647 - 1)},
    {2, (-2147483647 - 1)},
    {32768, (-2147483647 - 1)},
    {65536, (-2147483647 - 1)},
    {2147483647, (-2147483647 - 1)},
};

int FixedATanCase() {
    using Fn = int(int);
    int bad = 0;
    char name[96];
    for (int magnitude : kFixedMagnitudes) {
        for (unsigned sign = 0; sign < 2; ++sign) {
            const int argument = sign ? -magnitude : magnitude;
            const int ours = ::nfs::math::bFixATan(argument);
            const int theirs = ::nfs::OriginalAt<Fn>(0x0045e030u)(argument);
            snprintf(name, sizeof name, "bFixATan raw %08x", static_cast<unsigned>(argument));
            bad += ::nfs::diff::CompareWords(name, &ours, &theirs, 4);
        }
    }
    return bad;
}

int FixedATan2Case() {
    using Fn = int(int, int);
    int bad = 0;
    char name[96];
    auto compare = [&](int y, int x) {
        const int ours = ::nfs::math::FixATan2_45e0d0(y, x);
        const int theirs = ::nfs::OriginalAt<Fn>(0x0045e0d0u)(y, x);
        snprintf(name, sizeof name, "FixATan2 raw %08x %08x",
                 static_cast<unsigned>(y), static_cast<unsigned>(x));
        return ::nfs::diff::CompareWords(name, &ours, &theirs, 4);
    };
    for (const auto& pair : kFixedPairs) {
        for (unsigned sy = 0; sy < 2; ++sy) {
            for (unsigned sx = 0; sx < 2; ++sx) {
                bad += compare(sy ? -pair[0] : pair[0], sx ? -pair[1] : pair[1]);
            }
        }
    }
    for (const auto& pair : kFixedSafeEdges) { bad += compare(pair[0], pair[1]); }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x0045dd10, "ArcSine", ArcSineCase);
NFS_DIFF_CASE(0x004628b0, "ArcTangent2", ArcTangent2Case);

NFS_DIFF_CASE(0x0045e030, "bFixATan integer boundaries", FixedATanCase);
NFS_DIFF_CASE(0x0045e0d0, "FixATan2 integer boundaries", FixedATan2Case);

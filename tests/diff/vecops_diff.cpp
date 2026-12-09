#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"
#include "game/math/vectors/spanvector.h"
#include "twin.h"

// Разборы для src/game/math/vectors/vecops.cpp.
//
// Здесь у одной нашей реализации по многу адресов оригинала — восемь у Dot3,
// двадцать два у ConstantZero. Утверждение «во всех этих местах лежит одно и
// то же» ниоткуда не следует: оно сделано чтением, и цена ошибки — подмена,
// поставленная не на ту функцию. Поэтому проверяется КАЖДЫЙ адрес, а не один
// на семейство.

namespace nfs::math {

float Dot3(const float* left, const float* right);
float Dot4(const float* left, const float* right);
const float* Multiply3(const float* left, const float* right, float* result);
float* MakeScaleMatrix(float* result, float x, unsigned y, unsigned z);
void* NFS_THISCALL InitStepRange(void* self, unsigned tag, int count,
                                 float first, float last);
float ConstantZero();

}  // namespace nfs::math

namespace {

const float kInteresting[] = {1.0f,   -1.0f,      0.0f, -0.0f,
                              0.5f,   -1234.5f,   1e30f, 1e-30f,
                              __builtin_nanf(""), __builtin_inff()};
constexpr unsigned kCount = sizeof kInteresting / sizeof kInteresting[0];

void Fill(float* out, unsigned count, unsigned seed) {
    for (unsigned index = 0; index < count; ++index) {
        out[index] = kInteresting[(seed + index * 3) % kCount];
    }
}

// Сравнение ответа-числа: побайтно, потому что -0.0 и 0.0 равны как числа и
// различны как ответы, а того, которого нет, не равно даже себе.
int Same(const char* what, unsigned address, float ours, float theirs) {
    if (memcmp(&ours, &theirs, sizeof ours) == 0) { return 0; }
    printf("    0x%08x %s: оригинал %08x, наша %08x\n", address, what,
           __builtin_bit_cast(unsigned, theirs),
           __builtin_bit_cast(unsigned, ours));
    return 1;
}

const unsigned kDot3[] = {
    0x004695a0, 0x00486550, 0x00486820, 0x0048d9d0,
    0x004d1da0, 0x005c6460, 0x006bca20, 0x006bcac0,
};

int Dot3Case() {
    using Fn = float(const float*, const float*);
    int bad = 0;
    for (unsigned address : kDot3) {
        for (unsigned seed = 0; seed < kCount; ++seed) {
            float left[3];
            float right[3];
            Fill(left, 3, seed);
            Fill(right, 3, seed + 4);
            char what[32];
            snprintf(what, sizeof what, "набор %u", seed);
            bad += Same(what, address,
                        nfs::math::Dot3(left, right),
                        nfs::OriginalAt<Fn>(address)(left, right));
        }
    }
    return bad;
}

const unsigned kDot4[] = {
    0x0045c890, 0x00486520, 0x004867f0, 0x005ad300,
};

int Dot4Case() {
    using Fn = float(const float*, const float*);
    int bad = 0;
    for (unsigned address : kDot4) {
        for (unsigned seed = 0; seed < kCount; ++seed) {
            float left[4];
            float right[4];
            Fill(left, 4, seed);
            Fill(right, 4, seed + 4);
            char what[32];
            snprintf(what, sizeof what, "набор %u", seed);
            bad += Same(what, address,
                        nfs::math::Dot4(left, right),
                        nfs::OriginalAt<Fn>(address)(left, right));
        }
    }
    return bad;
}

const unsigned kLength3[] = {
    0x00402240, 0x00466880, 0x004694d0, 0x0048d9a0, 0x005c5e90,
    0x006bc9f0,
};

const unsigned kLength4[] = {
    0x0045c8c0, 0x0045f110, 0x005b3a40,
};

int LengthCase() {
    int bad = 0;
    // Сравнить десять значащих байт ST0, без общего float-округления.
    using Length3Fn = decltype(::nfs::math::Length3);
    unsigned short savedControl;
    asm volatile("fnstcw %0" : "=m"(savedControl));
    const unsigned rawCases[][3] = {
        {0, 0, 0}, {0x80000000u, 0, 0x80000000u},
        {0x3f800000u, 0x3f800000u, 0x3f800000u},
        {0x3dcccccdu, 0x3eaaaaabu, 0x3f19999au},
        {0x00000001u, 0x007fffffu, 0x00800000u},
        {0x7f7fffffu, 0x3f800000u, 0xff7fffffu},
        {0x7149f2cau, 0x0da24260u, 0x3f800001u},
        {0x7f800000u, 0, 0}, {0, 0xff800000u, 0},
        {0x7fc00001u, 0x3f800000u, 0x7fc12345u},
        {0x7f800001u, 0x3f800000u, 0},
        {0, 0xff800123u, 0x3f800000u},
        {0x3f800000u, 0, 0x7f800001u},
    };
    const unsigned precision[] = {0u, 2u, 3u};
    unsigned label = 0;
    for (unsigned address : kLength3) {
        for (unsigned pc : precision) {
            for (unsigned rc = 0; rc < 4; ++rc) {
                const unsigned short control = static_cast<unsigned short>(
                    (savedControl & ~0x0f00u) | 0x003fu | (pc << 8) | (rc << 10));
                for (unsigned seed = 0; seed < kCount + sizeof rawCases / sizeof rawCases[0]; ++seed) {
                    float value[3];
                    if (seed < kCount) {
                        Fill(value, 3, seed);
                    } else {
                        memcpy(value, rawCases[seed - kCount], sizeof value);
                    }
                    // Один CW для обеих сторон, очистка предыдущих masked exceptions.
                    asm volatile("fnclex\n\tfldcw %0" : : "m"(control) : "memory");
                    const long double ours = ::nfs::math::Length3(value);
                    asm volatile("fnclex\n\tfldcw %0" : : "m"(control) : "memory");
                    const long double theirs = ::nfs::OriginalAt<Length3Fn>(address)(value);
                    char what[80];
                    snprintf(what, sizeof what, "Length3 0x%08x PC%u RC%u набор%u", address, pc, rc, seed);
                    bad += ::nfs::diff::CompareWideOne(what, label++, ours, theirs);
                }
            }
        }
    }
    using Length4Fn = decltype(::nfs::math::Length4);
    const unsigned rawCases4[][4] = {
        {0, 0, 0, 0}, {0x80000000u, 0, 0x80000000u, 0},
        {0x3f800000u, 0x3f800000u, 0x3f800000u, 0x3f800000u},
        {0x3dcccccdu, 0x3eaaaaabu, 0x3f19999au, 0x3f800001u},
        {0x00000001u, 0x007fffffu, 0x00800000u, 0x00000002u},
        {0x7f7fffffu, 0x3f800000u, 0xff7fffffu, 0x3dcccccdu},
        {0x7149f2cau, 0x0da24260u, 0x3f800001u, 0x3eaaaaabu},
        {0x7f800000u, 0, 0, 0}, {0, 0xff800000u, 0, 0},
        {0x7fc00001u, 0x3f800000u, 0x7fc12345u, 0xffc22222u},
        {0x7f800001u, 0x3f800000u, 0, 0},
        {0, 0xff800123u, 0x3f800000u, 0},
        {0x3f800000u, 0, 0, 0x7f800001u},
    };
    for (unsigned address : kLength4) {
        for (unsigned pc : precision) {
            for (unsigned rc = 0; rc < 4; ++rc) {
                const unsigned short control = static_cast<unsigned short>(
                    (savedControl & ~0x0f00u) | 0x003fu | (pc << 8) | (rc << 10));
                for (unsigned seed = 0; seed < kCount + sizeof rawCases4 / sizeof rawCases4[0]; ++seed) {
                    float value[4];
                    if (seed < kCount) {
                        Fill(value, 4, seed);
                    } else {
                        memcpy(value, rawCases4[seed - kCount], sizeof value);
                    }
                    asm volatile("fnclex\n\tfldcw %0" : : "m"(control) : "memory");
                    const long double ours = ::nfs::math::Length4(value);
                    asm volatile("fnclex\n\tfldcw %0" : : "m"(control) : "memory");
                    const long double theirs = ::nfs::OriginalAt<Length4Fn>(address)(value);
                    char what[80];
                    snprintf(what, sizeof what, "Length4 0x%08x PC%u RC%u набор%u", address, pc, rc, seed);
                    bad += ::nfs::diff::CompareWideOne(what, label++, ours, theirs);
                }
            }
        }
    }
    asm volatile("fnclex\n\tfldcw %0" : : "m"(savedControl) : "memory");
    return bad;
}

const unsigned kMultiply3[] = {
    0x004865a0, 0x00486900, 0x00762120, 0x007622a0,
};

int Multiply3Case() {
    using Fn = const float*(const float*, const float*, float*);
    int bad = 0;
    for (unsigned address : kMultiply3) {
        for (unsigned seed = 0; seed < kCount; ++seed) {
            float left[3];
            float right[3];
            float ours[3];
            float theirs[3];
            Fill(left, 3, seed);
            Fill(right, 3, seed + 5);
            memset(ours, 0, sizeof ours);
            memset(theirs, 0, sizeof theirs);

            const float* theirsBack =
                nfs::OriginalAt<Fn>(address)(left, right, theirs);
            const float* oursBack = nfs::math::Multiply3(left, right, ours);

            char what[48];
            snprintf(what, sizeof what, "0x%08x, набор %u", address, seed);
            bad += nfs::diff::CompareFloats(what, ours, theirs, 3);
            if ((oursBack == left) != (theirsBack == left)) {
                printf("    0x%08x, набор %u: возвращён не тот аргумент\n",
                       address, seed);
                ++bad;
            }
        }
    }
    return bad;
}

const unsigned kMakeScaleMatrix[] = {
    0x00486770, 0x00486840, 0x005c8790,
};

int MakeScaleMatrixCase() {
    using Fn = float*(float*, float, unsigned, unsigned);
    int bad = 0;
    for (unsigned address : kMakeScaleMatrix) {
        for (unsigned seed = 0; seed < kCount; ++seed) {
            float ours[16];
            float theirs[16];
            // Заполняется мусором, а не нулями: функция обязана записать все
            // шестнадцать полей, и на нулях пропущенное поле не видно.
            Fill(ours, 16, seed + 1);
            memcpy(theirs, ours, sizeof ours);

            const float x = kInteresting[seed];
            const unsigned y = __builtin_bit_cast(unsigned,
                                                  kInteresting[(seed + 3) % kCount]);
            const unsigned z = __builtin_bit_cast(unsigned,
                                                  kInteresting[(seed + 6) % kCount]);

            float* const theirsBack =
                nfs::OriginalAt<Fn>(address)(theirs, x, y, z);
            float* const oursBack = nfs::math::MakeScaleMatrix(ours, x, y, z);

            char what[48];
            snprintf(what, sizeof what, "0x%08x, набор %u", address, seed);
            bad += nfs::diff::CompareWords(what, ours, theirs, sizeof ours);
            if ((oursBack == ours) != (theirsBack == theirs)) {
                printf("    0x%08x, набор %u: возвращён не тот аргумент\n",
                       address, seed);
                ++bad;
            }
        }
    }
    return bad;
}

const unsigned kInitStepRange[] = {
    0x0047b5d0, 0x0047b670, 0x0047b6b0, 0x0047b6f0,
    0x0047b730,
};

int InitStepRangeCase() {
    using Fn = void* NFS_THISCALL(void*, unsigned, int, float, float);
    int bad = 0;
    for (unsigned address : kInitStepRange) {
        for (unsigned seed = 0; seed < kCount; ++seed) {
            // Счёт в единицу — деление на ноль; оригинал от него не
            // защищается, и мы обязаны не защищаться так же.
            const int counts[] = {1, 2, 7, 0, -3};
            for (int count : counts) {
                unsigned ours[8];
                unsigned theirs[8];
                memset(ours, 0xcd, sizeof ours);
                memcpy(theirs, ours, sizeof ours);

                const float first = kInteresting[seed];
                const float last = kInteresting[(seed + 5) % kCount];

                void* const theirsBack = nfs::OriginalAt<Fn>(address)(
                    theirs, 0xa5a5a5a5u, count, first, last);
                void* const oursBack = nfs::math::InitStepRange(
                    ours, 0xa5a5a5a5u, count, first, last);

                char what[64];
                snprintf(what, sizeof what, "0x%08x, набор %u, счёт %d",
                         address, seed, count);
                bad += nfs::diff::CompareWords(what, ours, theirs, sizeof ours);
                if ((oursBack == ours) != (theirsBack == theirs)) {
                    printf("    %s: возвращён не тот аргумент\n", what);
                    ++bad;
                }
            }
        }
    }
    return bad;
}

const unsigned kConstantZero[] = {
    0x0046eb50, 0x0046eb60, 0x0046ec70, 0x006272e0,
    0x00649ee0, 0x0064cf90, 0x00667420, 0x00667430,
    0x0066a450, 0x006a1100, 0x006a1eb0, 0x006a1ee0,
    0x006a2bb0, 0x006a2be0, 0x006a2c60, 0x006a2c70,
    0x006a2c80, 0x006ad4b0, 0x006cb330, 0x006cb340,
    0x006ef3b0, 0x00766090,
};

int ConstantZeroCase() {
    using Fn = float();
    int bad = 0;
    for (unsigned address : kConstantZero) {
        bad += Same("значение", address, nfs::math::ConstantZero(),
                    nfs::OriginalAt<Fn>(address)());
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x004695a0, "Dot3 (8 адресов)", Dot3Case);
NFS_DIFF_CASE(0x0045c890, "Dot4 (4 адреса)", Dot4Case);
NFS_DIFF_CASE(0x00466880, "Length3/4 (9 адресов)", LengthCase);
NFS_DIFF_CASE(0x004865a0, "Multiply3 (4 адреса)", Multiply3Case);
NFS_DIFF_CASE(0x00486770, "MakeScaleMatrix (3 адреса)", MakeScaleMatrixCase);
NFS_DIFF_CASE(0x0047b5d0, "InitStepRange (5 адресов)", InitStepRangeCase);
NFS_DIFF_CASE(0x0046eb50, "ConstantZero (22 адреса)", ConstantZeroCase);

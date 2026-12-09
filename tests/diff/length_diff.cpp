#include <stdio.h>
#include <string.h>

#include "case.h"
#include "core/original.h"

// Разборы для функций, считающих длину, из scalar.cpp, vecsmall.cpp и
// vecmid.cpp. Все они сводят три-четыре произведения в одну сумму и берут из
// неё корень, и все до одной передавали эту сумму через параметр `float` —
// то самое место, где терялась ширина у Length3 и OpenRecordWindow.
//
// Шаблонных подмен здесь нет намеренно: их определения лежат в своих
// единицах трансляции, и объявления тут не хватило бы для инстанцирования.

namespace nfs::math {

unsigned Length2Bits(float x, float y);
unsigned Length3Bits(float x, float y, float z);
float NFS_THISCALL Length2Own(void* self);
float Distance2(const float* a, const float* b);
float NFS_THISCALL Normalize2Own(float* self);
void AxisAngleToQuaternion(const float* axis, float angle, float* result);
float Distance4(const float* left, const float* right);
float NFS_THISCALL DistanceToStoredPoint(void* self, const float* point);
void ScaleToFourth(const float* source, float* result);
void NormaliseInto(const float* source, float* result);

}  // namespace nfs::math

namespace {

// Величины подобраны так, чтобы через каждую функцию прошло и обычное, и
// то, что переполняет float, но не переполняет стек x87, и то, чего нет.
const float kInteresting[] = {3.0f,  -4.0f,     0.0f,  -0.0f,
                              0.5f,  -1234.5f,  1e30f, 1e-30f,
                              __builtin_nanf(""), __builtin_inff()};
constexpr unsigned kCount = sizeof kInteresting / sizeof kInteresting[0];

float Pick(unsigned seed, unsigned step) {
    return kInteresting[(seed + step * 3) % kCount];
}

void Fill(float* out, unsigned count, unsigned seed) {
    for (unsigned index = 0; index < count; ++index) {
        out[index] = Pick(seed, index);
    }
}

int Same(const char* what, float ours, float theirs) {
    if (memcmp(&ours, &theirs, sizeof ours) == 0) { return 0; }
    printf("    %s: оригинал %08x, наша %08x\n", what,
           __builtin_bit_cast(unsigned, theirs),
           __builtin_bit_cast(unsigned, ours));
    return 1;
}

int LengthBitsCase() {
    using Two = unsigned(float, float);
    using Three = unsigned(float, float, float);
    Two* const twoOriginal = nfs::OriginalAt<Two>(0x005ccfd0);
    Three* const threeOriginal = nfs::OriginalAt<Three>(0x005ccff0);

    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        const float x = Pick(seed, 0);
        const float y = Pick(seed, 1);
        const float z = Pick(seed, 2);

        const unsigned twoTheirs = twoOriginal(x, y);
        const unsigned twoOurs = nfs::math::Length2Bits(x, y);
        if (twoOurs != twoTheirs) {
            printf("    два, набор %u: оригинал %08x, наша %08x\n", seed,
                   twoTheirs, twoOurs);
            ++bad;
        }

        const unsigned threeTheirs = threeOriginal(x, y, z);
        const unsigned threeOurs = nfs::math::Length3Bits(x, y, z);
        if (threeOurs != threeTheirs) {
            printf("    три, набор %u: оригинал %08x, наша %08x\n", seed,
                   threeTheirs, threeOurs);
            ++bad;
        }
    }
    return bad;
}

int Length2OwnCase() {
    using Fn = float NFS_THISCALL(void*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005b39d0);

    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        float self[4];
        Fill(self, 4, seed);
        char what[32];
        snprintf(what, sizeof what, "набор %u", seed);
        bad += Same(what, nfs::math::Length2Own(self), original(self));
    }
    return bad;
}

int Distance2Case() {
    using Fn = float(const float*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0050d490);

    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        float a[4];
        float b[4];
        Fill(a, 4, seed);
        Fill(b, 4, seed + 4);
        char what[32];
        snprintf(what, sizeof what, "набор %u", seed);
        bad += Same(what, nfs::math::Distance2(a, b), original(a, b));
    }
    return bad;
}

int Normalize2OwnCase() {
    using Fn = float NFS_THISCALL(float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x005b39f0);

    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        float ours[4];
        float theirs[4];
        Fill(ours, 4, seed);
        memcpy(theirs, ours, sizeof ours);

        const float theirsBack = original(theirs);
        const float oursBack = nfs::math::Normalize2Own(ours);

        char what[48];
        snprintf(what, sizeof what, "набор %u, ответ", seed);
        bad += Same(what, oursBack, theirsBack);
        snprintf(what, sizeof what, "набор %u", seed);
        bad += nfs::diff::CompareFloats(what, ours, theirs, 4);
    }
    return bad;
}

int AxisAngleToQuaternionCase() {
    using Fn = void(const float*, float, float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0048dc20);

    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        float axis[4];
        float ours[4];
        float theirs[4];
        Fill(axis, 4, seed);
        memset(ours, 0, sizeof ours);
        memset(theirs, 0, sizeof theirs);

        const float angle = Pick(seed, 5);
        original(axis, angle, theirs);
        nfs::math::AxisAngleToQuaternion(axis, angle, ours);

        char what[32];
        snprintf(what, sizeof what, "набор %u", seed);
        bad += nfs::diff::CompareFloats(what, ours, theirs, 4);
    }
    return bad;
}

int Distance4Case() {
    using Fn = float(const float*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x0045f380);

    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        float left[4];
        float right[4];
        Fill(left, 4, seed);
        Fill(right, 4, seed + 6);
        char what[32];
        snprintf(what, sizeof what, "набор %u", seed);
        bad += Same(what, nfs::math::Distance4(left, right),
                    original(left, right));
    }
    return bad;
}

int DistanceToStoredPointCase() {
    using Fn = float NFS_THISCALL(void*, const float*);
    Fn* const original = nfs::OriginalAt<Fn>(0x004aab60);

    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        // Объект держит указатель на владельца по +0x1c, а тройка лежит у
        // владельца по +0x40.
        float owner[32];
        unsigned self[16];
        float point[4];
        Fill(owner, 32, seed);
        memset(self, 0, sizeof self);
        self[0x1c / 4] = reinterpret_cast<unsigned>(owner);
        Fill(point, 4, seed + 2);

        char what[32];
        snprintf(what, sizeof what, "набор %u", seed);
        bad += Same(what, nfs::math::DistanceToStoredPoint(self, point),
                    original(self, point));
    }
    return bad;
}

int ScaleToFourthCase() {
    using Fn = void(const float*, float*);
    Fn* const scaleOriginal = nfs::OriginalAt<Fn>(0x005c7280);
    Fn* const normaliseOriginal = nfs::OriginalAt<Fn>(0x0048dac0);

    int bad = 0;
    for (unsigned seed = 0; seed < kCount; ++seed) {
        float source[4];
        float ours[4];
        float theirs[4];
        Fill(source, 4, seed);

        memset(ours, 0, sizeof ours);
        memset(theirs, 0, sizeof theirs);
        scaleOriginal(source, theirs);
        nfs::math::ScaleToFourth(source, ours);
        char what[48];
        snprintf(what, sizeof what, "до четвёртой, набор %u", seed);
        bad += nfs::diff::CompareFloats(what, ours, theirs, 4);

        memset(ours, 0, sizeof ours);
        memset(theirs, 0, sizeof theirs);
        normaliseOriginal(source, theirs);
        nfs::math::NormaliseInto(source, ours);
        snprintf(what, sizeof what, "до единицы, набор %u", seed);
        bad += nfs::diff::CompareFloats(what, ours, theirs, 4);
    }
    return bad;
}

}  // namespace

NFS_DIFF_CASE(0x005ccfd0, "Length2Bits/Length3Bits", LengthBitsCase);
NFS_DIFF_CASE(0x005b39d0, "Length2Own", Length2OwnCase);
NFS_DIFF_CASE(0x0050d490, "Distance2", Distance2Case);
NFS_DIFF_CASE(0x005b39f0, "Normalize2Own", Normalize2OwnCase);
NFS_DIFF_CASE(0x0048dc20, "AxisAngleToQuaternion", AxisAngleToQuaternionCase);
NFS_DIFF_CASE(0x0045f380, "Distance4", Distance4Case);
NFS_DIFF_CASE(0x004aab60, "DistanceToStoredPoint", DistanceToStoredPointCase);
NFS_DIFF_CASE(0x005c7280, "ScaleToFourth/NormaliseInto", ScaleToFourthCase);

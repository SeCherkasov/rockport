#include "game/math/geometry/legacy_geometry.h"
#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/streaming/streamed_member_buckets.h"

// The rest of the ninety-one-to-a-hundred-and-sixty band: the transform loops
// that carry a stride with them, the two range mergers, the normalise that
// reads four components and writes three, the two linear searches over static
// tables, and the eight-tap filter.
//
// Several of these compare against values in the writable image rather than in
// .rdata — tunables the game can change while it runs. They are read through
// the same helper as a constant, because at the point of use the difference
// does not exist.

namespace nfs::math {
namespace {

template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline float Absolute(float value) {
    float result;
    __asm__("fabs" : "=t"(result) : "0"(value));
    return result;
}

inline long double Wide(float value) { return value; }

// The original takes the absolute value in st(0) and never narrows it back
// to a word -- the register keeps the full width the whole way to `ret`.
inline long double AbsoluteWide(float value) {
    long double result;
    __asm__("fabs" : "=t"(result) : "0"(value));
    return result;
}

inline float SquareRoot(float value) {
    float result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

}  // namespace

// A base offset with a shaped term added to it, unless the gate is open and
// the magnitude is small — then the base stands on its own. The shaped term is
// capped, and the cap is a tunable rather than a constant.
long double ShapedOffset(float magnitude, float gate, float position, float scale,
                         float extra) {
    const long double base =
        AbsoluteWide(extra) + Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
    const long double amount = AbsoluteWide(magnitude);
    if (gate > Constant(NFS_AT_INT(data_008F8D44)) &&
        amount < Wide(Constant(NFS_AT_INT(data_008F8D48))) *
                     Constant(NFS_AT_INT(degreeConversionAndChannel))) {
        return base;
    }

    const long double span =
        (Wide(position) - Constant(NFS_AT_INT(bss_009377F4))) /
        (Wide(Constant(NFS_AT_INT(data_008F8D38))) - Constant(NFS_AT_INT(bss_009377F4)));
    const long double shaped =
        span * (Wide(Constant(NFS_AT_INT(data_008F8D40))) - Constant(NFS_AT_INT(bss_009377F8))) +
        Constant(NFS_AT_INT(bss_009377F8));
    long double value = amount * shaped * scale;
    if (value > Constant(NFS_AT_INT(data_008F8D3C))) {
        value = Constant(NFS_AT_INT(data_008F8D3C));
    }
    return base + value;
}

// A point taken into the frame the owner's first record describes: the
// difference from its origin crossed with its axis, then displaced. The three
// components of the cross go out as raw dwords, and only then does the
// displacement go through the register stack.
void NFS_THISCALL CrossIntoFrame(void* self, const float* point,
                                 float* result) {
    const void* const frame = *At<void* const*>(self, 0x18);
    const float d0 = point[0] - At<float>(frame, 0x10);
    const float d1 = point[1] - At<float>(frame, 0x14);
    const float d2 = point[2] - At<float>(frame, 0x18);

    const float r0 = d2 * At<float>(frame, 0x34) - d1 * At<float>(frame, 0x38);
    const float r1 = d0 * At<float>(frame, 0x38) - d2 * At<float>(frame, 0x30);
    const float r2 = d1 * At<float>(frame, 0x30) - d0 * At<float>(frame, 0x34);
    __builtin_memcpy(&result[0], &r0, sizeof r0);
    __builtin_memcpy(&result[1], &r1, sizeof r1);
    __builtin_memcpy(&result[2], &r2, sizeof r2);

    result[0] = result[0] + At<float>(frame, 0x20);
    result[1] = At<float>(frame, 0x24) + result[1];
    result[2] = At<float>(frame, 0x28) + result[2];
}

// One point through the rotation of a four-by-four, with the fourth component
// carried across untouched.


// The step of a timed interpolation. It answers false only when the duration
// is not positive; once the timer runs past the duration it snaps to the end,
// clears the timer and answers true, so the caller sees the last frame before
// it sees the end.
bool NFS_THISCALL AdvanceLerpTimer(void* self, float step) {
    if (At<float>(self, 0x2d0) <= Constant(NFS_AT_INT(sharedFloatZero))) {
        return false;
    }
    const float now = step + At<float>(self, 0x2d4);
    ::nfs::StoreWord<float>(self, 0x2d4, now);
    const float fraction = now / At<float>(self, 0x2d0);
    if (fraction < Constant(NFS_AT_INT(sharedUnitAndBaseInterface))) {
        At<float>(self, 0x2c4) =
            (At<float>(self, 0x2cc) - At<float>(self, 0x2c8)) * fraction +
            At<float>(self, 0x2c8);
        return true;
    }
    const float end = At<float>(self, 0x2cc);
    At<unsigned>(self, 0x2d0) = 0;
    At<float>(self, 0x2c4) = end;
    At<unsigned>(self, 0x2d4) = 0;
    At<float>(self, 0x2c8) = end;
    return true;
}



// A small signed value settled to nothing and the direction it settled from
// recorded. The two tests that clear it are not the same test: which side of
// zero counts as spent depends on which direction the field was moving.
//
// The clearing writes a float and not the raw word the original writes. The
// bytes are the same either way, but the type is not: with `At<unsigned>` the
// store and the read below it go through different types at one address, and
// at -O3 GCC is entitled to keep the value it read before the store. It does:
// the stand caught this answering 2 where the original answers 1.
void NFS_THISCALL SettleSmallValue(void* self) {
    const int direction = At<int>(self, 0x138);
    if (direction == 0) {
        if (At<float>(self, 0xd0) < Constant(NFS_AT_INT(sharedFloatZero))) {
            At<float>(self, 0xd0) = 0.0f;
        }
    } else if (direction == 2) {
        if (At<float>(self, 0xd0) > Constant(NFS_AT_INT(sharedFloatZero))) {
            At<float>(self, 0xd0) = 0.0f;
        }
    }

    const float value = At<float>(self, 0xd0);
    if (value > Constant(NFS_AT_INT(sharedVehicleAndMathEpsilon))) {
        At<int>(self, 0x138) = 0;
        return;
    }
    if (value < Constant(NFS_AT_INT(rdata_008AB23C))) {
        At<int>(self, 0x138) = 2;
        return;
    }
    At<int>(self, 0x138) = 1;
}

// Two ranges merged: the low corner takes the smaller of its own and the
// other's, the high corner the larger. Two components, and a NaN on either
// side leaves the other's value standing.


// Two interpolations under one parameter: four components into the first
// result and three into the second.


// An eight-tap symmetric filter run over a block of samples, the delay line
// kept in the first eight words of the state and the four coefficients after
// it. The taps are paired before they are weighted, which is what makes it
// four multiplies and not eight.
void FilterBlock(void* state, int count, const float* input, float* output) {
    for (int index = 0; index < count; ++index) {
        float accumulated =
            (At<float>(state, 0x1c) + input[index]) * At<float>(state, 0x20);
        accumulated += (At<float>(state, 0x08) + At<float>(state, 0x10)) *
                       At<float>(state, 0x2c);
        accumulated += (At<float>(state, 0x14) + At<float>(state, 0x04)) *
                       At<float>(state, 0x28);
        accumulated += (At<float>(state, 0x00) + At<float>(state, 0x18)) *
                       At<float>(state, 0x24);
        accumulated += At<float>(state, 0x0c) * At<float>(state, 0x30);
        output[index] = accumulated;

        ::nfs::StoreWord<unsigned>(state, 0x1c, At<unsigned>(state, 0x18));
        ::nfs::StoreWord<unsigned>(state, 0x18, At<unsigned>(state, 0x14));
        ::nfs::StoreWord<unsigned>(state, 0x14, At<unsigned>(state, 0x10));
        ::nfs::StoreWord<unsigned>(state, 0x10, At<unsigned>(state, 0x0c));
        ::nfs::StoreWord<unsigned>(state, 0x0c, At<unsigned>(state, 0x08));
        ::nfs::StoreWord<unsigned>(state, 0x08, At<unsigned>(state, 0x04));
        ::nfs::StoreWord<unsigned>(state, 0x04, At<unsigned>(state, 0x00));
        __builtin_memcpy(&At<unsigned>(state, 0x00), &input[index],
                         sizeof(unsigned));
    }
}

// A unit vector out of a four-component one. The length takes all four
// components in and only three come out, so this is not the normalise next
// door with a component dropped: the fourth is part of the answer.


// One point put through a three-by-three of stride twelve and displaced,
// written out as many times as the count says with the destination walking by
// a stride the caller gives. The source is not advanced — the loop writes the
// same point into every slot.


// The first node of an intrusive ring whose sphere holds the point. The
// distances are made positive before they are squared, which changes nothing
// and is what the original does.
void* FindNodeAroundPoint(const float* point, unsigned list) {
    const float x = point[0];
    const float y = point[1];
    const float z = point[2];

    auto* const head = reinterpret_cast<::nfs::world::StreamedLinks*>(
        ::nfs::world::streamed_member_buckets::HeadAddress(list));
    void* node = head->next;
    while (node != head) {
        const float dx = Absolute(x - At<float>(node, 0x58));
        const float dy = Absolute(y - At<float>(node, 0x5c));
        const float dz = Absolute(z - At<float>(node, 0x60));
        const float radius = At<float>(node, 0x64);
        if (radius * radius > dz * dz + dy * dy + dx * dx) {
            return node;
        }
        node = *static_cast<void**>(node);
    }
    return nullptr;
}

// The first entry of a static table of points that lies within a distance of
// the given one, answered as the pointer the parallel table holds for it.
void* FindNearbyEntry(const float* point, float distance) {
    const int count = *reinterpret_cast<const int*>(NFS_AT_INT(data_008EF998));
    for (int index = 0; index < count; ++index) {
        const float* const entry =
            reinterpret_cast<const float*>(NFS_AT_INT(bss_00914560) + index * 0x10);
        const float dx = entry[0] - point[0];
        const float dy = entry[1] - point[1];
        const float dz = entry[2] - point[2];
        if (SquareRoot(dz * dz + dy * dy + dx * dx) < distance) {
            return reinterpret_cast<void* const*>(NFS_AT_INT(bss_009142D0))[index];
        }
    }
    return nullptr;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0068ef10, nfs::math::ShapedOffset);
NFS_DIAGNOSTIC_CODE(0x0068ef10, nfs::math::ShapedOffset);
NFS_BIND_CODE(0x0069a970, nfs::math::CrossIntoFrame);
NFS_DIAGNOSTIC_CODE(0x0069a970, nfs::math::CrossIntoFrame);
NFS_BIND_CODE(0x00466520, nfs::math::RotatePoint);
NFS_DIAGNOSTIC_CODE(0x00466520, nfs::math::RotatePoint);
NFS_BIND_CODE(0x007660a0, nfs::math::AdvanceLerpTimer);
NFS_DIAGNOSTIC_CODE(0x007660a0, nfs::math::AdvanceLerpTimer);
NFS_BIND_CODE(0x0068e2e0, nfs::math::SettleSmallValue);
NFS_DIAGNOSTIC_CODE(0x0068e2e0, nfs::math::SettleSmallValue);
NFS_BIND_CODE(0x0045f960, nfs::math::MergeRange2D);
NFS_DIAGNOSTIC_CODE(0x0045f960, nfs::math::MergeRange2D);
NFS_BIND_CODE(0x00767e70, nfs::math::LerpFourAndThree);
NFS_DIAGNOSTIC_CODE(0x00767e70, nfs::math::LerpFourAndThree);
NFS_BIND_CODE(0x00826476, nfs::math::FilterBlock);
NFS_DIAGNOSTIC_CODE(0x00826476, nfs::math::FilterBlock);
NFS_BIND_CODE(0x0045f590, nfs::math::NormaliseFourIntoThree);
NFS_DIAGNOSTIC_CODE(0x0045f590, nfs::math::NormaliseFourIntoThree);
NFS_BIND_CODE(0x005c63a0, nfs::math::FillTransformedPoints);
NFS_DIAGNOSTIC_CODE(0x005c63a0, nfs::math::FillTransformedPoints);
NFS_BIND_CODE(0x00729eb0, nfs::math::FindNodeAroundPoint);
NFS_DIAGNOSTIC_CODE(0x00729eb0, nfs::math::FindNodeAroundPoint);
NFS_BIND_CODE(0x004b08d0, nfs::math::FindNearbyEntry);
NFS_DIAGNOSTIC_CODE(0x004b08d0, nfs::math::FindNearbyEntry);

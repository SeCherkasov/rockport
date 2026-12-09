#include "game/world/effects/skid_set.h"
#include "game/math/geometry/skidsegment.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::math { void NormaliseThree(float*, const float*); }

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

// fsqrt on what is already on the x87 stack, at the register's own width.
// sqrtl would be a call into a libm that does not exist beside the game, and
// sqrtf would round the intermediate the original keeps at eighty bits.
inline long double SquareRoot(long double value) {
    long double result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}


inline long double Wide(float value) { return value; }

// One `fst`/`fstp` of the original into four bytes. Naming a local `float` is
// not a narrowing at -O3: not over an expression already made of floats, where
// there is nothing to narrow by the language, and not reliably over a wider one
// either. The volatile slot is.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// 0x0045F490. Normalises the second vector into the first; both are three
// floats and it writes exactly twelve bytes. A zero-length input answers
// (1, 0, 0), which is why the caller does not have to guard it.
using NormaliseFn = void(float* destination, const float* source);

// 0x0045FC60. Grows the box (min at +0x60, max at +0x50 as this object keeps
// them) to hold a sphere of the given radius around the point.
using GrowBySphereFn = void(void* low, void* high, const float* point,
                            float radius);

// 0x0045FD30. Folds one box into another.
using MergeBoxFn = void(void* low, void* high, const void* otherLow,
                        const void* otherHigh);

}  // namespace

// Original 0x0072B780: ECX storage, four words including one unread word,
// full signed 0/1 reply, RET 0x10. Wide turn decisions stay in this method.
__attribute__((force_align_arg_pointer))
int NFS_THISCALL SkidSet::AddSegment(void* self, const float* point,
                                         const float* colour, int, float level) {
    auto* const skidSet = static_cast<::nfs::world::SkidSet*>(self);
    float length = 0.0f;
    float direction[3];

    const int existing = skidSet->field_f0;
    if (existing >= 1) {
        const void* const previous =
            static_cast<const unsigned char*>(self) + ((existing + 6) << 4);

        const long double dx =
            static_cast<long double>(point[0]) - At<float>(previous, 0x00u);
        const long double dy =
            static_cast<long double>(point[1]) - At<float>(previous, 0x04u);
        const long double dz =
            static_cast<long double>(point[2]) - At<float>(previous, 0x08u);

        float delta[3];
        delta[0] = static_cast<float>(dx);
        delta[1] = static_cast<float>(dy);
        delta[2] = static_cast<float>(dz);

        // `fstp DWORD PTR [esp+0x1c]` at 0x0072B7EF.
        length = Narrow(SquareRoot(dz * dz + dy * dy + dx * dx));

        ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseThree)(direction, delta);
    }

    const int count = skidSet->field_f0;
    bool merge = false;

    if (count >= 2) {
        const long double dot =
            (static_cast<long double>(direction[1]) * skidSet->field_14 +
             static_cast<long double>(direction[2]) * skidSet->field_18) +
            static_cast<long double>(direction[0]) * skidSet->field_10;
        const long double turn = 1.0f - dot;

        // `fstp DWORD PTR [esp+0x1c]` at 0x0072B832: the sum reaches four
        // bytes before either of the two comparisons below reads it, and both
        // of them read the stored copy. The turn above, by contrast, is
        // compared at stack width -- `fcom` at 0x0072B83A does not pop it, and
        // 0x0072B87E asks the same eighty bits about the second threshold.
        const float carried = Narrow(Wide(length) + skidSet->field_20);

        if (turn > 0.2f) {
            int* const sink = skidSet->field_2c;
            if (sink != nullptr) {
                *sink = 0;
                skidSet->field_2c = nullptr;
            }
            return 0;
        }

        bool tight = carried < 0.25f;
        if (turn < 0.0020000000949949026f) {
            tight = true;
        }

        if (!(carried > 3.0f) && tight) {
            skidSet->field_20 = carried;
            merge = true;
        }
    }

    unsigned char* segment;
    if (merge) {
        segment = static_cast<unsigned char*>(self) + ((count + 6) << 4);
    } else {
        if (count == 8) {
            return 1;
        }

        segment = static_cast<unsigned char*>(self) + ((count + 7) << 4);

        const int appended = count + 1;
        skidSet->field_f0 = appended;
        if (appended >= 2) {
            skidSet->field_10 = direction[0];
            skidSet->field_14 = direction[1];
            skidSet->field_18 = direction[2];
        }
        skidSet->field_20 = length;
    }

    skidSet->PublishSegment(segment, point, colour, length, level);

    return 0;
}

// The first publication call already followed the F32 decision materializations.
void SkidSet::PublishSegment(void* segment, const float* point, const float* colour,
                              const float& length, const float& level) {
    void* const self = this;
    auto* const skidSet = this;
    ::nfs::math::SkidSegment::StorePointAndOffset(
        static_cast<::nfs::math::SkidSegment*>(segment), point, colour);
    At<unsigned char>(segment, 0x0fu) = static_cast<unsigned char>(
        ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(level) * 255.0f));

    unsigned char* const low = static_cast<unsigned char*>(self) + 0x60u;
    unsigned char* const high = static_cast<unsigned char*>(self) + 0x50u;
    ::nfs::CodeAt<GrowBySphereFn>(0x0045fc60u)(low, high, point, length);

    unsigned char* const owner = skidSet->field_24;
    ::nfs::CodeAt<MergeBoxFn>(0x0045fd30u)(owner + 0x30u, owner + 0x40u, low, high);

    // Publish all three original F32 sums before scaling the midpoint.
    volatile float& centerX = skidSet->field_100;
    volatile float& centerY = skidSet->field_104;
    volatile float& centerZ = skidSet->field_108;
    centerX = skidSet->field_50 + skidSet->field_60;
    centerY = skidSet->field_54 + skidSet->field_64;
    centerZ = skidSet->field_58 + skidSet->field_68;

    centerX = centerX * 0.5f;
    centerY = centerY * 0.5f;
    centerZ = centerZ * 0.5f;

}

}  // namespace nfs::world

NFS_BIND_CODE(0x0072b780, nfs::world::SkidSet::AddSegment);
NFS_DIAGNOSTIC_CODE(0x0072b780, nfs::world::SkidSet::AddSegment);

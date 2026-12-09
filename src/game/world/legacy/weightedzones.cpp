#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/legacy/regionquery.h"
#include "game/world/streaming/streamed_member_buckets.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// A tenth slice of the 0x0065A470..0x007661D0 band; the file header of
// band65a470.cpp describes the band and the habits of the original that recur
// across it.
//
// One body: 0x0072A170, which walks a circular list of round zones, weighs
// each one by how far the listener is inside it, blends five fields and three
// byte channels of every zone by those weights, and answers whether the blend
// came out different from the one it answered last time.
//
// Two habits of MSVC 7.1 shape the arithmetic here and are worth naming once,
// because writing the obvious C++ would answer differently in the last bits.
//
// The first is that nothing is rounded until it is stored. `fld` of a float
// field puts eighty bits on the register stack and every `fsub`, `fmul` and
// `fdiv` after it keeps eighty; only `fstp` to a field rounds. So the distance
// is squared, compared, square-rooted and divided at eighty bits, and the
// intermediates below are `long double` for that reason and not for range.
// GCC on i386 evaluates float expressions at eighty bits too, so an
// intermediate spelled `float` would round where the original does not.
//
// The second is `fst` against `fstp`. In the second pass the original stores
// the scaled weight into the zone with `fst`, which rounds a copy into the
// field and leaves the unrounded value on the stack, and then adds that
// unrounded value to the running total. The total is therefore a sum of
// products the fields never held. The third pass reloads the field, so the
// division there does see the rounded value.

namespace nfs::world {
namespace {

// The width the original keeps on the coprocessor stack. A `long double` name
// over an expression built out of floats does not widen it: by type the
// operation is still narrow, and GCC is free to round it when it spills. One
// wide operand per operation is what makes the arithmetic wide, and this is
// how that operand is spelled.
inline long double Wide(float value) { return value; }

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The original's `fsqrt` on the value already on the register stack. Written
// out because a call to the library would round its argument to a float first
// and because the original makes no call there.
inline long double SquareRoot(long double value) {
    long double answer;
    __asm__("fsqrt" : "=t"(answer) : "0"(value));
    return answer;
}


// The tail both paths of the body share.
//
// The packed key always lands in the answer, even when the answer turns out to
// be the same as last time -- the original writes +0x14 before it looks at the
// comparison, not after it. What the three words at 0x00903284 hold is the
// last answer this function published; the reply is 1 when any of the three
// moved and 0 when none did.
//
// The comparison is `fucompp` on the two scalars, so a NaN in either place is
// "not equal" and counts as a move; `==` in C++ answers the same way. The
// original moves the two scalars through integer registers rather than through
// the register stack, which differs only for a signalling NaN -- these two
// fields are a scale and a range read out of the zone data, and neither can
// hold one. Keeping them float on both sides is what keeps this body from
// reading one address through two types.
inline int PublishIfChanged(void* answer, unsigned key) {
    At<unsigned>(answer, 0x14u) = key;

    if (NFS_OBJ(data_0090328C) == key &&
        NFS_OBJ(data_00903288) == At<float>(answer, 0x10u) &&
        NFS_OBJ(data_00903284) == At<float>(answer, 0x0cu)) {
        return 0;
    }

    NFS_OBJ(data_0090328C) = key;
    NFS_OBJ(data_00903288) = At<float>(answer, 0x10u);
    NFS_OBJ(data_00903284) = At<float>(answer, 0x0cu);
    return 1;
}

}  // namespace

// 0x0072A170. Blends the zone list `list` around the listener that `owner`
// carries into the twenty-four byte record `answer`, and answers 1 when the
// blend differs from the one published last time.
//
// The answer record is six words: a three-float vector at +0x00, two scalars
// at +0x0C and +0x10, and a packed key at +0x14. Its only caller passes the
// fixed record at 0x0099434C, asks for list 1, and drops the reply -- it reads
// +0x00 and +0x10 out of the record itself straight afterwards. The reply is
// still handed back rather than declared away: the original writes eax on
// every path, and a second caller reached from elsewhere would read it.
//
// The listener's position is two floats deep in the owner: the pointer at
// +0x40 of `owner` leads to an object whose +0x40 and +0x44 are x and y. The
// third stack argument is popped by `ret 0xC` and never read; its only caller
// passes zero.
//
// The zones live on a circular intrusive list whose head is embedded in the
// array of eight-byte heads at 0x009AA380, one head per list, next at +0x00.
// A zone's fields, as this body reads them:
//
//     +0x4C  three byte channels, at +0x4C, +0x4D and +0x4E; the first is read
//            as a word and masked, the other two as bytes
//     +0x50  scalar that feeds answer +0x0C
//     +0x58  centre x, +0x5C centre y
//     +0x64  outer radius, +0x6C inner radius
//     +0x68  scalar that feeds answer +0x10
//     +0x70  vector that feeds answer +0x00, three floats
//     +0x94  the zone's own multiplier
//     +0x98  the state this call leaves behind: 1 at full strength, 2 on the
//            falloff between the radii, 4 outside
//     +0x9C  the weight, rewritten three times before it is used
//
// Three passes over the list, and they are separate passes because the second
// needs the total the first cannot know yet:
//
//   1. classify. Outside the outer radius the weight is zero and the state 4.
//      Inside the inner radius the weight is one. Between them the weight
//      falls off linearly. The state is 1 exactly when the falloff came out
//      zero, which is inside the inner radius or exactly on it.
//   2. scale each weight by the zone's own multiplier and total them.
//   3. normalise by that total and accumulate.
//
// The first pass also carries a running minimum of the outer radii of the
// zones at full strength, seeded with the 1e7 at 0x00893540. It is dropped
// unread the instant the pass ends -- `fstp st(0)` at 0x0072A347 -- and
// nothing else in the body or in the caller ever sees it, so it is left out
// here. It is the only computation in this function with no effect.
//
// Where the global word at 0x009B0A70 is set, none of that happens: the answer
// is copied wholesale out of the override block at 0x00903190 instead, whose
// two scalars sit in the opposite order to the record's (+0x0C takes
// 0x009031A0 and +0x10 takes 0x0090319C) and whose three channels are packed
// the same way the blended ones are. The original writes +0x0C twice there,
// with the same word both times; it is written once below.
int NFS_THISCALL RegionQuery_CalculateRegionInfo(void* answer, const void* owner,
                                           int list, int) {
    auto* const regionquery = static_cast<RegionQuery*>(answer);
    const void* const listener = At<const void*>(owner, 0x40u);
    const float originX = At<float>(listener, 0x40u);
    const float originY = At<float>(listener, 0x44u);

    if (NFS_OBJ(bss_009B0A70) != 0u) {
        regionquery->field_0 = Global<float>(NFS_AT(data_00903190));
        regionquery->field_4 = Global<float>(NFS_AT(data_00903194));
        regionquery->field_8 = Global<float>(NFS_AT(data_00903198));
        regionquery->field_c = Global<float>(NFS_AT(data_009031A0));
        regionquery->field_10 = Global<float>(NFS_AT(data_0090319C));

        const unsigned overridden =
            ((((Global<unsigned>(NFS_AT(data_009031AC)) << 8) |
               NFS_OBJ(data_009031A8))
              << 8) |
             NFS_OBJ(data_009031A4)) &
            0xffffffu;
        return PublishIfChanged(answer, overridden | 0x80000000u);
    }

    // The head is a place in the array, not an element of it: the list is
    // empty when the first link points back at the head itself.
    void* const head = ::nfs::OpaqueAt(
        streamed_member_buckets::HeadAddress(static_cast<unsigned>(list)));

    regionquery->field_c = 0.0f;
    regionquery->field_10 = 0.0f;
    regionquery->field_0 = 0.0f;
    regionquery->field_4 = 0.0f;
    regionquery->field_8 = 0.0f;

    for (void* zone = At<void*>(head, 0x00u); zone != head;
         zone = At<void*>(zone, 0x00u)) {
        const long double dx = Wide(At<float>(zone, 0x58u)) - originX;
        const long double dy = Wide(At<float>(zone, 0x5cu)) - originY;
        const long double distanceSquared = dy * dy + dx * dx;

        const float outer = At<float>(zone, 0x64u);
        const long double outerSquared =
            static_cast<long double>(outer) * outer;

        // Written as the negation of "inside" because that is the branch the
        // original takes: a distance that compares unordered against the
        // radius lands outside, and `!(a < b)` answers the same way.
        if (!(distanceSquared < outerSquared)) {
            At<unsigned>(zone, 0x98u) = 4u;
            At<float>(zone, 0x9cu) = 0.0f;
            continue;
        }

        const long double distance = SquareRoot(distanceSquared);
        const float inner = At<float>(zone, 0x6cu);

        long double falloff;
        if (distance < inner) {
            falloff = 0.0L;
        } else {
            falloff = (distance - inner) / (outer - inner);
        }

        At<float>(zone, 0x9cu) = static_cast<float>(1.0f - falloff);

        // The state is decided by the falloff and not by the distance, so a
        // zone whose two radii are equal -- the division there is by zero --
        // gets state 2 and a weight that is not a number, exactly as it does
        // in the original.
        if (falloff != 0.0f) {
            At<unsigned>(zone, 0x98u) = 2u;
        } else {
            At<unsigned>(zone, 0x98u) = 1u;
        }
    }

    long double total = 0.0f;
    for (void* zone = At<void*>(head, 0x00u); zone != head;
         zone = At<void*>(zone, 0x00u)) {
        const long double scaled =
            static_cast<long double>(At<float>(zone, 0x94u)) *
            At<float>(zone, 0x9cu);
        At<float>(zone, 0x9cu) = static_cast<float>(scaled);
        total += scaled;
    }

    int channel0 = 0;
    int channel1 = 0;
    int channel2 = 0;

    for (void* zone = At<void*>(head, 0x00u); zone != head;
         zone = At<void*>(zone, 0x00u)) {
        // The test on the total is inside the loop in the original as well,
        // and the total cannot change under it.
        if (total == 0.0f) {
            At<float>(zone, 0x9cu) = 0.0f;
        } else {
            At<float>(zone, 0x9cu) =
                static_cast<float>(At<float>(zone, 0x9cu) / total);
        }

        // Reloaded, so this is the rounded weight and not the eighty-bit one.
        const float weight = At<float>(zone, 0x9cu);
        if (weight == 0.0f) {
            continue;
        }

        regionquery->field_0 =
            At<float>(zone, 0x70u) * weight + regionquery->field_0;
        regionquery->field_4 =
            At<float>(zone, 0x74u) * weight + regionquery->field_4;
        regionquery->field_8 =
            At<float>(zone, 0x78u) * weight + regionquery->field_8;
        regionquery->field_c =
            At<float>(zone, 0x50u) * weight + regionquery->field_c;
        regionquery->field_10 =
            At<float>(zone, 0x68u) * weight + regionquery->field_10;

        // The first channel is read as a word and masked, the other two as
        // bytes; all three then go through a signed `fild` of a word slot.
        // The original guards that `fild` with the unsigned fixup -- a test of
        // the sign and an add of 2^32 from 0x00891214 -- which cannot fire
        // behind a mask of 0xFF, and so is left out here.
        const int raw0 = static_cast<int>(At<unsigned>(zone, 0x4cu) & 0xffu);
        const int raw1 = At<unsigned char>(zone, 0x4du);
        const int raw2 = At<unsigned char>(zone, 0x4eu);

        channel0 += ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(raw0) * weight);
        channel1 += ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(raw1) * weight);
        channel2 += ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(raw2) * weight);
    }

    // The three sums are packed low channel first, and the top of the word is
    // forced on. The or of 0xFFFF8000 before the two shifts of eight leaves
    // 0x80000000 once the high half has fallen off the end, and lets a
    // channel that overflowed its byte spill into the one above it -- which is
    // what the original does, so it is written the same way here.
    const unsigned key =
        ((((static_cast<unsigned>(channel2) | 0xffff8000u) << 8) |
          static_cast<unsigned>(channel1))
         << 8) |
        static_cast<unsigned>(channel0);

    return PublishIfChanged(answer, key);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0072a170, nfs::world::RegionQuery_CalculateRegionInfo);
NFS_DIAGNOSTIC_CODE(0x0072a170, nfs::world::RegionQuery_CalculateRegionInfo);

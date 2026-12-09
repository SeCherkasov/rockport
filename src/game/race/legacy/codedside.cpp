#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/split_scalar_operands.h"
#include "game/race/status/race_publication.h"
#include "game/race/status/race_status.h"
// 0x0047A590. Its only caller is 0x004854A0. Nothing is known about it by
// name, so the name below is read off the body and says only what the body
// does: it answers whether one racer stands on the side of another that the
// other's own code names.
//
// Convention: `sub esp,0x80` with no `this` -- ecx is written from
// 0x0091E000 before it is ever read -- and a bare `ret` at four exits, so
// cdecl with no arguments at all. The answer is a byte in al.
//
// The walk is over the racer list of the status object at 0x0091E000, twice
// asking it for its count: once to refuse an empty list and once at the
// bottom of every turn, which is why there are two call sites and not one.
// Each racer's first word is a key into the eight-byte pair table at
// 0x0092FEB4 with the count at 0x0092FEBC, and the value half of the pair
// that key finds is the subject. A key of nought, or a key the table does
// not hold, leaves the subject at nought -- and the original then reads its
// table anyway, so the barrier of src/core/opaque.h stands where that
// nought reaches the dereference: it is a nought a branch proves, which is
// exactly the kind GCC is free to fold away along with the branch.
//
// Slot 0x24 of the subject sorts the racers into two, and each side of the
// sort keeps different things:
//
//   answers yes  ->  the heading, normalised, and the place, and the code
//                    at +0x10 of the racer record becomes the side asked
//                    about;
//   answers no   ->  the place, and the code at +0x10 becomes the second
//                    of the two the tail insists on.
//
// The heading comes out of slot 0x68 and the place out of row three of the
// sixteen-word transform slot 0x64 fills. A heading whose square length is
// past 0.1 is normalised into the direction; short of that the "yes" side
// falls back on row nought of the same transform and the "no" side keeps
// whatever its own slot held -- and that slot is never read again, so the
// normalising the "no" side does at 0x0047A6AC is a dead store the original
// makes and this keeps.
//
// The tail wants both codes non-nought and the two places within six units
// of each other measured flat -- the difference is taken in x and z and its
// y word is set to nought before the length. `test ah,0x41` with `je` away
// leaves only "greater" on the refusing branch, so it is a plain `>` and a
// distance that is not a number is not refused.
//
// The side itself is the cross product of the world up with the direction,
// and the original writes it out with the multiplications by nought still
// in it: the up vector's y is folded into the two surviving terms while its
// x and z are read from 0x00890968 and multiplied through. That is what the
// instructions do, so that is what stands here.
//
// The last question is which sign the code asks for: 1 wants the dot
// product above nought (`test ah,0x41` with `je` to the yes), 2 wants it
// below (`test ah,0x5` with `jp` away, so only "less" falls through), and
// any other code answers no without asking.

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math
namespace nfs::race {
void* NFS_THISCALL RecordAt_5dbed0(void* self, unsigned index);
}  // namespace nfs::race
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
}  // namespace nfs::stl



namespace nfs::race {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

void* const* VtableOf(void* object) {
    return *reinterpret_cast<void* const* const*>(object);
}

// Keeps an expression on the coprocessor at its full width.
inline long double Wide(float value) {
    return value;
}

using FillFn = void NFS_THISCALL(void* self, float* out);
using AskFn = unsigned char NFS_THISCALL(void* self);

// 0x005DBED0, ours (race/recordat.cpp, RecordAt_5dbed0). Thiscall, one
// stack argument, `ret 0x4`.
using RecordFn = void* NFS_THISCALL(void* self, unsigned index);
// 0x005D51F0, ours (stl/rangeops.cpp, FindPairByKey_5d51f0). Cdecl, three
// stack arguments, bare `ret`.
using FindFn = void*(const void* first, const void* last, unsigned key);
// 0x0040FE20, ours (math/tableangle.cpp, NormaliseIntoGated). Cdecl, two
// stack arguments, bare `ret`; the answer is the destination and is
// dropped here.
using NormaliseFn = float*(const float* src, float* dst);

constexpr auto kStatus = [] { return ::nfs::race::PublishedRaceStatus::Address(); };
constexpr auto kPairs = NFS_DATA_LOCATION(bss_0092FEB0, 0x4);
constexpr auto kPairCount = NFS_DATA_LOCATION(bss_0092FEB0, 0xc);
constexpr auto kShortest = NFS_DATA_LOCATION(earlySharedFloat0p1);   // 0.1
constexpr auto kReach = NFS_DATA_LOCATION(sharedFloat36);      // 36.0
constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);       // 0.0

inline int RacerCount() {
    return static_cast<int>(
        ::nfs::race::RaceStatus::ReadRacerCount(
            Global<::nfs::race::RaceStatus*>(NFS_LOCATION_ADDRESS(kStatus))));
}

}  // namespace

bool RacerOnCodedSide_47a590() {
    if (RacerCount() <= 0) {
        return false;
    }

    float transform[16];
    float heading[3];
    float direction[3] = {0.0f, 0.0f, 0.0f};
    float spare[3] = {0.0f, 0.0f, 0.0f};
    float placeOther[3] = {0.0f, 0.0f, 0.0f};
    float placeCoded[3] = {0.0f, 0.0f, 0.0f};
    int codedSide = 0;
    int otherSide = 0;

    int index = 0;
    do {
        void* const record =
            ::nfs::Named<RecordFn>(&::nfs::race::RecordAt_5dbed0)(Global<void*>(NFS_LOCATION_ADDRESS(kStatus)),
                                                 static_cast<unsigned>(index));

        // 0x0047A5CE..0x0047A5F8. Both ways of missing land on nought, and
        // the original reads that nought's table regardless.
        void* subject = nullptr;
        const unsigned key = At<unsigned>(record, 0x0u);
        if (key != 0) {
            unsigned char* const first = Global<unsigned char*>(NFS_LOCATION_ADDRESS(kPairs));
            void* const pair = ::nfs::Named<FindFn>(&::nfs::stl::FindPairByKey_5d51f0)(
                first, first + Global<unsigned>(NFS_LOCATION_ADDRESS(kPairCount)) * 8u, key);
            if (pair != nullptr) {
                subject = At<void*>(pair, 0x4u);
            }
        }
        void* const racer = ::nfs::Opaque(subject);

        reinterpret_cast<FillFn*>(VtableOf(racer)[0x64 / 4])(racer, transform);
        reinterpret_cast<FillFn*>(VtableOf(racer)[0x68 / 4])(racer, heading);
        const unsigned char coded =
            reinterpret_cast<AskFn*>(VtableOf(racer)[0x24 / 4])(racer);

        const long double square = Wide(heading[0]) * heading[0] +
                                   Wide(heading[2]) * heading[2] +
                                   Wide(heading[1]) * heading[1];
        const bool steep = square > Global<float>(NFS_LOCATION_ADDRESS(kShortest));

        if (coded != 0) {
            // 0x0047A63F..0x0047A694.
            codedSide = At<int>(record, 0x10u);
            if (steep) {
                ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseIntoGated)(heading, direction);
            } else {
                direction[0] = transform[0];
                direction[1] = transform[1];
                direction[2] = transform[2];
            }
            placeCoded[0] = transform[12];
            placeCoded[1] = transform[13];
            placeCoded[2] = transform[14];
        } else {
            // 0x0047A696..0x0047A6D5. `spare` is filled and never read.
            otherSide = At<int>(record, 0x10u);
            if (steep) {
                ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseIntoGated)(heading, spare);
            }
            placeOther[0] = transform[12];
            placeOther[1] = transform[13];
            placeOther[2] = transform[14];
        }

        ++index;
    } while (index < RacerCount());

    // 0x0047A6E9..0x0047A73C.
    if (codedSide == 0 || otherSide == 0) {
        return false;
    }

    {
        volatile float slot =
            static_cast<float>(Wide(placeOther[0]) - placeCoded[0]);
        heading[0] = slot;
    }
    heading[1] = 0.0f;
    {
        volatile float slot =
            static_cast<float>(Wide(placeOther[2]) - placeCoded[2]);
        heading[2] = slot;
    }

    const long double flat = Wide(heading[2]) * heading[2] +
                             Wide(heading[0]) * heading[0];
    if (flat > Global<float>(NFS_LOCATION_ADDRESS(kReach))) {
        return false;
    }

    // 0x0047A742..0x0047A7A5. The cross product of the world up with the
    // direction, multiplications by nought and all, written back over the
    // direction once all three terms are read.
    ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseIntoGated)(heading, heading);

    const float zero = Global<float>(NFS_LOCATION_ADDRESS(kZero));
    volatile float acrossSlot = static_cast<float>(
        Wide(direction[2]) - Wide(direction[1]) * zero);
    const float across0 = acrossSlot;
    volatile float alongSlot = static_cast<float>(
        Wide(direction[0]) * zero - Wide(direction[2]) * zero);
    const float across1 = alongSlot;
    volatile float backSlot = static_cast<float>(
        Wide(direction[1]) * zero - direction[0]);
    const float across2 = backSlot;

    direction[0] = across0;
    direction[1] = across1;
    direction[2] = across2;

    // 0x0047A7A9..0x0047A7C5.
    const long double reachOut = Wide(direction[2]) * heading[2] +
                                 Wide(heading[0]) * direction[0] +
                                 Wide(direction[1]) * heading[1];

    if (codedSide == 1) {
        return reachOut > Global<float>(NFS_LOCATION_ADDRESS(kZero));
    }
    if (codedSide == 2) {
        return reachOut < Global<float>(NFS_LOCATION_ADDRESS(kZero));
    }
    return false;
}

}  // namespace nfs::race

NFS_BIND_CODE(0x0047a590, nfs::race::RacerOnCodedSide_47a590);
NFS_DIAGNOSTIC_CODE(0x0047a590, nfs::race::RacerOnCodedSide_47a590);

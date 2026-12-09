#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/suspension/suspensionsimple.h"
#include "game/car/suspension/suspension_tire_construction.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep47 {
}  // namespace nfs::sweep47



// ScoreMembers, zPhysicsBehaviors.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00671730 -- thiscall, two stack arguments, `ret 8`, answer in al.
using AcceptsFn = unsigned char NFS_THISCALL(void* self, void* subject,
                                             void* extra);

}  // namespace

// ---------------------------------------------------------------------------
// 0x006902F0 -- score the four members and remember how many of them cleared
// the bar.
//
// thiscall, no stack arguments, `ret`. The members are the four pointers at
// +0x12C, and the subject every one of them is measured against comes from
// virtual slot 21 of the object at +0x34, asked once for all four.
//
// Slot 25 of the table at +0x4C is *not* asked once: the original pushes the
// loop counter (`push ebx` at 0x0069033E, with `xor ebx,ebx` at 0x00690301 and
// `inc ebx` at 0x00690374), so every member is measured against its own place
// in the row. The four sibling bodies of the same shape do the same --
// 0x0068E800, 0x0068FBF0, 0x00690B30 and 0x006916F0 all push their counter --
// and passing a constant here scored members one to three against member
// zero's answer.
//
//     +0x114  how many cleared, +0x118, +0x120 and +0x124 cleared with it
//     +0x4C   a table pointer, and the object it belongs to is +0x4C itself:
//             the vtable is read from the field and `this` is the field's
//             address, which is what an embedded sub-object looks like
//     member +0x48  added to the score, +0x78 where the score is written
//
// A member that the filter at 0x00671730 turns down is skipped whole -- not
// even its +0x78 is touched.
//
// The two comparisons that decide the score come out of the same value and are
// written with three different tests of the status word, which unpick like
// this. `test ah,0x41` with `jp` is even parity -- both flags or neither -- so
// the first comparison leaves the straight path when the score is *above* the
// bar at 0x008AABE0 or incomparable with it. The second, `test ah,0x41` with
// `jne`, keeps the score only when it is strictly above 0x00890968.
//
// A score that is not kept is replaced by the constant at 0x00890968, and only
// a kept score counts. On a NaN both comparisons fail, which is the branch the
// original reaches through its unordered path, so the pair of plain `>` tests
// answers the same on every input.
//
// The score is carried in `long double` because that is where it lives: the
// virtual answers on the register stack, the field at +0x48 is added at eighty
// bits, and only the store to +0x78 rounds it.
// ---------------------------------------------------------------------------
void NFS_THISCALL ScoreMembers_6902f0(void* self) {
    auto* const simple = static_cast<::nfs::car::SuspensionSimple*>(self);
    void* const owner = simple->field_34;
    void** const table = *reinterpret_cast<void***>(owner);
    void* const subject =
        reinterpret_cast<void* NFS_THISCALL (*)(void*)>(table[21])(owner);

    unsigned cleared = 0;
    void** member = &simple->field_12c;
    for (unsigned turn = 0; turn < 4; ++turn, ++member) {
        void* const one = *member;
        SuspensionSimple_Tire::ResetContactEntry(one);
        if (::nfs::CodeAt<AcceptsFn>(0x00671730u)(one, subject,
                                                 At<void*>(one, 0xc4)) == 0) {
            continue;
        }

        void* const part = &At<void*>(self, 0x4c);
        void** const slots = At<void**>(self, 0x4c);
        const long double score =
            reinterpret_cast<long double NFS_THISCALL (*)(void*, unsigned)>(
                slots[25])(part, turn) +
            At<float>(one, 0x48);

        if (score > static_cast<long double>(NFS_OBJ(sharedVehicleAndMathEpsilon)) &&
            score > static_cast<long double>(NFS_OBJ(sharedFloatZero))) {
            At<float>(one, 0x78) = static_cast<float>(score);
            ++cleared;
        } else {
            At<float>(one, 0x78) = NFS_OBJ(sharedFloatZero);
        }
    }

    At<unsigned>(self, 0x114) = cleared;
    At<unsigned>(self, 0x118) = 0;
    At<unsigned>(self, 0x120) = 0;
    At<unsigned>(self, 0x124) = 0;
    Global<unsigned char>(NFS_AT(bss_009377FC)) = 1;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006902f0, nfs::car::ScoreMembers_6902f0);
NFS_DIAGNOSTIC_CODE(0x006902f0, nfs::car::ScoreMembers_6902f0);

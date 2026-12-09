#include "game/attrib/collections/collection_handle.h"
#include <bit>
#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
bool BlendJunkmanSlot_678730(CollectionHandle* target, unsigned slot, int level, float share);
void SweepFlagBit_678530(void* owner, unsigned bit);
}  // namespace nfs::attrib



// 0x00678AD0, 234 bytes, cdecl, bare `ret` -- the callers take their words
// back themselves. Three arguments, and the deepest incoming slot the body
// reads is the third: the handle at `[esp+0x2c]` (0x00678AE9), the slot at
// `[esp+0x38]` (0x00678AF9) and the level at `[esp+0x44]` (0x00678B0C). Seven
// callers, 0x0067C080 and 0x0067F800 among them; all of them read al.
//
// It drives one junkman slot of a car to a level, and answers whether the car
// was left in a state the caller asked for.
//
// The reading it compares against is JunkmanSlotOperations::ReadLevel -- the +0x10
// key of the slot's row in the table at 0x008F87A0. Three outcomes:
//
//   * the slot already stands at that level (0x00678B15): nothing is done and
//     the answer is true;
//   * the level asked for is zero or below (`test edi,edi; jg` at 0x00678B17):
//     SweepFlagBit_678530 takes the slot off the car and the answer is true;
//   * otherwise the level has to fit under what 0x00672E80 -- the same reader
//     one key over, at +0x0C of the row -- allows. A ceiling of zero or below,
//     or a level above it, is a refusal (0x00678B3A, 0x00678B3E).
//
// The work itself is BlendJunkmanSlot_678730, and what it is given is not the
// caller's handle but the local copy made at 0x00678AF4: only when it answers
// true is that copy assigned back over the caller's handle (0x00678B6B). A
// false answer leaves the caller's handle untouched and is passed on.
//
// The share it is given is `level / ceiling` as a ratio of two SIGNED integers
// (`fild` and `fidiv` at 0x00678B40 and 0x00678B48), narrowed to four bytes by
// the `fstp` at 0x00678B4C and read back as a word at 0x00678B50 -- so the
// value that travels is the rounded one, and the volatile slot below is what
// makes GCC round it too. The cell it is narrowed into is the home slot of the
// third parameter, dead by then; MSVC reuses those, and here it is written as
// a plain local.
//
// The MSVC exception frame -- `push -1`, the scope table at 0x0087AC08, the
// fs:0 link and the trylevel writes at 0x00678AFF, 0x00678B74 and 0x00678B99
// -- is not reproduced: its one job is to release the local handle during an
// unwind this build cannot produce.

namespace nfs::attrib {
namespace {

// 0x00678530, ours since attrib/flagbits.cpp: cdecl, two words.
using SweepFn = void(void* owner, unsigned bit);

// 0x00678730, ours since attrib/junkmaninstall.cpp: cdecl, four words, the
// last of them a float.
using BlendFn = bool(CollectionHandle* target, unsigned slot, int level,
                     float share);

}  // namespace

bool Physics_Upgrades_SetLevel(CollectionHandle* handle, unsigned slot,
                                    int level) {
    CollectionHandle work;
    CollectionHandle::CopyPhysicsVehicle(&work, handle);

    const int reached = static_cast<int>(
        ::nfs::attrib::JunkmanSlotOperations::ReadLevel(handle, slot));

    if (reached != level) {
        if (level <= 0) {
            ::nfs::Named<SweepFn>(&::nfs::attrib::SweepFlagBit_678530)(handle, slot);
        } else {
            const int ceiling = static_cast<int>(
                std::bit_cast<unsigned>(JunkmanSlotOperations::ReadMaxLevel(&work, std::bit_cast<int>(slot))));
            if (ceiling <= 0 || level > ceiling) {
                HandleRelease(&work);
                return false;
            }

            // 0x00678B4C narrows the quotient to four bytes and 0x00678B50
            // reads those four bytes back; the slot is what makes GCC do the
            // same instead of carrying the wide value into the call.
            volatile float narrowed = static_cast<long double>(level) /
                                      static_cast<long double>(ceiling);
            const float share = narrowed;

            if (!::nfs::Named<BlendFn>(&::nfs::attrib::BlendJunkmanSlot_678730)(&work, slot, level,
                                                     share)) {
                HandleRelease(&work);
                return false;
            }

            HandleAssign(handle, &work);
        }
    }

    HandleRelease(&work);
    return true;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00678ad0, nfs::attrib::Physics_Upgrades_SetLevel);
NFS_DIAGNOSTIC_CODE(0x00678ad0, nfs::attrib::Physics_Upgrades_SetLevel);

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
void NFS_THISCALL CursorRelease(EntryCursor* self);
void* FindEntry_66b850(unsigned key);
}  // namespace nfs::attrib



// 0x006785A0, 344 bytes, cdecl, bare `ret` -- the callers take both words back
// themselves (`add esp,0x8` at 0x0067870F). Two arguments, and the deepest
// incoming slot the body reads is the second: `mov edi,[esp+0x3c]` at
// 0x006785BA is the handle and `mov esi,[esp+0x40]` at 0x006785DA the slot
// number. Two callers, 0x00678700 and 0x0067F800; the first runs slots zero to
// six through it and answers true only when every one of them said true
// (0x00678717), so the answer here is a byte.
//
// Everything it touches belongs to the junkman upgrade table at 0x008F87A0,
// the same 0x1C-byte rows attrib/vehicle/junkman_slot_level.cpp and attrib/
// junkmanslots.cpp walk: the slot number at +0x00, and three attribute keys at
// +0x08, +0x0C and +0x10.
//
// The body answers one question about one slot -- has the attribute named by
// the row's +0x10 key caught up with the one named by its +0x0C key -- and it
// answers `<=`, signed (`setle` at 0x006786E9 over `cmp ebp,ebx`).
//
// Two things stand in front of that comparison.
//
// The first is a refusal. 0x006785C7 reads 'junkman_current' (0xCDC136E8, the
// name comes back from `python3 -m nfsre names`) off the handle, falling back
// to the four zero bytes of DefaultValuePtr(4), and takes bit `slot` of it
// (`shl edx,cl` at 0x006785E5). When that bit stands and HasJunkmanSlot_677FE0
// says the slot carries nothing, the body leaves at once (0x006785F7) with the
// zero that call left in al. Only the bit being clear, or the slot really
// carrying something, gets past.
//
// The second runs only when the +0x10 reading is zero and the +0x0C one is not
// (`jne`/`je` at 0x00678623 and 0x0067862B): the row for the slot is looked up
// again, and the attribute named by its +0x08 key must be present on the
// handle -- on its parent, when the handle owns its data (0x0067864A tests
// kHandleFlagOwnsData and 0x00678659 steps up) -- and must carry at least two
// values (`cmp eax,0x2; jb` at 0x006786BA). A missing row, a missing
// attribute or a single value all end the body with false. This gate is the
// original's own order and it costs nothing when it passes: the answer below
// it is still the comparison.
//
// The MSVC exception frame -- `push -1`, the scope table at 0x0087ABB0, the
// fs:0 link and the trylevel writes at 0x0067864F, 0x00678674, 0x00678686,
// 0x00678693, 0x006786C1 and 0x006786D1 -- is not reproduced: its one job is
// to release the local cursor and handle during an unwind this build cannot
// produce.

namespace nfs::attrib {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x0066B850, ours since attrib/findentry.cpp: cdecl, one word, the row.
using FindRowFn = void*(unsigned slot);

inline constexpr unsigned kJunkmanCurrent = 0xcdc136e8u;

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using CursorReleaseFn = decltype(::nfs::attrib::CursorRelease);

bool JunkmanSlotWithinLimit_6785a0(CollectionHandle* handle, unsigned slot) {
    void* current = GetValuePtr(handle, kJunkmanCurrent, 0);
    if (current == nullptr) {
        current = DefaultValuePtr(4u);
    }
    if ((At<unsigned>(current, 0) & (1u << slot)) != 0 &&
        !JunkmanSlotOperations::HasPart(handle, slot)) {
        return false;
    }

    const unsigned reached = JunkmanSlotOperations::ReadLevel(handle, slot);
    const unsigned allowed =
        std::bit_cast<unsigned>(JunkmanSlotOperations::ReadMaxLevel(handle, std::bit_cast<int>(slot)));

    if (reached == 0u && allowed != 0u) {
        void* const row = ::nfs::Named<FindRowFn>(&::nfs::attrib::FindEntry_66b850)(slot);
        if (row == nullptr) {
            return false;
        }

        CollectionHandle stepped;
        CollectionHandle::CopyPhysicsVehicle(&stepped, handle);
        if ((stepped.flags & kHandleFlagOwnsData) != 0) {
            HandleStepToParent(&stepped);
        }

        EntryCursor cursor;
        CursorInitEmpty(&cursor);
        const bool listed =
            HandleTryFindCursor(&stepped, At<unsigned>(row, 0x8), &cursor);
        const unsigned count = listed ? CursorGetCount(&cursor) : 0u;
        ::nfs::Named<CursorReleaseFn>(&::nfs::attrib::CursorRelease)(&cursor);
        HandleRelease(&stepped);

        if (!listed || count < 2u) {
            return false;
        }
    }

    return static_cast<int>(reached) <= static_cast<int>(allowed);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x006785a0, nfs::attrib::JunkmanSlotWithinLimit_6785a0);
NFS_DIAGNOSTIC_CODE(0x006785a0, nfs::attrib::JunkmanSlotWithinLimit_6785a0);

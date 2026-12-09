#include "game/world/original_data/world_object_slots.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/legacy/onlinemanager.h"
#include "core/original_data/shared/objects.h"
#include "game/race/racers/racerslot.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void NFS_THISCALL WriteStateTree_754a80(void* self, void* writer, int mode);
}  // namespace nfs::net



// Bodies of zWorld.obj that have no file of their own yet.

namespace nfs::net {
namespace {


template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00754A80, thiscall with two stack arguments, `ret 0x8`; ours, in
// src/game/net/legacy/statetree.cpp, where it is the recursive state serialiser and
// its two arguments are a writer and a mode. The object it wants is the slot,
// not the object that holds the slots -- 0x007552A4 leaves the slot in `ecx`
// and nothing writes `ecx` between there and the call at 0x007552BF.
//
// The pushes at 0x007552BD and 0x007552BE go the other way round from the
// reads above them, so the writer is [esp+0x8] and the mode [esp+0xC].
using SlotFn = void NFS_THISCALL(void* slot, void* writer, int mode);

}  // namespace

// ---------------------------------------------------------------------------
// 0x007552A0 -- hand two words to one of the object's slots, if there is a
// slot there and if the gate is open.
//
// thiscall, three stack arguments, `ret 0xC`. Two callers, 0x00793BE0 and
// 0x0079FA30, neither of which reads what is left in `eax`.
//
// The gate is the word at 0x009B0858; nought there and nothing happens. The
// slot is the object's own +0x08 indexed by the first argument.
void NFS_THISCALL ForwardToSlot_7552a0(void* self, int index, void* writer,
                                       int mode) {
    void* const slot = ::nfs::race::RacerSlotAtIndex(
        self, static_cast<unsigned>(index));
    if (slot == nullptr) {
        return;
    }
    if (NFS_OBJ(activeWorldInstance) == nullptr) {
        return;
    }
    ::nfs::Named<SlotFn>(&::nfs::net::WriteStateTree_754a80)(slot, writer, mode);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007552a0, nfs::net::ForwardToSlot_7552a0);
NFS_DIAGNOSTIC_CODE(0x007552a0, nfs::net::ForwardToSlot_7552a0);

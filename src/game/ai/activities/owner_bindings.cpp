#include "game/ai/activities/owner_bindings.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/memory/byte_memory.h"

namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}

namespace nfs::ai {
namespace {

void* OwnerList(void* owner) {
    return *reinterpret_cast<void**>(static_cast<unsigned char*>(owner) + 4);
}

}  // namespace

void OwnerBindings::RemoveOwner(void* wanted) {
    void* const held = heldOwner;
    bool matches = wanted == nullptr && held == nullptr;
    if (wanted != nullptr && held != nullptr) {
        void* const heldList = OwnerList(held);
        matches = OwnerList(wanted) == heldList;
    }
    if (matches) {
        heldOwner = nullptr;
        return;
    }

    // Null wanted with a non-null held owner reaches this read in the native
    // body. Keep Opaque so that read cannot eliminate the earlier null match.
    void* const entry = stl::SortedFindValue8(
        OwnerList(Opaque(wanted)), CodeAddress(0x004040e0u));
    if (entry == nullptr) return;

    void** slot = ownersBegin;
    void** const last = ownersEnd;
    while (slot != last && *slot != entry) ++slot;

    const unsigned after = reinterpret_cast<unsigned>(slot) + 4u;
    // 0x42FA0B..19: SAR 2 / SHL 2 preserves the raw difference's upper bits.
    // A missing entry still produces the native huge copy count, not a guard.
    const unsigned bytes =
        (reinterpret_cast<unsigned>(ownersEnd) - after) & ~3u;
    memory::Copy(slot, reinterpret_cast<void*>(after), bytes);

    // 0x42FA21..2A reloads the end after the potentially overlapping copy.
    ownersEnd = reinterpret_cast<void**>(
        reinterpret_cast<unsigned>(ownersEnd) - 4u);
}

void NFS_THISCALL OwnerBindings::RemoveOwnerNative(
    OwnerBindings* self, void* wanted) {
    self->RemoveOwner(wanted);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x0042f9b0, nfs::ai::OwnerBindings::RemoveOwnerNative);
NFS_DIAGNOSTIC_CODE(0x0042f9b0, nfs::ai::OwnerBindings::RemoveOwnerNative);

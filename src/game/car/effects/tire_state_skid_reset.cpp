#include "game/car/legacy/tirestate.h"
#include "game/car/original_data/objects.h"
#include "game/world/effects/skid_maker.h"
#include "game/world/streaming/streamed_member_registry.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// Original 0x007451A0: cdecl0/void. ConstructBody publishes each TireState
// into this ring; stop its embedded +0x5C maker before clearing owned nodes.
// Keep the aligned frame for ClearOwnedNodes, whose entry requires it.
__attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
void TireState::StopAllSkids() {
    void* const head = reinterpret_cast<void*>(NFS_AT(tireStateRegistry));
    for (void* node = NFS_OBJ(tireStateRegistry, .next); node != head;
         node = At<void*>(node, 0x0)) {
        ::nfs::world::SkidMaker::StopSkid(
            &At<unsigned char>(node, 0x5c));
    }
    ::nfs::world::StreamedMemberRegistry::ClearOwnedNodes();
}

}  // namespace nfs::car

NFS_BIND_CODE(0x007451a0, nfs::car::TireState::StopAllSkids);
NFS_DIAGNOSTIC_CODE(0x007451a0, nfs::car::TireState::StopAllSkids);

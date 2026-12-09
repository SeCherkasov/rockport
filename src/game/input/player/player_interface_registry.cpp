#include "game/sim/interface_index_storage.h"
#include "game/input/player/player_interface_registry.h"
#include "game/input/player/player_interface.h"

#include "game/array/erase.h"
#include "game/containers/policy_array.h"
#include "core/hook.h"
#include "game/array/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {
namespace {

using array::Array;

Array& PlayerIndex() {
    return *reinterpret_cast<Array*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kFrontendPlayerIndexOffset));
}

// Keep the existing allocation policy, including failure without publishing
// an entry. Reserve can re-enter Add while moving the previous allocation.
struct PlayerIndexStorage {
    static void Reserve(Array* index, unsigned capacity) {
        index->Reserve<PlayerIndexStorage>(capacity, 0x3fffffffu);
    }
    static void Add(Array* index, const unsigned* entry) {
        index->Add<PlayerIndexStorage>(entry);
    }
};

unsigned InterfaceAddress(void* member) {
    return member != nullptr
        ? reinterpret_cast<unsigned>(member) - offsetof(PlayerInterface, member)
        : 0u;
}

}  // namespace

void* PlayerInterfaceRegistry::RegisterMember(void* member) {
    const unsigned address = InterfaceAddress(member);
    PlayerIndex().Add<PlayerIndexStorage>(&address);
    return member;
}

void PlayerInterfaceRegistry::UnregisterMember(void* member) {
    Array& index = PlayerIndex();
    const unsigned target = InterfaceAddress(member);
    unsigned* const first = index.data;
    unsigned* const last = first + static_cast<unsigned>(index.count);
    unsigned* hole = first;
    while (hole != last && *hole != target) ++hole;
    if (hole != last) {
        for (unsigned* current = hole + 1; current != last; ++current) {
            if (*current != target) *hole++ = *current;
        }
    }
    // Compaction may alias the header. Re-read the end before erasing the
    // tail, just as the original unregister operation does.
    unsigned* const end = index.data + static_cast<unsigned>(index.count);
    if (hole != end) array::EraseRange(&index, hole, end);
}

void* NFS_THISCALL RegisterPlayerInterfaceMember(void* member) {
    return PlayerInterfaceRegistry::RegisterMember(member);
}

void NFS_THISCALL UnregisterPlayerInterfaceMember(void* member) {
    PlayerInterfaceRegistry::UnregisterMember(member);
}

}  // namespace nfs::input

NFS_BIND_CODE(0x006b1120, nfs::input::RegisterPlayerInterfaceMember);
NFS_DIAGNOSTIC_CODE(0x006b1120, nfs::input::RegisterPlayerInterfaceMember);
NFS_BIND_CODE(0x006b13d0, nfs::input::UnregisterPlayerInterfaceMember);
NFS_DIAGNOSTIC_CODE(0x006b13d0, nfs::input::UnregisterPlayerInterfaceMember);
NFS_BIND_CODE(0x006b4f50, nfs::input::UnregisterPlayerInterfaceMember);
NFS_DIAGNOSTIC_CODE(0x006b4f50, nfs::input::UnregisterPlayerInterfaceMember);

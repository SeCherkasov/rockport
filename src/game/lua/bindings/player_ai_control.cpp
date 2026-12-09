#include "game/sim/interface_index_storage.h"
#include "game/lua/bindings/player_ai_control.h"

#include "game/sim/interface_registry.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::lua {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

template<class Fn> Fn* Slot(void* object, unsigned offset) {
    void* const table = *static_cast<void* volatile*>(object);
    return *reinterpret_cast<Fn* volatile*>(reinterpret_cast<unsigned>(table) + offset);
}

struct __attribute__((may_alias)) SimablePrefix {
    void* unknown00;
    sim::InterfaceRegistry* volatile interfaces;
};
static_assert(offsetof(SimablePrefix, interfaces) == 4);

using GetSimable = void* NFS_THISCALL(void*);
using IsForced = unsigned char NFS_THISCALL(void*);
using SetForcedMode = void NFS_THISCALL(void*, int);
}  // namespace

void* PlayerAIControl::SelectPlayer(int selector) {
    constexpr unsigned countOffset = ::nfs::sim::kWorldPlayerCountOffset;
    constexpr unsigned playersOffset = ::nfs::sim::kWorldPlayerWordsOffset;
    const unsigned count = Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(countOffset));
    if (count == 0) return nullptr;
    const unsigned players = Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(playersOffset));
    // Preserve the native wrapped address even for an unusual negative count.
    const unsigned offset = selector == 0 ? 0u : count * 4u - 4u;
    return *reinterpret_cast<void* volatile*>(players + offset);
}

void* PlayerAIControl::ResolveControl(void* player) {
    if (player == nullptr) return nullptr;
    void* const simable = Slot<GetSimable>(player, 4)(player);
    if (simable == nullptr) return nullptr;
    auto* const interfaces = static_cast<SimablePrefix*>(simable)->interfaces;
    return interfaces->Find(CodeAddress(0x00403770u));
}

void PlayerAIControl::SetForced(int selector, bool forced) {
    void* const control = ResolveControl(SelectPlayer(selector));
    if (control == nullptr) return;
    const unsigned char current = Slot<IsForced>(control, 0x0c)(control);
    if ((current != 0) == forced) return;
    // Keep the resolved interface, but reload its table after the query callback.
    Slot<SetForcedMode>(control, 0x10)(control, forced ? 1 : 0);
}

void PlayerAIControl::Force(int selector) {
    SetForced(selector, true);
}

void PlayerAIControl::Clear(int selector) {
    SetForced(selector, false);
}

}  // namespace nfs::lua

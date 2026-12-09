#include "game/memory/runtime_memory.h"
#include "game/frontend/widgets/feng_hud.h"
#include "game/frontend/resources/hud_resource_manager.h"
#include "game/sim/player/local_player.h"

#include "platform/runtime_cleanup.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::sim {
namespace {
using DropHud = void NFS_THISCALL(void*);

void Drop(void* old, LocalPlayer& player) {
    if (old != nullptr) {
        auto* const table = *static_cast<void* volatile*>(old);
        auto* const destroy = *reinterpret_cast<DropHud* volatile*>(
            reinterpret_cast<unsigned>(table) + 8u);
        destroy(old);
        player.hud = nullptr;
    }
}
struct HudCreation {
    LocalPlayer* player;
    unsigned type;
    volatile unsigned* argument;
    void* layout;
    volatile int stage;
};
void ReleaseHudAllocation(void* payload) {
    auto& state = *static_cast<HudCreation*>(payload);
    if (state.stage >= 0) {
        state.stage = -1;
        ::nfs::memory::runtime::Release(reinterpret_cast<void*>(*state.argument));
    }
}
void CreateHud(void* payload) {
    auto& state = *static_cast<HudCreation*>(payload);
    void* const allocated = ::nfs::memory::runtime::Allocate(0x338u);
    *state.argument = reinterpret_cast<unsigned>(allocated);
    state.stage = 0;
    void* built = nullptr;
    if (allocated != nullptr) {
        const int index = state.player->settingsIndex;
        void* const back = reinterpret_cast<unsigned>(state.player) != 0u
            ? state.player->Interface(0x4c) : nullptr;
        built = static_cast<frontend::FEngHud*>(allocated)->Initialize(state.type,
                    static_cast<const char*>(state.layout), back, static_cast<unsigned>(index));
    }
    state.player->hud = built;
    // Native success leaves the allocation with the published HUD.
    state.stage = -1;
}
}  // namespace

void LocalPlayer::SetHud(unsigned type) {
    volatile unsigned cell = type;
    SetHudArgument(cell);
}
void LocalPlayer::SetHudArgument(volatile unsigned& argument) {
    const unsigned type = argument;
    if (type == 0u) {
        Drop(hud, *this);
        return;
    }
    if (settingsIndex < 0) return;
    void* const layout = const_cast<char*>(frontend::HudResourceManager::LayoutFile(type));
    void* const old = hud;
    if (layout == nullptr) {
        Drop(old, *this);
        return;
    }
    Drop(old, *this);
    HudCreation state{this, type, &argument, layout, -1};
    platform::RunWithRuntimeCleanup(CreateHud, ReleaseHudAllocation, &state);
}
}  // namespace nfs::sim

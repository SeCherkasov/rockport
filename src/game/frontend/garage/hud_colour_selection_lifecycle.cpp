#include "game/frontend/packages/fepackage.h"
#include "game/containers/intrusive_list_disposal.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/hud_colour_selection_detail.h"

namespace nfs::frontend {
using namespace hud_colour_detail;

struct HudColourSelectionScreen::Lifetime {
    HudColourSelectionScreen* screen;
    const void* setup;
    int stage = -1;
};

void HudColourSelectionScreen::ReleaseStages(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.stage < 0)
        return;
    const auto releaseOne = [](void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        if (state.stage == 1) {
            state.stage = 0;
            reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(&state.screen->colours)->Clear();
        } else {
            state.stage = -1;
            state.screen->parts.Destroy();
        }
    };
    platform::RunWithRuntimeCleanup(releaseOne, ReleaseStages, payload);
}

void HudColourSelectionScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    screen->parts.Initialize(state.setup);
    state.stage = 0;
    View(screen)->parts.menu.base.table = NFS_AT(rdata_008B7E84, 0x40);
    View(screen)->colours.next = &screen->colours;
    View(screen)->colours.previous = &screen->colours;
    state.stage = 1;
    void* const package = Package(screen);
    View(screen)->selectedColour = nullptr;
    View(screen)->selectionMarker = nullptr;
    View(screen)->unloadHudPacks = 0;
    View(screen)->selectionMarker = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(package), 0xb893252au);
    screen->Setup();
    state.stage = -1;
}

HudColourSelectionScreen* HudColourSelectionScreen::Initialize(const void* setup) {
    Lifetime state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseStages, &state);
    return this;
}

void HudColourSelectionScreen::DestroyBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    View(screen)->parts.menu.base.table = NFS_AT(rdata_008B7E84, 0x40);
    if (Global<unsigned char>(NFS_AT(bss_009B9EB0)) != 0 &&
        View(screen)->unloadHudPacks != 0) {
        sweep51::UnLoadCustomHUDPacksAndTextures();
    }
    state.stage = 0;
    reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(&screen->colours)->Clear();
    state.stage = -1;
    screen->parts.Destroy();
}

void HudColourSelectionScreen::Destroy() {
    Lifetime state{this, nullptr, 1};
    platform::RunWithRuntimeCleanup(DestroyBody, ReleaseStages, &state);
}

HudColourSelectionScreen* HudColourSelectionScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}

struct HudColourSelectionScreen::Allocation {
    const void* const volatile* setup;
    HudColourSelectionScreen* block = nullptr;
    HudColourSelectionScreen* result = nullptr;
    bool armed = false;
};

void HudColourSelectionScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<HudColourSelectionScreen*>(
        memory::runtime::Allocate(sizeof(HudColourSelectionScreen)));
    state.armed = true;
    if (state.block != nullptr)
        state.result = state.block->Initialize(*state.setup);
    state.armed = false;
}

void HudColourSelectionScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (!state.armed)
        return;
    state.armed = false;
    ::nfs::memory::runtime::Release(state.block);
}

HudColourSelectionScreen* HudColourSelectionScreen::Create(const void* const volatile& setup) {
    Allocation state{&setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
} // namespace nfs::frontend

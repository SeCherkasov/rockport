#include "game/sim/interface_index_storage.h"
#include "game/containers/intrusive_list_disposal.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/map/world_map_detail.h"

namespace nfs::frontend {
struct WorldMapScreen::Lifetime {
    WorldMapScreen* screen;
    void* setup;
    Credit credit = Credit::None;
};
void WorldMapScreen::ReleaseStage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.credit == Credit::None) return;
    const auto releaseOne = [](void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        if (state.credit == Credit::Icons) {
            state.credit = Credit::Menu;
            reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(&state.screen->iconHead)->Clear();
        } else {
            state.credit = Credit::None;
            state.screen->menu.Destroy();
        }
    };
    platform::RunWithRuntimeCleanup(releaseOne, ReleaseStage, payload);
}
void WorldMapScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    screen->menu.Initialize(state.setup);
    state.credit = Credit::Menu;
    auto* const fields = View(screen);
    fields->menu.table = NFS_AT(rdata_0089E730);
    fields->legendMenu = nullptr;
    fields->panInputX = 0;
    fields->panInputY = 0;
    fields->unk_130 = 0;
    fields->cursorX = 0;
    fields->cursorY = 0;
    fields->trackInfo = nullptr;
    fields->mapWidget = nullptr;
    fields->originX = 0;
    fields->originY = 0;
    fields->width = 0;
    fields->height = 0;
    fields->iconHead = reinterpret_cast<unsigned char*>(&screen->iconHead);
    fields->iconTail = reinterpret_cast<unsigned char*>(&screen->iconHead);
    fields->gpsWasDisabled = 0;
    fields->selectedIcon = nullptr;
    fields->streamer = nullptr;
    fields->category = 0;
    fields->zoomLevel = 0;
    fields->raceType = -1;
    fields->placing = 0;
    fields->dragging = 0;
    fields->unk_173 = 0;
    fields->selectionRadius = 20.0f;
    const unsigned char gpsWasDisabled =
        *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091CFB9)) == 0;
    void* const legend = fields->legendMenu;
    state.credit = Credit::Icons;
    fields->gpsWasDisabled = gpsWasDisabled;
    MarkSubtree(legend);
    fields->menu.visibleCount = 10;
    screen->Setup();
    screen->PublishPrompts();
    state.credit = Credit::None;
}
WorldMapScreen* WorldMapScreen::Initialize(void* setup) {
    Lifetime state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseStage, &state);
    return this;
}
void WorldMapScreen::DestroyBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    auto* const fields = View(screen);
    fields->menu.table = NFS_AT(rdata_0089E730);
    void* const streamer = fields->streamer;
    state.credit = Credit::Icons;
    if (streamer != nullptr) Slot<void* NFS_THISCALL(void*, unsigned)>(streamer, 0)(streamer, 1);
    fields->streamer = nullptr;
    if (*reinterpret_cast<volatile unsigned*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0) {
        void* const holder = *At<void**>(reinterpret_cast<void*>(::nfs::sim::RegisteredInterfaceIndices::Address()), 0x34);
        if (holder != nullptr) {
            void* const answer = Slot<void* NFS_THISCALL(void*)>(holder, 0x20)(holder);
            Slot<void NFS_THISCALL(void*)>(answer, 0x2c)(answer);
        }
    }
    state.credit = Credit::Menu;
    reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(&screen->iconHead)->Clear();
    state.credit = Credit::None;
    screen->menu.Destroy();
}
void WorldMapScreen::Destroy() {
    Lifetime state{this, nullptr};
    platform::RunWithRuntimeCleanup(DestroyBody, ReleaseStage, &state);
}
WorldMapScreen* WorldMapScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) memory::runtime::Release(this);
    return this;
}
struct WorldMapScreen::Allocation {
    void* const volatile* setup;
    WorldMapScreen* block = nullptr;
    WorldMapScreen* result = nullptr;
    bool armed = false;
};
void WorldMapScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<WorldMapScreen*>(memory::runtime::Allocate(sizeof(WorldMapScreen)));
    state.armed = true;
    if (state.block != nullptr) state.result = state.block->Initialize(*state.setup);
    state.armed = false;
}
void WorldMapScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (!state.armed) return;
    state.armed = false;
    ::nfs::memory::runtime::Release(state.block);
}
WorldMapScreen* WorldMapScreen::Create(void* const volatile& setup) {
    Allocation state{&setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
} // namespace nfs::frontend

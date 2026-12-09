#include "game/containers/linked_list.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/track_selection_detail.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
using namespace track_selection_detail;

struct TrackSelectionScreen::Lifetime {
    TrackSelectionScreen* screen;
    void* setup;
    int credit = -1;
};
void TrackSelectionScreen::ReleaseOne(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    const int credit = state.credit--;
    if (credit == 2)
        reinterpret_cast<::nfs::containers::RingLinks*>(&state.screen->tracks)->ClearRuntimeNodes();
    else if (credit == 1)
        Destroy_510a40(&state.screen->map);
    else if (credit == 0)
        reinterpret_cast<::nfs::frontend::BaseScreen*>(state.screen)->Destroy();
}
void TrackSelectionScreen::ReleaseRemaining(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    while (state.credit >= 0)
        platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseRemaining, payload);
}
void TrackSelectionScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    ConstructBaseScreen_586290(screen, state.setup);
    state.credit = 0;
    View(screen)->base.table = NFS_AT(rdata_008B7DF8, 0x34);
    ::nfs::frontend::UITrackMapStreamer::Construct(
        reinterpret_cast<::nfs::frontend::UITrackMapStreamer*>(&screen->map));
    state.credit = 1;
    auto* const head = reinterpret_cast<TrackSelectionRow*>(&screen->tracks);
    View(screen)->tracks.first = head;
    View(screen)->tracks.last = head;
    state.credit = 2;
    View(screen)->selected = nullptr;
    View(screen)->selectedRace = nullptr;
    screen->Setup();
    state.credit = -1;
}
TrackSelectionScreen* TrackSelectionScreen::Initialize(void* setup) {
    Lifetime state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseRemaining, &state);
    return this;
}
struct TrackSelectionScreen::Destruction {
    TrackSelectionScreen* screen;
    bool baseArmed = false;
};
void TrackSelectionScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    if (!state.baseArmed)
        return;
    state.baseArmed = false;
    reinterpret_cast<::nfs::frontend::BaseScreen*>(state.screen)->Destroy();
}
void TrackSelectionScreen::DestroyBody(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    View(state.screen)->base.table = NFS_AT(rdata_008B7DF8, 0x34);
    state.baseArmed = true;
    state.screen->ClearTracks();
    Destroy_510a40(&state.screen->map);
    state.baseArmed = false;
    reinterpret_cast<::nfs::frontend::BaseScreen*>(state.screen)->Destroy();
}
void TrackSelectionScreen::Destroy() {
    Destruction state{this};
    platform::RunWithRuntimeCleanup(DestroyBody, ReleaseBase, &state);
}
TrackSelectionScreen* TrackSelectionScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}
struct TrackSelectionScreen::Allocation {
    void* const volatile* setup;
    TrackSelectionScreen* block = nullptr;
    TrackSelectionScreen* result = nullptr;
    bool armed = false;
};
void TrackSelectionScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<TrackSelectionScreen*>(memory::runtime::Allocate(sizeof(TrackSelectionScreen)));
    state.armed = true;
    if (state.block != nullptr)
        state.result = state.block->Initialize(*state.setup);
    state.armed = false;
}
void TrackSelectionScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (!state.armed)
        return;
    state.armed = false;
    ::nfs::memory::runtime::Release(state.block);
}
TrackSelectionScreen* TrackSelectionScreen::Create(void* const volatile& setup) {
    Allocation state{&setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
} // namespace nfs::frontend

#include "game/frontend/garage/car_viewer.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/manager/resources.h"
#include "game/frontend/career/rap_sheet_main_detail.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
using namespace rap_sheet_detail;
struct RapSheetMainScreen::Lifetime {
    RapSheetMainScreen* screen;
    void* setup = nullptr;
    void* event = nullptr;
    unsigned credit = 0;
    static void ReleaseEvent(void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        CodeAt<void(void*, unsigned)>(0x00627420u)(state.event, 12);
    }
    static void ReleaseRival(void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        state.screen->rival.Destroy();
    }
};
void RapSheetMainScreen::ReleaseLifetime(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.credit == 3) {
        state.credit = 2;
        platform::RunWithRuntimeCleanup(Lifetime::ReleaseEvent, ReleaseLifetime, &state);
    }
    if (state.credit == 2) {
        state.credit = 1;
        platform::RunWithRuntimeCleanup(Lifetime::ReleaseRival, ReleaseLifetime, &state);
    }
    if (state.credit == 1) {
        state.credit = 0;
        state.screen->menu.Destroy();
    }
}
void RapSheetMainScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    void* const setup = state.setup;
    screen->menu.Initialize(setup);
    auto& fields = Fields(screen);
    fields.menu.base.table = NFS_AT(rdata_0089E6E4, 0x18);
    const unsigned char inRace = At<unsigned>(setup, 8) != 0;
    fields.inRace = inRace;
    fields.challengeAvailable = 0;
    fields.challengeLocked = 0;
    fields.textureHash = 0;
    void* const owner = At<void*>(setup, 0);
    state.credit = 1;
    screen->rival.Initialize(owner, inRace);
    state.credit = 2;
    if (fields.inRace != 0) {
        At<unsigned>(screen, 0x120) = 0xffffae40u;
        At<unsigned>(screen, 0x124) = 0x00ffae40u;
        state.event = memory::BumpAllocate(12);
        state.credit = 3;
        if (state.event != nullptr) init::Construct_621e80(state.event, 0x014035fbu);
        state.credit = 2;
    } else {
        alignas(4) unsigned char ride[0x310];
        RideInfo::Initialize(reinterpret_cast<RideInfo*>(ride), 0xffffffffu, 0, 0, 0);
        void* const profile = Profile();
        const unsigned handle = At<unsigned>(profile, 0xa8);
        ::nfs::frontend::FEPlayerCarDB::BuildRideForPlayer(
            reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(static_cast<unsigned char*>(profile) + 0x414), handle,
            0, ride);
        ::nfs::frontend::CarViewer::SetRideInfo(ride, 1, 0);
        // This immediate boundary returns the existing garage screen.
        At<unsigned char>(CodeAt<void*()>(0x007a1fa0u)(), 0x58) = 0;
    }
    screen->Prepare();
    state.credit = 0;
}
RapSheetMainScreen* RapSheetMainScreen::Initialize(void* setup) {
    Lifetime state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseLifetime, &state);
    return this;
}
void RapSheetMainScreen::DestroyBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto& fields = Fields(state.screen);
    fields.menu.base.table = NFS_AT(rdata_0089E6E4, 0x18);
    const unsigned hash = fields.textureHash;
    state.credit = 2;
    ::nfs::file::StreamPackEntryResidency::ReleaseTextureReferences(&hash, 1);
    FrontendResources::WaitForPendingLoads();
    ReleaseLifetime(&state);
}
void RapSheetMainScreen::Destroy() {
    Lifetime state{this};
    platform::RunWithRuntimeCleanup(DestroyBody, ReleaseLifetime, &state);
}
RapSheetMainScreen* RapSheetMainScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((reinterpret_cast<const volatile unsigned char&>(flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}
struct RapSheetMainScreen::Allocation {
    void* const& setup;
    RapSheetMainScreen* block = nullptr;
    RapSheetMainScreen* result = nullptr;
    bool credited = false;
};
void RapSheetMainScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (!state.credited) return;
    state.credited = false;
    ::nfs::memory::runtime::Release(state.block);
}
void RapSheetMainScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<RapSheetMainScreen*>(memory::runtime::Allocate(0x190));
    state.credited = true;
    if (state.block != nullptr) {
        void* const setup = static_cast<void* const volatile&>(state.setup);
        state.result = state.block->Initialize(setup);
    }
    state.credited = false;
}
RapSheetMainScreen* RapSheetMainScreen::Create(void* const& setup) {
    Allocation state{setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
}  // namespace nfs::frontend

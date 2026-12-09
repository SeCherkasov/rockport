#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/career/rap_sheet_rival_bio_detail.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
using namespace rival_bio_detail;
struct RapSheetRivalBioScreen::Lifetime {
    RapSheetRivalBioScreen* screen;
    volatile unsigned* setupCell = nullptr;
    void* setup = nullptr;
    void* event = nullptr;
    unsigned credit = 0;
    static void ReleaseEvent(void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        CodeAt<void(void*, unsigned)>(0x00627420u)(state.event, 12);
    }
    static void ReleaseRival(void* payload) {
        static_cast<Lifetime*>(payload)->screen->rival.Destroy();
    }
};
void RapSheetRivalBioScreen::ReleaseLifetime(void* payload) {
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
        reinterpret_cast<::nfs::frontend::BaseScreen*>(state.screen)->Destroy();
    }
}
void RapSheetRivalBioScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    void* const setup = state.setup;
    screen->menu.Initialize(setup);
    auto& fields = Fields(screen);
    fields.menu.table = NFS_AT(rdata_0089F098, 0x10);
    const unsigned char inRace = At<unsigned>(setup, 8) != 0;
    fields.inRace = inRace;
    state.credit = 1;
    void* const owner = At<void*>(setup, 0);
    screen->rival.Initialize(owner, inRace);
    state.credit = 2;
    if (CareerFlowActive()) {
        QueueGarage_7a2920();
        if (CurrentBin() == 0x10) {
            state.event = memory::BumpAllocate(12);
            *state.setupCell = reinterpret_cast<unsigned>(state.event);
            state.credit = 3;
            if (state.event != nullptr) {
                const unsigned bin = CurrentBin() - 1u;
                // Existing enter-bin event constructor, thiscall one word.
                message::Construct_62c2d0(state.event, bin);
            }
            state.credit = 2;
        }
        const unsigned bin = CurrentBin();
        void* const engine = Engine();
        RivalIndex() = bin;
        const char* const package = fields.menu.packageName;
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(engine), 0x0b21a45fu, package, -4, 0xff);
    } else {
        const char* const package = fields.menu.packageName;
        void* const engine = Engine();
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(engine), 0xaf922178u, package, -4, 0xff);
        if (fields.inRace == 0) {
            void* const garage = CodeAt<void*()>(0x007a1fa0u)();
            CodeAt<void NFS_THISCALL(void*)>(0x007a1fd0u)(garage);
        }
    }
    screen->BindRivalWidgets();
    state.credit = 0;
}
RapSheetRivalBioScreen* RapSheetRivalBioScreen::Initialize(volatile unsigned& setupCell) {
    Lifetime state{this, &setupCell, reinterpret_cast<void*>(setupCell)};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseLifetime, &state);
    return this;
}
void RapSheetRivalBioScreen::DestroyBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    Fields(state.screen).menu.table = NFS_AT(rdata_0089F098, 0x10);
    state.credit = 1;
    state.screen->rival.Destroy();
    ReleaseLifetime(&state);
}
void RapSheetRivalBioScreen::Destroy() {
    Lifetime state{this};
    platform::RunWithRuntimeCleanup(DestroyBody, ReleaseLifetime, &state);
}
RapSheetRivalBioScreen* RapSheetRivalBioScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((reinterpret_cast<const volatile unsigned char&>(flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}
struct RapSheetRivalBioScreen::Allocation {
    void* const& setup;
    RapSheetRivalBioScreen* block = nullptr;
    RapSheetRivalBioScreen* result = nullptr;
    bool credited = false;
};
void RapSheetRivalBioScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (!state.credited) return;
    state.credited = false;
    ::nfs::memory::runtime::Release(state.block);
}
void RapSheetRivalBioScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<RapSheetRivalBioScreen*>(memory::runtime::Allocate(0x74));
    state.credited = true;
    if (state.block != nullptr) {
        // The constructor receives a separate outgoing cell; factory's setup remains borrowed.
        unsigned setup = reinterpret_cast<unsigned>(static_cast<void* const volatile&>(state.setup));
        state.result = state.block->Initialize(setup);
    }
    state.credited = false;
}
RapSheetRivalBioScreen* RapSheetRivalBioScreen::Create(void* const& setup) {
    Allocation state{setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
}  // namespace nfs::frontend

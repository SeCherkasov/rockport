#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/language/language_services.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/career/career_rival_selection_detail.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
using namespace rival_selection_detail;

struct CareerRivalSelectionScreen::Lifetime {
    CareerRivalSelectionScreen* screen;
    volatile unsigned& setupCell;
    void* setup;
    unsigned credit = 0;
};

void CareerRivalSelectionScreen::ReleaseOne(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.credit == 2) {
        state.credit = 1;
        state.screen->streamer.Destroy();
    } else if (state.credit == 1) {
        state.credit = 0;
        state.screen->base.Destroy();
    }
}

void CareerRivalSelectionScreen::ReleaseStages(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.credit != 0) {
        platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseStages, payload);
    }
}

void CareerRivalSelectionScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    ConstructBaseScreen_586290(screen, state.setup);
    At<unsigned>(screen) = NFS_AT(rdata_008B7DF8);
    screen->pickCount = 0;
    void* const package = At<void*>(state.setup);
    state.credit = 1;
    screen->streamer.Initialize(package, 0);
    state.credit = 2;
    screen->CollectRewardPicks(state.setupCell);
    screen->ShuffleRewardPicks(state.setupCell);
    screen->BindRivalWidgets();
    PublishPromptBar_7a77f0(screen);
    screen->PublishCaptions(0x9a375734u);
    screen->PublishUnlockedRewards();
    Check_7b3c00(screen, 0, 0x7f8aaf09u);
    state.credit = 0;
}

CareerRivalSelectionScreen* CareerRivalSelectionScreen::Initialize(volatile unsigned& setupCell) {
    Lifetime state{this, setupCell, Pointer(setupCell)};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseStages, &state);
    return this;
}

void CareerRivalSelectionScreen::DestroyBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    At<unsigned>(state.screen) = NFS_AT(rdata_008B7DF8);
    state.credit = 1;
    state.screen->streamer.Destroy();
    state.credit = 0;
    state.screen->base.Destroy();
}

void CareerRivalSelectionScreen::Destroy() {
    volatile unsigned unused = 0;
    Lifetime state{this, unused, nullptr};
    platform::RunWithRuntimeCleanup(DestroyBody, ReleaseStages, &state);
}

CareerRivalSelectionScreen* CareerRivalSelectionScreen::Delete(const volatile unsigned char* flags) {
    Destroy();
    if ((*flags & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}

struct CareerRivalSelectionScreen::Allocation {
    const volatile unsigned& setupCell;
    CareerRivalSelectionScreen* block = nullptr;
    CareerRivalSelectionScreen* result = nullptr;
    bool credited = false;
};

void CareerRivalSelectionScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<CareerRivalSelectionScreen*>(memory::runtime::Allocate(0xbc));
    state.credited = true;
    if (state.block != nullptr) {
        // The native factory reads its caller's word after allocation, then pushes a copy.
        volatile unsigned setup = state.setupCell;
        state.result = state.block->Initialize(setup);
    }
    state.credited = false;
}

void CareerRivalSelectionScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.credited) {
        state.credited = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}

CareerRivalSelectionScreen* CareerRivalSelectionScreen::Create(const volatile unsigned& setupCell) {
    Allocation state{setupCell};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}

const char* CareerRivalSelectionScreen::Package() const {
    return At<const char*>(this, 0x10);
}

void CareerRivalSelectionScreen::BindRivalWidgets() {
    portrait = SelectNodeOfKind1_5251a0(Package(), Pointer(0xc1f62308u));
    description = SelectNodeOfKind1_5251a0(Package(), Pointer(0xf5a2a087u));
    void* const third = SelectNodeOfKind1_5251a0(Package(), Pointer(0x2cbe1dd0u));
    void* const first = portrait;
    extra = third;
    void* const second = description;
    void* const career = At<void*>(Database(), 0x10);
    const unsigned rival = At<unsigned char>(career, 0xb0) + 1u;
    streamer.SetRival(rival, first, second, third);
}

void CareerRivalSelectionScreen::PublishCaptions(unsigned hash) {
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package()), 0xbdb541b3u, hash);
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package()), 0x7603f3d5u, hash);
}

void CareerRivalSelectionScreen::PostRequest(unsigned message) {
    const char* const package = Package();
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(Engine()), Pointer(message), package, 0);
}

void CareerRivalSelectionScreen::PublishUnlockedRewards() {
    if (AnySet_576470(1) != 0) {
        PostRequest(0x9f04347du);
    }
    if (AnySet_576470(2) != 0) {
        PostRequest(0x5b032d25u);
    }
    if (AnySet_576470(3) != 0) {
        PostRequest(0x96b11f47u);
    }
}
}  // namespace nfs::frontend

#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/customizepaint.h"
#include "game/frontend/garage/customization_parts_screen.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
namespace {

struct Lifetime {
    CustomizePaint* screen;
    void* setup;
    volatile int stage = -1;
};

void ReleaseCredit(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    const int stage = state.stage;
    state.stage = stage - 1;
    if (stage == 2) {
        state.screen->palette.Destroy();
    } else if (stage == 1) {
        state.screen->option.Destroy();
    } else if (stage == 0) {
        reinterpret_cast<CustomizationPartsScreen*>(state.screen)->Destroy();
    }
}

void ReleaseRemaining(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
    }
}

void InitializeScreen(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const self = state.screen;
    auto* const fields = static_cast<volatile CustomizePaint*>(self);
    reinterpret_cast<CustomizationPartsScreen*>(self)->Initialize(state.setup);
    state.stage = 0;
    fields->menu.base.table = NFS_AT(rdata_008B8054, 0x14);
    fields->brandOrLayer = -1;
    self->option.item.Initialize(0, nullptr, nullptr);
    fields->option.item.table = NFS_AT(rdata_008B7518, 0x58);
    fields->option.selectedRecord = nullptr;
    fields->option.unk_21c = 0;
    const char* const name = *static_cast<const char* const volatile*>(state.setup);
    state.stage = 1;
    self->palette.Initialize(name, 0x14, 4, 1);
    fields->layerCount = 0;
    fields->layerEntries[0] = nullptr;
    fields->layerEntries[1] = nullptr;
    fields->layerEntries[2] = nullptr;
    state.stage = 2;
    fields->palette.activationMessage = 0x406415e3;
    self->Setup();
    state.stage = -1;
}

void DestroyScreen(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const self = state.screen;
    auto* const fields = static_cast<volatile CustomizePaint*>(self);
    fields->menu.base.table = NFS_AT(rdata_008B8054, 0x14);
    state.stage = 1;
    fields->option.selectedRecord = nullptr;
    self->palette.Destroy();
    state.stage = 0;
    self->option.Destroy();
    state.stage = -1;
    reinterpret_cast<CustomizationPartsScreen*>(self)->Destroy();
}

struct Allocation {
    void* const& setup;
    CustomizePaint* volatile block = nullptr;
    CustomizePaint* result = nullptr;
    volatile bool armed = false;
};

void ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}

void AllocateScreen(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<CustomizePaint*>(::nfs::memory::runtime::Allocate(0x2e4));
    CustomizePaint* const block = state.block;
    state.armed = true;
    if (block != nullptr) {
        void* const setup = static_cast<void* const volatile&>(state.setup);
        state.result = block->Initialize(setup);
    }
    state.armed = false;
}
}  // namespace

CustomizePaint* CustomizePaint::Create(void* const& setup) {
    Allocation state{setup};
    platform::RunWithRuntimeCleanup(AllocateScreen, ReleaseAllocation, &state);
    return state.result;
}

CustomizePaint* CustomizePaint::Initialize(void* setup) {
    Lifetime state{this, setup};
    platform::RunWithRuntimeCleanup(InitializeScreen, ReleaseRemaining, &state);
    return this;
}

void CustomizePaint::Destroy() {
    Lifetime state{this, nullptr};
    platform::RunWithRuntimeCleanup(DestroyScreen, ReleaseRemaining, &state);
}

}  // namespace nfs::frontend

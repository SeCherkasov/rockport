#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/performance_upgrade_detail.h"

namespace nfs::frontend {

struct PerformanceUpgradeScreen::Lifetime {
    PerformanceUpgradeScreen* screen;
    const void* setup;
    int stage = -1;
};

void PerformanceUpgradeScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    screen->parts.Initialize(state.setup);
    state.stage = 0;
    View(screen)->parts.menu.base.table = NFS_AT(rdata_008B7EF8, 0x2c);
    screen->acceleration.Initialize();
    state.stage = 1;
    screen->handling.Initialize();
    state.stage = 2;
    screen->topSpeed.Initialize();
    state.stage = 3;
    screen->Setup();
    state.stage = -1;
}

void PerformanceUpgradeScreen::ReleaseStages(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    // These three native funclets only publish the base slider table.
    if (state.stage >= 3) {
        state.stage = 2;
        state.screen->topSpeed.Destroy();
    }
    if (state.stage >= 2) {
        state.stage = 1;
        state.screen->handling.Destroy();
    }
    if (state.stage >= 1) {
        state.stage = 0;
        state.screen->acceleration.Destroy();
    }
    if (state.stage == 0) {
        state.stage = -1;
        state.screen->parts.Destroy();
    }
}

PerformanceUpgradeScreen* PerformanceUpgradeScreen::Initialize(const void* setup) {
    Lifetime state {
        this, setup
    };
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseStages, &state);
    return this;
}

void PerformanceUpgradeScreen::Destroy() {
    View(this)->parts.menu.base.table = NFS_AT(rdata_008B7EF8, 0x2c);
    topSpeed.Destroy();
    handling.Destroy();
    acceleration.Destroy();
    parts.Destroy();
}

PerformanceUpgradeScreen* PerformanceUpgradeScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags)&1u) != 0)
        memory::runtime::Release(this);
    return this;
}

struct PerformanceUpgradeScreen::Allocation {
    const void* const volatile* setup;
    PerformanceUpgradeScreen* block = nullptr;
    PerformanceUpgradeScreen* result = nullptr;
    bool armed = false;
};

void PerformanceUpgradeScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<PerformanceUpgradeScreen*>(memory::runtime::Allocate(sizeof(PerformanceUpgradeScreen)));
    state.armed = true;
    if (state.block != nullptr)
        state.result = state.block->Initialize(*state.setup);
    state.armed = false;
}

void PerformanceUpgradeScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (!state.armed)
        return;
    state.armed = false;
    ::nfs::memory::runtime::Release(state.block);
}

PerformanceUpgradeScreen* PerformanceUpgradeScreen::Create(const void* const volatile& setup) {
    Allocation state {
        &setup
    };
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
} // namespace nfs::frontend

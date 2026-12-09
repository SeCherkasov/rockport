#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/customtuningscreen.h"
#include "game/frontend/screens/uiwidgetmenu.h"

#include "core/original.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL Reset_581c20(void* self);

namespace {
using Release = void(void*);

struct ScreenConstruction {
    CustomTuningScreen* screen;
    void* setup;
    void* pendingBar = nullptr;
    volatile int stage = -1;
};

void UnwindConstruction(void* payload);

void ReleaseConstructionCredit(void* payload) {
    auto& construction = *static_cast<ScreenConstruction*>(payload);
    if (construction.stage == 1) {
        construction.stage = 0;
        ::nfs::memory::runtime::Release(construction.pendingBar);
    } else if (construction.stage == 0) {
        construction.stage = -1;
        reinterpret_cast<UIWidgetMenu*>(construction.screen)->Destroy();
    }
}

void UnwindConstruction(void* payload) {
    auto& construction = *static_cast<ScreenConstruction*>(payload);
    if (construction.stage >= 0) {
        platform::RunWithRuntimeCleanup(
            ReleaseConstructionCredit, UnwindConstruction, payload);
    }
}

void ConstructScreen(void* payload) {
    auto& construction = *static_cast<ScreenConstruction*>(payload);
    auto* const screen = construction.screen;
    auto* const fields = static_cast<volatile CustomTuningScreen*>(screen);
    reinterpret_cast<UIWidgetMenu*>(screen)->Initialize(construction.setup);
    construction.stage = 0;
    fields->table = NFS_AT(rdata_008A2A74);
    fields->helpText = nullptr;
    fields->helpScrollBar = nullptr;
    fields->settings = nullptr;
    Reset_581c20(&screen->snapshot);
    fields->presetWord = 0;
    fields->helpShown = 0;
    fields->resumeAfterSave = 0;

    auto* bar = static_cast<FEScrollBar*>(::nfs::memory::runtime::Allocate(0x5c));
    construction.pendingBar = bar;
    construction.stage = 1;
    if (bar != nullptr) {
        bar->Initialize(fields->package,
                        reinterpret_cast<const char*>(NFS_AT(rdata_0089E490)),
                        1, 1, 0);
    }
    construction.stage = 0;
    fields->helpScrollBar = bar;
    fields->unk_11e = 0;
    fields->optionCount = 8;
    screen->Setup();
    construction.stage = -1;
}

struct ScreenAllocation {
    void* setup;
    CustomTuningScreen* block = nullptr;
    volatile bool armed = false;
};

void ReleaseFailedScreen(void* payload) {
    auto& allocation = *static_cast<ScreenAllocation*>(payload);
    if (allocation.armed) {
        allocation.armed = false;
        ::nfs::memory::runtime::Release(allocation.block);
    }
}

void AllocateScreen(void* payload) {
    auto& allocation = *static_cast<ScreenAllocation*>(payload);
    allocation.block = static_cast<CustomTuningScreen*>(
        ::nfs::memory::runtime::Allocate(0x2d0));
    allocation.armed = true;
    if (allocation.block != nullptr) {
        allocation.block->Initialize(allocation.setup);
    }
    allocation.armed = false;
}
}  // namespace

void CustomTuningScreen::Initialize(void* setup) {
    ScreenConstruction construction{this, setup};
    platform::RunWithRuntimeCleanup(
        ConstructScreen, UnwindConstruction, &construction);
}

void CustomTuningScreen::Destroy() {
    auto* const fields = static_cast<volatile CustomTuningScreen*>(this);
    void* const bar = fields->helpScrollBar;
    fields->table = NFS_AT(rdata_008A2A74);
    if (bar != nullptr) {
        CodeAt<Release>(0x00652b00u)(bar);
    }
    reinterpret_cast<UIWidgetMenu*>(this)->Destroy();
}

CustomTuningScreen* CustomTuningScreen::Create(void* setup) {
    ScreenAllocation allocation{setup};
    platform::RunWithRuntimeCleanup(
        AllocateScreen, ReleaseFailedScreen, &allocation);
    return allocation.block;
}
}  // namespace nfs::frontend

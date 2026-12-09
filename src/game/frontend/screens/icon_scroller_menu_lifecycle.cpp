#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/icon_scroller_menu.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
struct MenuConstruction {
    IconScrollerMenu* menu;
    void* setup;
    volatile int stage = -1;
};

void ReleaseRemaining(void* payload);

void ReleaseCredit(void* payload) {
    auto& state = *static_cast<MenuConstruction*>(payload);
    if (state.stage == 1) {
        state.stage = 0;
        state.menu->scroller.Destroy();
    } else if (state.stage == 0) {
        state.stage = -1;
        state.menu->base.Destroy();
    }
}

void ReleaseRemaining(void* payload) {
    auto& state = *static_cast<MenuConstruction*>(payload);
    if (state.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
    }
}

void ConstructMenu(void* payload) {
    auto& state = *static_cast<MenuConstruction*>(payload);
    auto* const menu = state.menu;
    auto* const fields = static_cast<volatile IconScrollerMenu*>(menu);
    menu->base.Initialize(state.setup);
    const char* const package = fields->base.packageName;
    state.stage = 0;
    fields->base.table = NFS_AT(rdata_0089E4AC);
    menu->scroller.Initialize(
        package, reinterpret_cast<const char*>(NFS_AT(rdata_008A1E54)),
        reinterpret_cast<const char*>(NFS_AT(rdata_008A1E64)),
        reinterpret_cast<const char*>(NFS_AT(rdata_008A1E6C)), 350.0f);
    state.stage = 1;
    fields->active = 1;
    const char* const firstPackage = fields->base.packageName;
    fields->cursorAnnounced = 0;
    fields->label = nullptr;
    fields->labelShadow = nullptr;
    fields->description = nullptr;
    fields->pendingMessage = 0;
    fields->pendingFirst = 0;
    fields->pendingSecond = 0;
    fields->pendingThird = 0;
    fields->label = FEPackage::FindCurrentObjectByHash(firstPackage, 0x5e7b09c9u, FEObjectKind::Text);
    const char* const secondPackage = fields->base.packageName;
    fields->labelShadow = FEPackage::FindCurrentObjectByHash(secondPackage, 0x0dfb7a2eu, FEObjectKind::Text);
    const char* const thirdPackage = fields->base.packageName;
    fields->description = FEPackage::FindCurrentObjectByHash(thirdPackage, 0, FEObjectKind::Text);
    fields->base.field_4 = 0;
    state.stage = -1;
}

struct MenuDestruction {
    IconScrollerMenu* menu;
    volatile bool armed = false;
    unsigned reply = 0;
};

void ReleaseBaseCredit(void* payload) {
    auto& state = *static_cast<MenuDestruction*>(payload);
    if (state.armed) {
        state.armed = false;
        state.menu->base.Destroy();
    }
}

void DestroyMenu(void* payload) {
    auto& state = *static_cast<MenuDestruction*>(payload);
    auto* const menu = state.menu;
    auto* const fields = static_cast<volatile IconScrollerMenu*>(menu);
    fields->base.table = NFS_AT(rdata_0089E4AC);
    state.armed = true;
    menu->scroller.Destroy();
    state.armed = false;
    state.reply = menu->base.Destroy();
}
}  // namespace

void IconScrollerMenu::Initialize(void* setup) {
    MenuConstruction state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructMenu, ReleaseRemaining, &state);
}

unsigned IconScrollerMenu::Destroy() {
    MenuDestruction state{this};
    platform::RunWithRuntimeCleanup(DestroyMenu, ReleaseBaseCredit, &state);
    // Native 544E14..544E28 leaves the base destructor's EAX intact.
    return state.reply;
}
}  // namespace nfs::frontend

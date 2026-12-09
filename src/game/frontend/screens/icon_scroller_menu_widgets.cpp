#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/icon_scroller_menu.h"

#include "core/hook.h"
#include "game/frontend/widgets/icon_panel_item.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
namespace {
struct WidgetConstruction {
    IconPanelItem* volatile item = nullptr;
    volatile bool armed = false;
};

void ReleaseWidgetAllocation(void* payload) {
    auto& state = *static_cast<WidgetConstruction*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.item);
    }
}

void ConstructWidget(void* payload) {
    auto& state = *static_cast<WidgetConstruction*>(payload);
    state.item = static_cast<IconPanelItem*>(::nfs::memory::runtime::Allocate(0x4c));
    state.armed = true;
    IconPanelItem* const item = state.item;
    if (item != nullptr) {
        item->Initialize(0x4c9e34e6u, reinterpret_cast<void*>(0xf95320b8u), nullptr);
        auto* const fields = static_cast<volatile IconPanelItem*>(item);
        fields->table = NFS_AT(rdata_0089B890, 0x9fc);
        fields->unk_45 = 1;
    }
    state.armed = false;
}
}

void IconScrollerMenu::AppendWidget() {
    WidgetConstruction state;
    platform::RunWithRuntimeCleanup(ConstructWidget, ReleaseWidgetAllocation, &state);
    AppendOption(state.item);
}

void NFS_THISCALL AddWidget_51db20(void* self) {
    static_cast<IconScrollerMenu*>(self)->AppendWidget();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0051db20, nfs::frontend::AddWidget_51db20);
NFS_DIAGNOSTIC_CODE(0x0051db20, nfs::frontend::AddWidget_51db20);

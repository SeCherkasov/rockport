#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/pc_controller_screen.h"

#include <bit>
#include "core/original.h"
#include "game/frontend/engine/fengine.h"
#include "game/frontend/packages/package_manager.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL Link_5881f0(void*, void*);
}
namespace nfs::str { unsigned HashFormatted(const char*, ...); }

namespace nfs::frontend {
namespace {
template <class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}

// Every lookup captures the package before HashFormatted. The registry is
// captured before strlen, but its engine is loaded only after the manager arm;
// fallback reloads that same registry's engine after the active-list callback.
void* FindWidget(PCControllerScreen* screen, const char* format, unsigned row,
                 bool requireText) {
    const char* const name = static_cast<volatile PCControllerScreen*>(screen)->base.packageName;
    const unsigned key = str::HashFormatted(format, row);
    if (name == nullptr) return nullptr;
    void* const registry = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    const char* cursor = name;
    while (*static_cast<const volatile char*>(cursor) != '\0') ++cursor;
    if (cursor == name) return nullptr;
    void* owner;
    if (*reinterpret_cast<volatile int*>(NFS_AT(bss_0091D218)) > 0) {
        owner = FEPackageManager::Current()->FindPackage(name);
    } else {
        auto* const engine = static_cast<FEngine*>(At<void*>(registry, 0));
        owner = engine->activePackages.FindByName(name);
        if (owner == nullptr) {
            owner = static_cast<FEngine*>(At<void*>(registry, 0))->FindIdlePackage(name);
        }
    }
    if (owner == nullptr) return nullptr;
    void* const widget = static_cast<FEPackage*>(owner)->FindObjectByHash(key);
    if (widget == nullptr || (requireText && At<unsigned>(widget, 0x18) != 2)) return nullptr;
    return widget;
}

struct WidgetConstruction {
    void* box;
    void* label;
    void* text;
    void* volatile block = nullptr;
    BindingWidgetRow* result = nullptr;
    volatile bool armed = false;
};
void ReleaseWidget(void* payload) {
    auto& state = *static_cast<WidgetConstruction*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
void ConstructWidget(void* payload) {
    auto& state = *static_cast<WidgetConstruction*>(payload);
    state.block = ::nfs::memory::runtime::Allocate(sizeof(BindingWidgetRow));
    void* const block = state.block;
    state.armed = true;
    if (block != nullptr) {
        using Construct = void* NFS_THISCALL(void*, void*);
        CodeAt<Construct>(0x00588100u)(block, state.box);
        At<unsigned>(block, 0) = NFS_AT(rdata_0089B890, 0x9ac);
        auto* const row = static_cast<volatile BindingWidgetRow*>(block);
        row->slot.field_14 = state.label;
        row->bindingText = state.text;
        state.result = static_cast<BindingWidgetRow*>(block);
    }
    // Both independent native states end before the list adopts even a null.
    state.armed = false;
}
BindingWidgetRow* MakeWidget(void* box, void* label, void* text) {
    WidgetConstruction state{box, label, text};
    platform::RunWithRuntimeCleanup(ConstructWidget, ReleaseWidget, &state);
    return state.result;
}
}

void PCControllerScreen::BuildBindingWidgets() {
    auto* const fields = static_cast<volatile PCControllerScreen*>(this);
    if (fields->scroller.visibleCount <= 0) return;
    int row = 1;
    do {
        const unsigned number = static_cast<unsigned>(row);
        void* const label = FindWidget(this,
            reinterpret_cast<const char*>(NFS_AT(rdata_0089D288)), number, true);
        void* const primaryBox = FindWidget(this,
            reinterpret_cast<const char*>(NFS_AT(rdata_0089D27C)), number, false);
        void* const primaryText = FindWidget(this,
            reinterpret_cast<const char*>(NFS_AT(rdata_0089D26C)), number, true);
        Link_5881f0(&scroller, MakeWidget(primaryBox, label, primaryText));
        void* const secondaryBox = FindWidget(this,
            reinterpret_cast<const char*>(NFS_AT(rdata_0089D260)), number, false);
        void* const secondaryText = FindWidget(this,
            reinterpret_cast<const char*>(NFS_AT(rdata_0089D250)), number, true);
        Link_5881f0(&scroller, MakeWidget(secondaryBox, label, secondaryText));
        const int limit = fields->scroller.visibleCount;
        const int previous = row;
        row = std::bit_cast<int>(static_cast<unsigned>(row) + 1u);
        if (previous >= limit) return;
    } while (true);
}
}  // namespace nfs::frontend

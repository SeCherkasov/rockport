#include "game/containers/intrusive_list_disposal.h"
#include "game/frontend/screens/uiwidgetmenu.h"
#include "game/frontend/screens/base_screen.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
void* SelectByName(const char*, const void*);
void* SelectNodeOfKind2_5251e0(const char*, const void*);
}  // namespace nfs::frontend
namespace nfs::frontend {
namespace {
struct MenuConstruction {
    UIWidgetMenu* menu;
    void* setup;
    volatile int stage = -1;
};

void UnwindConstruction(void* payload);

void ReleaseConstructionCredit(void* payload) {
    auto& construction = *static_cast<MenuConstruction*>(payload);
    if (construction.stage == 1) {
        construction.stage = 0;
        reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(&construction.menu->itemHead)->Clear();
    } else if (construction.stage == 0) {
        construction.stage = -1;
        reinterpret_cast<BaseScreen*>(construction.menu)->Destroy();
    }
}

void UnwindConstruction(void* payload) {
    auto& construction = *static_cast<MenuConstruction*>(payload);
    if (construction.stage >= 0) {
        platform::RunWithRuntimeCleanup(
            ReleaseConstructionCredit, UnwindConstruction, payload);
    }
}

void ConstructMenu(void* payload) {
    auto& construction = *static_cast<MenuConstruction*>(payload);
    auto* const menu = construction.menu;
    auto* const fields = static_cast<volatile UIWidgetMenu*>(menu);
    reinterpret_cast<BaseScreen*>(menu)->Initialize(construction.setup);
    fields->table = NFS_AT(rdata_0089CEF4);
    construction.stage = 0;
    void* const ring = &menu->itemHead;
    fields->itemHead = ring;
    fields->itemTail = ring;
    void* const package = fields->package;
    construction.stage = 1;
    fields->selectedItem = nullptr;
    fields->firstVisibleItem = nullptr;
    fields->nameAnchor = nullptr;
    fields->dataAnchor = nullptr;
    fields->pendingPayload = nullptr;
    fields->outsideFocus = nullptr;
    menu->scrollBar.Initialize(
        package, reinterpret_cast<const char*>(NFS_AT(rdata_0089E960)), 1, 0, 0);

    fields->namePrefix = reinterpret_cast<const char*>(NFS_AT(rdata_008A1944));
    fields->dataPrefix = reinterpret_cast<const char*>(NFS_AT(rdata_008A1934));
    fields->imagePrefix = reinterpret_cast<const char*>(NFS_AT(rdata_008A1924));
    fields->backingPrefix = reinterpret_cast<const char*>(NFS_AT(rdata_008A1914));
    fields->leftArrowPrefix = reinterpret_cast<const char*>(NFS_AT(rdata_008A1908));
    fields->rightArrowPrefix = reinterpret_cast<const char*>(NFS_AT(rdata_008A18F8));
    fields->sliderPrefix = reinterpret_cast<const char*>(NFS_AT(rdata_008A18F0));

    // These are raw stores in the constructor, including the float constants.
    using Word __attribute__((may_alias)) = unsigned;
    auto* const words = reinterpret_cast<volatile Word*>(menu);
    for (unsigned offset = 0xcc; offset <= 0xe0; offset += 4) {
        words[offset / 4] = 0;
    }
    words[0xe4 / 4] = 0x432f0000u;
    words[0xe8 / 4] = 0x41c00000u;
    words[0xec / 4] = 0x432f0000u;
    words[0xf0 / 4] = 0x41c00000u;
    words[0xf4 / 4] = 0;
    words[0xf8 / 4] = 0;
    fields->unk_fc = 0x40800000u;
    fields->unk_100 = 0;
    fields->nextRowIndex = 1;
    fields->selectionIndex = 1;
    fields->visibleCount = 7;
    fields->pendingMessage = 0;
    fields->pendingArgumentA = 0;
    fields->pendingArgumentB = 0;
    fields->pageNavigation = 1;
    fields->selectionInitialized = 0;
    fields->updateArrows = 1;
    fields->selectionOutsideWindow = 0;
    fields->inputEnabled = 1;

    fields->nameAnchor = SelectByName(
        static_cast<const char*>(fields->package),
        reinterpret_cast<const void*>(0xa753c46cu));
    fields->dataAnchor = SelectByName(
        static_cast<const char*>(fields->package),
        reinterpret_cast<const void*>(0xc128b184u));
    fields->cursorWidget = SelectByName(
        static_cast<const char*>(fields->package),
        reinterpret_cast<const void*>(0x06745352u));
    fields->unk_48 = SelectNodeOfKind2_5251e0(
        static_cast<const char*>(fields->package),
        reinterpret_cast<const void*>(0xf16cf3a9u));
    fields->outsideFocus = SelectByName(
        static_cast<const char*>(fields->package),
        reinterpret_cast<const void*>(0xd79b07a0u));
    if (fields->nameAnchor != nullptr && fields->dataAnchor != nullptr) {
        menu->SetInitialPositions();
        *reinterpret_cast<volatile unsigned char*>(
            reinterpret_cast<unsigned>(menu) + 4u) = 0;
    }
    construction.stage = -1;
}

struct MenuDestruction {
    UIWidgetMenu* menu;
    volatile bool armed = false;
    unsigned reply = 0;
};

void DestroyBaseOnUnwind(void* payload) {
    auto& destruction = *static_cast<MenuDestruction*>(payload);
    if (destruction.armed) {
        destruction.armed = false;
        reinterpret_cast<BaseScreen*>(destruction.menu)->Destroy();
    }
}

void DestroyMenu(void* payload) {
    auto& destruction = *static_cast<MenuDestruction*>(payload);
    auto* const menu = destruction.menu;
    static_cast<volatile UIWidgetMenu*>(menu)->table = NFS_AT(rdata_0089CEF4);
    destruction.armed = true;
    reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(&menu->itemHead)->Clear();
    destruction.armed = false;
    destruction.reply = reinterpret_cast<BaseScreen*>(menu)->Destroy();
}
}  // namespace

void UIWidgetMenu::Initialize(void* setup) {
    MenuConstruction construction{this, setup};
    platform::RunWithRuntimeCleanup(
        ConstructMenu, UnwindConstruction, &construction);
}

unsigned UIWidgetMenu::Destroy() {
    MenuDestruction destruction{this};
    platform::RunWithRuntimeCleanup(
        DestroyMenu, DestroyBaseOnUnwind, &destruction);
    // Native 528E6D..528E81 leaves the base destructor's EAX intact.
    return destruction.reply;
}
}  // namespace nfs::frontend

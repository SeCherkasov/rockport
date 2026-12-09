#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/widgets/feobject.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/messenger_overlay_screen.h"

#include "game/frontend/widgets/option_rows.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL LookupName(void*, const char*);
void* NFS_THISCALL FindByMatcher(void*, const void*);
namespace {
// Late virtual calls are derived policies, even when the native table's current
// targets are known. Only the observed slots are described here.
using Rebuild = void NFS_THISCALL(void*, int);
using IndexOf = int NFS_THISCALL(void*, void*);
using Refresh = void NFS_THISCALL(void*);
struct ScrollerPolicy {
    unsigned unk_00[9];
    IndexOf* indexOf;
    unsigned unk_28[6];
    Rebuild* rebuild;
};
struct ScreenPolicy {
    unsigned unk_00[3];
    Refresh* refresh;
};
static_assert(offsetof(ScrollerPolicy, indexOf) == 0x24);
static_assert(offsetof(ScrollerPolicy, rebuild) == 0x40);
static_assert(offsetof(ScreenPolicy, refresh) == 0xc);

struct NotificationConstruction {
    unsigned key;
    unsigned tag;
    unsigned table;
    const void* cleanupTag;
    IconPanelItem* volatile item = nullptr;
    volatile bool armed = false;
};
void ReleaseNotification(void* payload) {
    auto& state = *static_cast<NotificationConstruction*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.item);
    }
}
void ConstructNotification(void* payload) {
    auto& state = *static_cast<NotificationConstruction*>(payload);
    state.item = static_cast<IconPanelItem*>(::nfs::memory::runtime::Allocate(sizeof(IconPanelItem)));
    state.armed = true;  // Each native allocation has its own raw cleanup credit.
    if (state.item != nullptr) {
        state.item->Initialize(state.key, reinterpret_cast<void*>(state.tag), nullptr);
        static_cast<volatile IconPanelItem*>(state.item)->table = state.table;
    }
    state.armed = false;  // Adoption may itself unwind; it owns the item now.
}
}
void MessengerOverlayScreen::AddNotification(unsigned key, unsigned tag, unsigned table,
                                             const void* cleanupTag) {
    NotificationConstruction state{key, tag, table, cleanupTag};
    platform::RunWithRuntimeCleanup(ConstructNotification, ReleaseNotification, &state);
    menu.AppendOption(state.item);
}
void MessengerOverlayScreen::SetupNotifications() {
    AddNotification(0x23d40757u, 0x54020a7au, NFS_AT(rdata_0089CAA0, 0x10),
        reinterpret_cast<const void*>(NFS_AT(rdata_0089DF7C)));
    AddNotification(0x6b0c3634u, 0x98dce70cu, NFS_AT(rdata_0089CAA0, 0x18),
        reinterpret_cast<const void*>(NFS_AT(rdata_0089DF68)));
    AddNotification(0x56026748u, 0x972dd7edu, NFS_AT(rdata_0089CAA0, 0x20),
        reinterpret_cast<const void*>(NFS_AT(rdata_0089DF54)));
    AddNotification(0x9c0a19e0u, 0xc0bedf15u, NFS_AT(rdata_0089CAA0, 0x28),
        reinterpret_cast<const void*>(NFS_AT(rdata_0089DF40)));
    if ((Session()->flags & 0x40u) == 0) {
        AddNotification(0xda665928u, 0x8106d26au, NFS_AT(rdata_0089CAA0, 0x30),
            reinterpret_cast<const void*>(NFS_AT(rdata_0089DF28)));
    }
    // This is a second independent live read, following the fifth callback.
    if ((Session()->flags & 0x40u) == 0) {
        AddNotification(0x114f5968u, 0x4815fdbdu, NFS_AT(rdata_0089CAA0),
            reinterpret_cast<const void*>(NFS_AT(rdata_0089DF18)));
        AddNotification(0x3ba703b6u, 0x25c9afe9u, NFS_AT(rdata_0089CAA0, 8),
            reinterpret_cast<const void*>(NFS_AT(rdata_0089DF0C)));
    }
    PublishNotificationMode();
    DetachSelectedEntry();
}
void MessengerOverlayScreen::PublishNotificationMode() {
    auto* const fields = static_cast<volatile MessengerOverlayScreen*>(this);
    const int state = Session()->notificationState;
    int mode = state == 0 ? 5 : 0;
    if (state == 1) {
        using ModeFor = unsigned char(void*);
        const char* const package = fields->menu.base.packageName;
        mode = CodeAt<ModeFor>(0x00571e80u)(const_cast<char*>(package));
    }
    if (fields->menu.active != 0) {
        fields->menu.scroller.suspended = 0;
        fields->menu.selectionPending = 1;
        fields->menu.selectionRestored = 0;
        fields->menu.selectionWord = 0;
    }
    auto* const list = &menu.scroller;
    auto* const listPolicy = reinterpret_cast<volatile ScrollerPolicy*>(fields->menu.scroller.table);
    Rebuild* const rebuild = listPolicy->rebuild;
    rebuild(list, mode);
    Session()->notificationState = 1;
    auto* const screenPolicy = reinterpret_cast<volatile ScreenPolicy*>(fields->menu.base.table);
    Refresh* const refresh = screenPolicy->refresh;
    refresh(this);
}
void MessengerOverlayScreen::DetachSelectedEntry() {
    auto* const fields = static_cast<volatile MessengerOverlayScreen*>(this);
    void* const subject = fields->menu.scroller.selected;
    if (subject == nullptr) return;
    auto* const policy = reinterpret_cast<volatile ScrollerPolicy*>(fields->menu.scroller.table);
    IndexOf* const indexOf = policy->indexOf;
    if (indexOf(&menu.scroller, subject) != 1) return;  // Full native EAX.
    const char* const package = fields->menu.base.packageName;
    if (package == nullptr) return;
    void* const registry = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    void* const owner = LookupName(registry, package);
    if (owner == nullptr) return;
    void* const selection = FindByMatcher(owner, reinterpret_cast<const void*>(0x444969feu));
    if (selection == nullptr) return;
    void* const entry = static_cast<::nfs::frontend::FEObject*>(selection)->FindScript(reinterpret_cast<const void*>(0x7ab70d67u));
    if (entry == nullptr) return;
    static_cast<::nfs::frontend::FEObject*>(selection)->MakeScriptCurrent(entry, 0);
    static_cast<volatile OptionWidgetEntry*>(entry)->elapsed = 0;
}
}  // namespace nfs::frontend

#include "game/frontend/language/package_text.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "game/frontend/screens/messenger_overlay_screen.h"

#include "game/frontend/manager/manager.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
struct Construction {
    MessengerOverlayScreen* screen;
    void* setup;
    volatile bool baseArmed = false;
};
void ReleaseBase(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.baseArmed) {
        state.baseArmed = false;
        state.screen->menu.Destroy();
    }
}
void Construct(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const screen = state.screen;
    auto* const fields = static_cast<volatile MessengerOverlayScreen*>(screen);
    screen->menu.Initialize(state.setup);
    fields->menu.base.table = NFS_AT(rdata_0089E898);
    fields->refreshRequested = 0;
    fields->heldDialog = nullptr;
    static_cast<volatile FEManager*>(FEManager::Current())->allowControllerPromptsDuringSimulation = 1;
    const char* const package = fields->menu.base.packageName;
    state.baseArmed = true;  // 54AFC3, after the manager and package reads.
    using Caption = int(void*, unsigned, const void*);
    ::nfs::frontend::FormatPackageText(const_cast<char*>(package), 0x5e7b09c9u,
        reinterpret_cast<const char*>(NFS_AT(rdata_0089DFA0)));
    auto* const session = *reinterpret_cast<MessengerSessionView* volatile*>(NFS_AT(bss_0091CF90));
    const bool live = (static_cast<volatile MessengerSessionView*>(session)->flags & 0x40u) != 0;
    const char* const currentPackage = fields->menu.base.packageName;
    CodeAt<Caption>(0x00525220u)(const_cast<char*>(currentPackage), 0xb71b576du,
        reinterpret_cast<const void*>(live ? 0x03f6f2bfu : 0xca38d55fu));
    screen->SetupNotifications();
    state.baseArmed = false;
}
}
MessengerOverlayScreen* MessengerOverlayScreen::Initialize(void* setup) {
    Construction state{this, setup};
    platform::RunWithRuntimeCleanup(Construct, ReleaseBase, &state);
    return this;
}
volatile MessengerSessionView* MessengerOverlayScreen::Session() {
    return *reinterpret_cast<MessengerSessionView* volatile*>(NFS_AT(bss_0091CF90));
}

namespace {
static_assert(offsetof(MessengerOverlayScreen, menu) == 0);

__attribute__((naked, noipa, no_icf))
void NFS_THISCALL DestroyMessengerOverlayScreen(MessengerOverlayScreen*) {
    asm volatile("movl %[table], (%%ecx)\n\tjmp %P[base]"
        : : [table] "i"(NFS_AT(rdata_0089E898)),
            [base] "i"(&IconScrollerMenu::DestroyStorage) : "memory");
}

__attribute__((naked, noipa, no_icf))
MessengerOverlayScreen* NFS_THISCALL DeleteMessengerOverlayScreen(MessengerOverlayScreen*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&DestroyMessengerOverlayScreen, &memory::runtime::Release);
}

}  // namespace
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054b030, nfs::frontend::DestroyMessengerOverlayScreen);
NFS_DIAGNOSTIC_CODE(0x0054b030, nfs::frontend::DestroyMessengerOverlayScreen);
NFS_BIND_CODE(0x00556230, nfs::frontend::DeleteMessengerOverlayScreen);
NFS_DIAGNOSTIC_CODE(0x00556230, nfs::frontend::DeleteMessengerOverlayScreen);

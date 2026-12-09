#include "game/memory/scalar_deleting_entry.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "game/frontend/screens/online_race_menu.h"

#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
struct Construction {
    OnlineRaceMenu* screen;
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
    auto* const fields = static_cast<volatile OnlineRaceMenu*>(screen);
    screen->menu.Initialize(state.setup);
    const char* const package = fields->menu.base.packageName;
    state.baseArmed = true;  // 54B615, after the package load.
    fields->menu.base.table = NFS_AT(rdata_0089E8B8, 0x18);
    using Caption = int(void*, unsigned, const void*);
    CodeAt<Caption>(0x00525220u)(const_cast<char*>(package), 0xb71b576du,
        reinterpret_cast<const void*>(0xc5e9f93au));
    screen->SetupNotifications();
    *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091CA86)) = 0;
    state.baseArmed = false;
}
}
OnlineRaceMenu* OnlineRaceMenu::Initialize(void* setup) {
    Construction state{this, setup};
    platform::RunWithRuntimeCleanup(Construct, ReleaseBase, &state);
    return this;
}

namespace {
static_assert(offsetof(OnlineRaceMenu, menu) == 0);

__attribute__((naked, noipa, no_icf))
void NFS_THISCALL DestroyOnlineRaceMenu(OnlineRaceMenu*) {
    asm volatile("movl %[table], (%%ecx)\n\tjmp %P[base]"
        : : [table] "i"(NFS_AT(rdata_0089E8B8, 0x18)),
            [base] "i"(&IconScrollerMenu::DestroyStorage) : "memory");
}

__attribute__((naked, noipa, no_icf))
OnlineRaceMenu* NFS_THISCALL DeleteOnlineRaceMenu(OnlineRaceMenu*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&DestroyOnlineRaceMenu, &memory::runtime::Release);
}

}  // namespace
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054b670, nfs::frontend::DestroyOnlineRaceMenu);
NFS_DIAGNOSTIC_CODE(0x0054b670, nfs::frontend::DestroyOnlineRaceMenu);
NFS_BIND_CODE(0x0054b650, nfs::frontend::DeleteOnlineRaceMenu);
NFS_DIAGNOSTIC_CODE(0x0054b650, nfs::frontend::DeleteOnlineRaceMenu);

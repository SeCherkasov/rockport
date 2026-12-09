#include "game/memory/runtime_memory.h"
#include "game/frontend/online/online_mode_menu_screen.h"
#include "game/frontend/screens/settings_main_screen.h"
#include "game/frontend/screens/online_menu_factory.h"

#include "game/frontend/screens/online_race_menu.h"
#include "game/frontend/screens/messenger_overlay_screen.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
namespace {
enum class MenuKind { Race, Flag4, Flag10, Messenger };
struct CreationPlan {
    MenuKind kind;
    unsigned size;
    const void* cleanupTag;
};
CreationPlan ChooseMenu() {
    if (*reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091CA86)) != 0)
        return {MenuKind::Race, 0x14c, reinterpret_cast<const void*>(NFS_AT(rdata_008A0B64))};
    auto* const session = *reinterpret_cast<MessengerSessionView* volatile*>(NFS_AT(bss_0091CF90));
    const unsigned flags = static_cast<volatile MessengerSessionView*>(session)->flags;
    if ((flags & 0x10u) != 0)
        return {MenuKind::Flag4, 0x14c, reinterpret_cast<const void*>(NFS_AT(rdata_008A07F0))};
    if ((flags & 0x400u) != 0)
        return {MenuKind::Flag10, 0x148, reinterpret_cast<const void*>(NFS_AT(rdata_008A07C0))};
    return {MenuKind::Messenger, 0x150, reinterpret_cast<const void*>(NFS_AT(rdata_008A0B50))};
}
struct Creation {
    CreationPlan plan;
    void* const* setupCell;
    void* volatile block = nullptr;
    void* result = nullptr;
    volatile bool armed = false;
};
void ReleaseBlock(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
void ConstructMenu(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    state.block = ::nfs::memory::runtime::Allocate(state.plan.size);
    state.armed = true;  // Save raw allocation before arming, including null.
    void* const block = state.block;
    if (block != nullptr) {
        void* const setup = *static_cast<void* const volatile*>(state.setupCell);
        switch (state.plan.kind) {
        case MenuKind::Race:
            state.result = static_cast<OnlineRaceMenu*>(block)->Initialize(setup);
            break;
        case MenuKind::Flag4:
            state.result = SettingsMainScreen::Initialize(static_cast<SettingsMainScreen*>(block), setup);
            break;
        case MenuKind::Flag10:
            state.result = static_cast<OnlineModeMenuScreen*>(block)->Initialize(setup);
            break;
        case MenuKind::Messenger:
            state.result = static_cast<MessengerOverlayScreen*>(block)->Initialize(setup);
            break;
        }
    }
    state.armed = false;
}
}
void* OnlineMenuFactory::Create(void* const& setup) {
    Creation state{ChooseMenu(), &setup};
    platform::RunWithRuntimeCleanup(ConstructMenu, ReleaseBlock, &state);
    return state.result;
}
}  // namespace nfs::frontend

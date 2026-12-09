#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/online_race_menu.h"
#include "game/frontend/packages/package_manager.h"

#include "game/frontend/engine/fengine.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
bool OnlineRaceMenu::IsOnScreenStack() {
    const char* const name = reinterpret_cast<const char*>(NFS_AT(rdata_0089DDF4));
    if (*reinterpret_cast<volatile int*>(NFS_AT(bss_0091D218)) > 0) {
        void* const table = FEPackageManager::Current();
        using Lookup = void* NFS_THISCALL(void*, const void*);
        return CodeAt<Lookup>(0x00591d90u)(table, name) != nullptr;
    }
    void* const registry = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    auto* const owner = *static_cast<FEngine* volatile*>(registry);
    return owner->activePackages.FindByName(name) != nullptr;
}
bool OnlineRaceMenu::PrepareMessageTransition(volatile OnlineRaceMessage& arguments) {
    const bool covered = IsOnScreenStack();
    // 53CE52: lookup may call back and change any original argument cell.
    const unsigned message = arguments.message;
    if (!covered) {
        const unsigned fourth = arguments.fourth;
        const unsigned third = arguments.third;
        void* const payload = arguments.payload;
        HandleListPageMessage_587d30(this, message, payload, third, fourth);
    }
    if (message == 0x6481273eu) {
        static_cast<volatile OnlineRaceMenu*>(this)->menu.scroller.inputLive = 1;
    }
    return message == 0x911ab364u;
}
}  // namespace nfs::frontend

extern "C" bool OnlineRaceDispatch(nfs::frontend::OnlineRaceMenu*,
                                   volatile nfs::frontend::OnlineRaceMessage*)
    __asm__("nfs_online_race_dispatch");
extern "C" bool OnlineRaceDispatch(nfs::frontend::OnlineRaceMenu* screen,
                                   volatile nfs::frontend::OnlineRaceMessage* arguments) {
    return screen->PrepareMessageTransition(*arguments);
}

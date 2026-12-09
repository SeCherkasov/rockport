#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/online/online_connection_flow.h"
#include "game/frontend/screens/main_menu_screen.h"

#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net { void OpenPool_78ae80(); }
namespace nfs::str { unsigned HashUpperUnsigned(const char*); }

namespace nfs::frontend {
namespace {

// 55A09C leaves Cancel's argument cell live across the owner query.
__attribute__((naked, noinline)) void CancelCurrentSession() {
    asm volatile(
        "pushl $0\n\t"
        "call " NFS_ASM_CODE(8003488) "\n\t"  // 0x7A1FA0
        "movl %eax, %ecx\n\t"
        "call " NFS_ASM_CODE(8033472) "\n\t"  // 0x7A94C0, RET4
        "ret\n\t");
}
}

void MainMenuScreen::ToggleStatistics() {
    void* const database = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
    if (static_cast<volatile unsigned char*>(database)[3] == 0) return;
    auto* const fields = static_cast<volatile MainMenuScreen*>(this);
    const char* const script = reinterpret_cast<const char*>(fields->statisticsVisible != 0
        ? NFS_AT(rdata_0089EE14) : NFS_AT(rdata_0089EE00));
    const char* const package = fields->menu.base.packageName;
    void* const screens = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    const unsigned key = str::HashUpperUnsigned(script);
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(screens), key, package, -4, 0xff);
    fields->statisticsVisible = fields->statisticsVisible == 0 ? 1 : 0;
}

const char* MainMenuScreen::ReturnDestination() {
    auto* const fields = static_cast<volatile MainMenuScreen*>(this);
    if (fields->menu.pendingMessage != 0x0c407210u) return nullptr;
    void* const database = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
    auto* const selection = static_cast<volatile unsigned char*>(database) + 0x12c;
    if ((*selection & 1u) != 0)
        return reinterpret_cast<const char*>(NFS_AT(rdata_0089D1F0));
    const unsigned bits = *reinterpret_cast<volatile unsigned*>(selection);
    if ((bits & 0x100u) != 0 || (bits & 4u) != 0 || (bits & 0x10u) != 0)
        return reinterpret_cast<const char*>(NFS_AT(rdata_0089D1F0));
    if ((bits & 0x80u) != 0) return reinterpret_cast<const char*>(NFS_AT(rdata_0089E418));
    if ((bits & 2u) != 0) return reinterpret_cast<const char*>(NFS_AT(rdata_0089CE1C));
    if ((bits & 0x40u) != 0) return reinterpret_cast<const char*>(NFS_AT(rdata_0089AE38));
    if ((bits & 8u) != 0) {
        const char* const package = fields->menu.base.packageName;
        void* const screens = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(screens), 0xd05fc3a3u, package, -1, 0xff);
        return nullptr;
    }
    if ((bits & 0x20u) != 0) return reinterpret_cast<const char*>(NFS_AT(rdata_0089EDEC));
    return nullptr;
}

const char* MainMenuScreen::HandleMessage(unsigned message, unsigned first,
                                         unsigned second, unsigned third) {
    // The base receives copies, while this owner keeps the original message key.
    menu.HandleMessage(message, reinterpret_cast<void*>(first), second, third);
    switch (message) {
        case 0xc519bfc4u:
            ToggleStatistics();
            break;
        case 0x34dc1bcfu:
            return reinterpret_cast<const char*>(NFS_AT(rdata_0089AE54));
        case 0x1265ece9u:
            CancelCurrentSession();
            break;
        case 0xc6c6b68fu: {
            net::OpenPool_78ae80();
            const char* const package = static_cast<volatile MainMenuScreen*>(this)->menu.base.packageName;
            connection_flow_entries::Create(const_cast<char*>(package));
            break;
        }
        case 0xd05fc3a3u: {
            void* const state = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CB20));
            using Leave = void NFS_THISCALL(void*, int);
            CodeAt<Leave>(0x005268b0u)(state, 0);
            break;
        }
        case 0xe1fde1d1u:
            return ReturnDestination();
        default:
            break;
    }
    return nullptr;
}
}  // namespace nfs::frontend

extern "C" const char* MainMenuDispatch(nfs::frontend::MainMenuScreen*, const volatile unsigned*)
    __asm__("nfs_main_menu_dispatch");

extern "C" const char* MainMenuDispatch(nfs::frontend::MainMenuScreen* screen,
                                       const volatile unsigned* arguments) {
    const unsigned third = arguments[3];
    const unsigned first = arguments[1];
    const unsigned message = arguments[0];
    const unsigned second = arguments[2];
    return screen->HandleMessage(message, first, second, third);
}

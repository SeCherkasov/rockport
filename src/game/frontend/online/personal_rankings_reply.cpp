#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/online/personal_rankings_screen.h"
#include "game/net/accounts/personarecord.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
template<class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T>
T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}
inline void* Hub() { return Global<void*>(NFS_AT(publishedFrontendController)); }
inline void Post(unsigned key, void* target, int third, int fourth) {
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(Hub()), key,
        static_cast<const char*>(static_cast<const void*>(target)), third, fourth);
}

}  // namespace

// Finish the statistics reply on the screen supplied by its own request.
// Status is visible before optional reply loading. The package is read again
// after the availability callback before posting Retry; do not capture it early.
void OnlinePersonalRankingsScreen::ReceiveStatistics(
    void* record, OnlinePersonalRankingsScreen* screen) {
    screen->status = At<unsigned>(record, 0xc);
    if (Global<char>(NFS_AT(bss_0091CA87)) != 0 || NFS_OBJ(bss_0091CA88, .field_00) != 0) {
        ::nfs::net::PersonaRecord::LoadReply(
            reinterpret_cast<::nfs::net::PersonaRecord*>(
                screen->rankingsStorage),
            static_cast<const char*>(At<void*>(record, 0x10)));
    }
    if (::nfs::CodeAt<int(void*, int)>(0x0045cd30u)(const_cast<char*>(screen->base.packageName),
                                                        1) != 0) {
        Post(0x4ebed0a1u, const_cast<char*>(screen->base.packageName), -1, 0xff);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00523be0, nfs::frontend::OnlinePersonalRankingsScreen::ReceiveStatistics);
NFS_DIAGNOSTIC_CODE(0x00523be0, nfs::frontend::OnlinePersonalRankingsScreen::ReceiveStatistics);

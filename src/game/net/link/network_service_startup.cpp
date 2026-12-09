#include "core/original_data/shared/angular_and_sample_constants.h"
#include "game/net/rooms/request_storage.h"
#include "game/net/link/network_link_runtime.h"
#include "game/net/link/reporting_runtime.h"
#include "game/net/rooms/lobby_channel_subscription.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/rooms/lobbychat.h"
#include "game/net/platform/registryruntimeprefix.h"
#include "game/net/sessions/sessionrecords.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
void* OnceObject_7939a0();
}
namespace nfs::sweep04 { void* GetSingleton_79a9e0(); }
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
void* GetSingleton_799f50();
void* GetSingleton_796d30();
}

namespace nfs::net {
namespace {
// Each negative result refuses the attempt without stopping earlier services.
// The getters remain fresh, including the second LobbyCore lookup under lock.
bool StartLobbyServices() {
    if (LobbyCore::StartQueryService(LobbyCore::Global()) < 0)
        return false;

    if (RosterOwnerPrefix::Open(RosterOwnerPrefix::Instance()) < 0)
        return false;

    if (RegistryRuntimePrefix::OpenRoomSearch(
            static_cast<RegistryRuntimePrefix*>(sweep13::GetSingleton_79bac0())) < 0)
        return false;
    if (LobbyChat::ListenChat(
            static_cast<LobbyChat*>(sweep04::GetSingleton_79a9e0())) < 0)
        return false;

    sweep13::GetSingleton_799f50();
    sweep13::GetSingleton_796d30();
    OnceObject_7939a0();
    return LobbyChannelSubscription::Open(LobbyChannelSubscription::Global()) >= 0;
}
} // namespace

int NetworkLinkRuntime::StartOnlineServices() {
    // First-use construction precedes the lock, even for nested attempts.
    LobbyCore::Global();
    void* const guard = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    void* const counter = reinterpret_cast<void*>(NFS_AT(lobbyRequestCounter));
    thread::SystemMutex::Lock(guard);
    platform::InterlockedIncrement(counter);

    const bool started = StartLobbyServices();
    if (started) {
        // Native holds this unsigned byte before the reporting getter runs.
        const unsigned char platformId = *reinterpret_cast<const volatile unsigned char*>(
            NFS_AT(lobbySharedLimits));
        ReportingRuntimePrefix* const reporting = ReportingRuntime::Global();
        StartReporting(reporting, platformId, 0, 0);
    }

    // Both normal exits balance this invocation; no once-only state or unwind
    // cleanup is added to the native counter/lock protocol.
    platform::InterlockedDecrement(counter);
    thread::SystemMutex::Unlock(guard);
    return started ? 0 : -1;
}
} // namespace nfs::net

NFS_BIND_CODE(0x007a01c0, nfs::net::NetworkLinkRuntime::StartOnlineServices);
NFS_DIAGNOSTIC_CODE(0x007a01c0, nfs::net::NetworkLinkRuntime::StartOnlineServices);

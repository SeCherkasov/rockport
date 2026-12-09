#include "game/net/rooms/request_storage.h"
#include "game/net/link/network_link_runtime.h"
#include "game/net/link/reporting_runtime.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/rooms/lobby_channel_subscription.h"
#include "game/net/sessions/sessionrecords.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend { void* SingletonAt9b4c08(); }
namespace nfs::memory { void HeapFree(void*); }
namespace nfs::net {
void NFS_THISCALL ClosePeerSession_790df0(void*);
void NFS_THISCALL DrainList_793b50(void*);
void NFS_THISCALL DrainNodeList_7983d0(void*);
void NFS_THISCALL LobbyCore_Reset(void*);
void NFS_THISCALL Reset_79b890(void*);
void* OnceObject_7939a0();
}
namespace nfs::straight { void NFS_THISCALL ZeroHeader_78e7d0(void*); }
namespace nfs::sweep04 {
void NFS_THISCALL ResetTableUsingSingleton_795060(void*);
void* GetSingleton_79a9e0();
}
namespace nfs::sweep13 {
void NFS_THISCALL RemoveTaggedNode_79c410(void*);
void* GetSingleton_796d30();
void* GetSingleton_799f50();
void* GetSingleton_79bac0();
}

namespace nfs::net {
void NetworkLinkRuntime::StopLobbyServices() {
    void* const section = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    auto* const counter = reinterpret_cast<volatile long*>(NFS_AT(lobbyRequestCounter));
    thread::SystemMutex::Lock(section);
    platform::InterlockedIncrement(counter);

    StopReporting(ReportingRuntime::Global());
    Reset_79b890(sweep13::GetSingleton_79bac0());
    auto* const roster = RosterOwnerPrefix::Instance();
    sweep13::RemoveTaggedNode_79c410(roster);
    FillWords(&roster->member_08, 0u, 0x19du);
    static_cast<volatile RosterRecordPrefix*>(&roster->member_08)->field_00 = 0xffffffffu;

    LobbyChannelSubscription::Close(LobbyChannelSubscription::Global());
    DrainNodeList_7983d0(sweep04::GetSingleton_79a9e0());
    sweep04::ResetTableUsingSingleton_795060(sweep13::GetSingleton_799f50());

    auto* const cache = static_cast<PersonaRecordCache::Storage*>(sweep13::GetSingleton_796d30());
    auto& fields = *static_cast<volatile PersonaRecordCache::Storage*>(cache);
    DrainList_793b50(cache);
    fields.field_08 = 0;
    fields.field_228 = 0;
    straight::ZeroHeader_78e7d0(&cache->member_08.field_10);
    straight::ZeroHeader_78e7d0(&cache->member_08.field_170);
    // Native captures the allocation before clearing the adjacent flag.
    char* const allocation = fields.field_230;
    fields.field_22c = 0;
    memory::HeapFree(allocation);
    fields.field_230 = nullptr;

    *static_cast<volatile unsigned char*>(OnceObject_7939a0()) = 0;
    const unsigned profile = *reinterpret_cast<const volatile unsigned*>(NFS_AT(bss_0091CF90));
    const unsigned flags = *reinterpret_cast<const volatile unsigned*>(profile + 0x12c);
    if ((flags & 0x40u) == 0)
        ClosePeerSession_790df0(frontend::SingletonAt9b4c08());

    LobbyCore_Reset(LobbyCore::Global());
    platform::InterlockedDecrement(counter);
    thread::SystemMutex::Unlock(section);
}
} // namespace nfs::net

NFS_BIND_CODE(0x0079f450, nfs::net::NetworkLinkRuntime::StopLobbyServices);
NFS_DIAGNOSTIC_CODE(0x0079f450, nfs::net::NetworkLinkRuntime::StopLobbyServices);

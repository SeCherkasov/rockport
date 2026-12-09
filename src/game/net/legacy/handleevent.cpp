#include "game/net/rooms/request_storage.h"
#include "game/net/sessions/reporting_session_roster.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/net/link/reporting_runtime.h"
#include "game/net/sessions/reporting_session.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "game/net/legacy/reportingprefix.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {

void NFS_THISCALL CountThrees_78c490(void* self);
void NFS_THISCALL PublishLocked_799fe0(void* self);
}  // namespace nfs::net
namespace nfs::sweep13 {
void* GetSingleton_796d30();
void* GetSingleton_79bac0();
}  // namespace nfs::sweep13



// HandleEvent, EA library unit 02.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x007EC1BD / 0x007EC1C8 -- RealSystem::Mutex Lock/Unlock, thiscall, `ret`.
using MutexFn79df40 = void NFS_THISCALL(void* self);
// Import slots 0x0089009C / 0x008900A0 -- InterlockedIncrement/Decrement.
using InterlockedFn79df40 = long NFS_STDCALL(long* counter);
// 0x00794F80 / 0x0079CA30 -- cdecl, no arguments, answer an object.
using SingletonFn79df40 = void*();

constexpr auto kGuard79df40 = NFS_DATA_LOCATION(lobbyRequestMutex);
constexpr auto kCounter79df40 = NFS_DATA_LOCATION(lobbyRequestCounter);

void Take79df40(unsigned guard = NFS_LOCATION_ADDRESS(kGuard79df40),
                unsigned counter = NFS_LOCATION_ADDRESS(kCounter79df40)) {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(guard));
    ::nfs::platform::InterlockedIncrement(
        reinterpret_cast<long*>(counter));
}

void Drop79df40(unsigned guard = NFS_LOCATION_ADDRESS(kGuard79df40),
                unsigned counter = NFS_LOCATION_ADDRESS(kCounter79df40)) {
    ::nfs::platform::InterlockedDecrement(
        reinterpret_cast<long*>(counter));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(guard));
}

}  // namespace

namespace {
// 0x0078C490 / 0x0079D3F0 / 0x00799FE0 -- thiscall, no stack words.
using Plain79f0e0Fn = void NFS_THISCALL(void* self);
// 0x0083C880 -- cdecl, four stack words, bare `ret`.
// 0x00793340 -- thiscall, seven stack words, `ret 0x1c`.
// Handler kept at +0x4 of 0x0079F090's object, cdecl (`add esp,0xc`).
using Handler79f0e0Fn = void(void* first, void* record, void* context);
}  // namespace

// 0x0079F0E0, 352 bytes. Browser event handler. Touches the event
// (0x0085CE00); a record whose +0x4 is zero recounts (0x0078C490) and
// republishes (0x0079D3F0). A record with +0x4 == 2 and +0xC == 3 reads
// the 'sess' (0x80 bytes) and 'cnon' (0x10 bytes) keys of the session
// (0x0085CE10), formats "SESS" and "PLATPARAMS" into a 0x100-byte text
// (0x0083C880), links it under key 'gets' with callback 0x00794FF0
// (0x00793340, under the 0x009B441C lock) and kicks 0x00799FE0. Last, the
// handler at +0x4 of the object hears the event. cdecl, bare `ret`.
void HandleEvent_79f0e0(void* event, void* record) {
    ReportingSessionRoster::LocateTable(event);
    void* const self = ::nfs::net::ReportingRuntime::Global();
    if (At<int>(record, 0x4) == 0) {
        ::nfs::Named<Plain79f0e0Fn>(&::nfs::net::CountThrees_78c490)(self);
        void* const lobby = ::nfs::Named<SingletonFn79df40>(&::nfs::sweep13::GetSingleton_796d30)();
        ::nfs::net::PersonaRecordCache::PublishCeField(static_cast<::nfs::net::PersonaRecordCache::Storage*>(lobby));
    }
    if (At<int>(record, 0x4) == 2 && At<int>(record, 0xc) == 3) {
        unsigned session[0x20];
        ::nfs::FillWords(session, 0u, 0x20u);
        ReportingSession::ReadProperty(static_cast<ReportingSession*>(
            static_cast<ReportingRuntimePrefix*>(self)->field_00),
                                               0x73657373u, session, 0x80);
        unsigned nonce[4];
        nonce[0] = 0u;
        nonce[1] = 0u;
        nonce[2] = 0u;
        nonce[3] = 0u;
        ReportingSession::ReadProperty(static_cast<ReportingSession*>(
            static_cast<ReportingRuntimePrefix*>(self)->field_00),
                                               0x6e6f6e63u, nonce, 0x10);
        unsigned text[0x40];
        ::nfs::FillWords(text, 0u, 0x40u);
        char* const line = reinterpret_cast<char*>(text);
        ::nfs::net::PutEscapedParameter(
            line, 0x100, reinterpret_cast<const char*>(NFS_AT(rdata_008B7130)),
            reinterpret_cast<const char*>(session));
        ::nfs::net::PutEscapedParameter(
            line, 0x100, reinterpret_cast<const char*>(NFS_AT(rdata_008B7124)),
            reinterpret_cast<const char*>(nonce));
        Take79df40();
        void* const owner = ::nfs::net::LobbyCore::Global();
        ::nfs::net::PendingRequestList::AllocateAndLink(owner, 0x67736574u, line,
            reinterpret_cast<unsigned>(&::nfs::net::LobbyCore::CompletePendingRequest), nullptr, 0u, 0u, 0);
        Drop79df40();
        void* const browser = ::nfs::Named<SingletonFn79df40>(&::nfs::sweep13::GetSingleton_79bac0)();
        ::nfs::Named<Plain79f0e0Fn>(&::nfs::net::PublishLocked_799fe0)(browser);
    }
    Handler79f0e0Fn* const handler = At<Handler79f0e0Fn*>(&static_cast<ReportingRuntimePrefix*>(self)->field_04, 0u);
    if (handler != nullptr) {
        handler(event, record, static_cast<ReportingRuntimePrefix*>(self)->field_08);
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079f0e0, nfs::net::HandleEvent_79f0e0);
NFS_DIAGNOSTIC_CODE(0x0079f0e0, nfs::net::HandleEvent_79f0e0);

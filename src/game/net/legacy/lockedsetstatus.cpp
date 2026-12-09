#include "game/net/rooms/request_storage.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net
namespace nfs::sweep13 {
void* GetSingleton_796d30();
}  // namespace nfs::sweep13



// SetStatus, EA library unit 01.

namespace nfs::net {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x0079A190, 62 bytes. Under the lock at 0x009B441C and with the counter
// at 0x009B4438 raised (InterlockedIncrement, import 0x0089009C), sets the
// status of the singleton 0x00796D30 (0x00799DF0, thiscall); the argument
// pushed before the singleton call belongs to that later call. stdcall,
// ret 0x4.
using Lock79a190Fn = void NFS_THISCALL(void* self);
using Interlocked79a190Fn = long NFS_STDCALL(long* value);
using Singleton79a190Fn = void*();
using SetStatus79a190Fn = void NFS_THISCALL(void* self, int value);

void NFS_STDCALL SetStatus_79a190(int value) {
    void* const lock = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    long* const counter = reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter));
    ::nfs::thread::SystemMutex::Lock(lock);
    ::nfs::platform::InterlockedIncrement(counter);
    void* const singleton = ::nfs::Named<Singleton79a190Fn>(&::nfs::sweep13::GetSingleton_796d30)();
    ::nfs::net::PersonaRecordCache::SetStatus(static_cast<::nfs::net::PersonaRecordCache::Storage*>(singleton), value);
    ::nfs::platform::InterlockedDecrement(counter);
    ::nfs::thread::SystemMutex::Unlock(lock);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079a190, nfs::net::SetStatus_79a190);
NFS_DIAGNOSTIC_CODE(0x0079a190, nfs::net::SetStatus_79a190);

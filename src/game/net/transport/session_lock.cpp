#include "game/net/transport/session_lock.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/imports.h"
#include "game/net/transport/transport_cleanup_state.h"

namespace nfs::net {
namespace {
// The existing platform adapters stay behind the same import slots. Section
// operations have an opaque physical EAX reply, even when the OS API is void.
using SectionCall = unsigned NFS_STDCALL(void*);
using ExchangeCall = int NFS_STDCALL(void*, int);
using ThreadCall = unsigned NFS_STDCALL();
template <class Fn>
__attribute__((always_inline)) inline Fn* Import(unsigned slot) {
    return *reinterpret_cast<Fn**>(slot);
}
}

// Keep the chosen record private across callbacks, independently of the
// caller's original argument cell.
__attribute__((noipa)) SessionLock& SessionLock::Choose(void* record) {
    return *static_cast<SessionLock*>(record != nullptr ? record :
        ::nfs::OpaqueAt(DefaultTransportLockAddress()));
}
void* SessionLock::Section() {
    return reinterpret_cast<unsigned char*>(this) + 0xc;
}
void SessionLock::ClearOwnership() {
    ownerThread = 0u;
    recursion = 0u;
    claimed = 0u;
}

// A caller managing two sections can hold the same import across both calls.
void SessionLock::InitializeWith(SectionOperation& initialize) {
    ClearOwnership();
    initialize(Section());
}

void SessionLock::DestroyWith(SectionOperation& destroy) {
    claimed = 0u;
    destroy(Section());
}

// 84BCC0: all three prefix stores precede initialization of the section.
unsigned SessionLock::Initialize(void* record) {
    SessionLock& lock = Choose(record);
    lock.ClearOwnership();
    return Import<SectionCall>(NFS_IMPORT_AT(InitializeCriticalSection))(lock.Section());
}

// 84BCF0: destruction clears only the exchange word, not owner or depth.
unsigned SessionLock::Destroy(void* record) {
    SessionLock& lock = Choose(record);
    lock.claimed = 0u;
    return Import<SectionCall>(NFS_IMPORT_AT(DeleteCriticalSection))(lock.Section());
}

// 84BD10: recursive, newly claimed and busy are distinct native paths.
int SessionLock::TryAcquire(void* record) {
    SessionLock& lock = Choose(record);
    ThreadCall* const threadId = Import<ThreadCall>(NFS_IMPORT_AT(GetCurrentThreadId));
    const unsigned current = threadId();
    if (lock.ownerThread != current) {
        if (Import<ExchangeCall>(NFS_IMPORT_AT(InterlockedExchange))(
                const_cast<unsigned*>(&lock.claimed), 1) != 0) {
            return 0;
        }
        Import<SectionCall>(NFS_IMPORT_AT(EnterCriticalSection))(lock.Section());
        lock.ownerThread = threadId();
    }
    lock.recursion = lock.recursion + 1u;
    return 1;
}

// 84BDF0: an unsigned depth above one only decrements; zero also releases.
unsigned SessionLock::Release(void* record) {
    SessionLock& lock = Choose(record);
    const unsigned depth = lock.recursion;
    if (depth > 1u) {
        lock.recursion = depth - 1u;
        return reinterpret_cast<unsigned>(&lock);
    }
    lock.ClearOwnership();
    return Import<SectionCall>(NFS_IMPORT_AT(LeaveCriticalSection))(lock.Section());
}
}  // namespace nfs::net

NFS_BIND_CODE(0x0084bcc0, nfs::net::SessionLock::Initialize);
NFS_DIAGNOSTIC_CODE(0x0084bcc0, nfs::net::SessionLock::Initialize);
NFS_BIND_CODE(0x0084bcf0, nfs::net::SessionLock::Destroy);
NFS_DIAGNOSTIC_CODE(0x0084bcf0, nfs::net::SessionLock::Destroy);
NFS_BIND_CODE(0x0084bd10, nfs::net::SessionLock::TryAcquire);
NFS_DIAGNOSTIC_CODE(0x0084bd10, nfs::net::SessionLock::TryAcquire);
NFS_BIND_CODE(0x0084bdf0, nfs::net::SessionLock::Release);
NFS_DIAGNOSTIC_CODE(0x0084bdf0, nfs::net::SessionLock::Release);

#include "game/net/transport/socket_event_service.h"
#include "game/runtime/security_cookie_storage.h"
#include "platform/imports.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/transport/cleanup_callbacks.h"
#include "game/net/transport/socket_address_configuration.h"
#include "game/net/transport/socketrecordprefix.h"
#include "game/net/transport/session_lock.h"
#include "platform/clock.h"
#include "platform/threads.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
int NFS_STDCALL WSAGetLastError_862116();
int NFS_STDCALL WSAGetOverlappedResult_862152(unsigned socket, void* overlapped,
    unsigned* transferred, int wait, unsigned* flags);
int NFS_STDCALL WSAResetEvent_862146(void* event);
int NFS_STDCALL WSASetEvent_86216a(void* event);
int NFS_STDCALL Shutdown_862164(unsigned socket, int how);
int NFS_STDCALL CloseSocket_86215e(unsigned socket);
int NFS_STDCALL WSACleanup_8621c4();

namespace {
template<class T> volatile T& Slot(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& Field(SocketRecordPrefix* record, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned char*>(record) + offset);
}
constexpr auto kHead = NFS_DATA_LOCATION(bss_009C36FC);
constexpr auto kRunning = NFS_DATA_LOCATION(bss_009C370C);
constexpr auto kPending = NFS_DATA_LOCATION(data_0090D3DC);
constexpr auto kEvent = NFS_DATA_LOCATION(bss_009C3710);

using CreateEventFn = void* NFS_STDCALL(void*, int, int, const char*);
using ThreadCallback = unsigned NFS_PLATFORM_CALL(void*);
using CreateThreadFn = void* NFS_STDCALL(void*, unsigned, ThreadCallback*, void*, unsigned, unsigned*);
using PriorityFn = int NFS_STDCALL(void*, int);
using CloseHandleFn = int NFS_STDCALL(void*);
using StartupFn = int NFS_STDCALL(unsigned short, void*);
using WaitFn = int NFS_STDCALL(unsigned, const void*, int, unsigned, int);

// Native S+C is thread-id, S+10..S+19F is WSADATA, S+1A4 is cookie.
struct StartupScratch {
    unsigned threadId;
    unsigned data[100];
    unsigned unk_194;
    volatile unsigned cookie;
};
static_assert(sizeof(StartupScratch) == 0x19c);
static_assert(offsetof(StartupScratch, data) == 4);
static_assert(offsetof(StartupScratch, cookie) == 0x198);
}

void SocketEventService::Start(int priority) {
    StartupScratch frame;
    frame.cookie = Slot<unsigned>(NFS_ADDR(::nfs::runtime::SecurityCookieWord()));
    TransportCleanupCallbacks::Start(priority);
    TransportCleanupCallbacks::Register(reinterpret_cast<void*>(&SocketRecordPrefix::SweepTimers),
                   reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kHead)));
    ::nfs::ZeroWordsBlock(frame.data, 100u);
    SocketAddressConfiguration::Reset();
    ::nfs::CodeAt<StartupFn>(0x00862158u)(2u, frame.data);
    const volatile unsigned char* const version =
        reinterpret_cast<const volatile unsigned char*>(frame.data);
    // The native halfword load is a single read, followed by a byte swap.
    unsigned short versionWord;
    __asm__ volatile("movw %1, %0" : "=r"(versionWord)
        : "m"(*reinterpret_cast<const volatile unsigned short*>(version)) : "memory");
    Slot<unsigned>(NFS_AT(bss_009C36F8)) =
        (static_cast<unsigned>(versionWord & 0xffu) << 8) | (versionWord >> 8);
    void* const event = Slot<CreateEventFn*>(NFS_IMPORT_AT(CreateEventA))(nullptr, 0, 0, nullptr);
    Slot<void*>(NFS_LOCATION_ADDRESS(kEvent)) = event;
    Slot<unsigned>(NFS_LOCATION_ADDRESS(kRunning)) = 1;
    void* const thread = Slot<CreateThreadFn*>(NFS_IMPORT_AT(CreateThread))(
        nullptr, 0, &ThreadEntry, nullptr, 0, &frame.threadId);
    Slot<void*>(NFS_LOCATION_ADDRESS(kRunning)) = thread;
    if (thread != nullptr) {
        Slot<PriorityFn*>(NFS_IMPORT_AT(SetThreadPriority))(thread, priority);
        Slot<CloseHandleFn*>(NFS_IMPORT_AT(CloseHandle))(Slot<void*>(NFS_LOCATION_ADDRESS(kRunning)));
    }
    ::nfs::runtime::StackCookie::CheckNative(frame.cookie);
}

void SocketEventService::PollRecord(SocketRecordPrefix* record,
                                   void* volatile* slots, unsigned& filled) {
    const int kind = Field<int>(record, 0xc);
    if (kind != 2 && kind != 3) { return; }
    void* const guard = reinterpret_cast<unsigned char*>(record) + 0x64;
    SessionLock::Acquire(guard);
    if (Field<int>(record, 0x98) <= 0) {
        slots[filled] = Field<void*>(record, 0x60);
        const unsigned char pending = Field<unsigned char>(record, 0xa8);
        ++filled;
        if (pending == 1) {
            const unsigned socket = Field<unsigned>(record, 0x18);
            const int done = WSAGetOverlappedResult_862152(socket,
                reinterpret_cast<unsigned char*>(record) + 0x50,
                const_cast<unsigned*>(&Field<unsigned>(record, 0x98)), 0,
                const_cast<unsigned*>(&Field<unsigned>(record, 0xa4)));
            if (done == 1) {
                Field<unsigned char>(record, 0xa8) = 0;
                SocketRecordPrefix::CompleteReceive(record);
            } else if (WSAGetLastError_862116() != 0x3e4) {
                Field<unsigned char>(record, 0xa8) = 0;
            }
        }
        SocketRecordPrefix::PostReceive(record);
    }
    SessionLock::Release(guard);
}

void SocketEventService::ResetKnownEvent(void* volatile* slots, int index) {
    SessionLock::Acquire(nullptr);
    SocketRecordPrefix* walk = Slot<SocketRecordPrefix*>(NFS_LOCATION_ADDRESS(kHead));
    bool known = false;
    if (walk != nullptr) {
        void* const selected = slots[index];
        do {
            if (Field<void*>(walk, 0x60) == selected) { known = true; break; }
            walk = Field<SocketRecordPrefix*>(walk, 0);
        } while (walk != nullptr);
    }
    if (index == 0 || known) { WSAResetEvent_862146(slots[index]); }
    SessionLock::Release(nullptr);
}

// 84AE19 publishes the raw cdecl Pump (84AC10). CreateThread instead
// requires a callback with one callee-cleaned argument on both platforms.
unsigned NFS_PLATFORM_CALL SocketEventService::ThreadEntry(void*) {
    Pump();
    return 0u;
}

void SocketEventService::Pump() {
    void* volatile slots[0x40];
    ::nfs::ZeroWordsBlock(const_cast<void**>(slots), 0x40u);
    unsigned running = Slot<unsigned>(NFS_LOCATION_ADDRESS(kRunning));
    Slot<unsigned>(NFS_LOCATION_ADDRESS(kPending)) = 1;
    while (running != 0) {
        SessionLock::Acquire(nullptr);
        SocketRecordPrefix* record = Slot<SocketRecordPrefix*>(NFS_LOCATION_ADDRESS(kHead));
        slots[0] = Slot<void*>(NFS_LOCATION_ADDRESS(kEvent));
        unsigned filled = 1;
        while (record != nullptr && filled < 0x40u) {
            PollRecord(record, slots, filled);
            record = Field<SocketRecordPrefix*>(record, 0);
        }
        SessionLock::Release(nullptr);
        const int index = ::nfs::CodeAt<WaitFn>(0x0086214cu)(filled,
            const_cast<void**>(slots), 0, 0xffffffffu, 0);
        if (index >= 0 && static_cast<unsigned>(index) < filled) {
            ResetKnownEvent(slots, index);
        }
        running = Slot<unsigned>(NFS_LOCATION_ADDRESS(kRunning));
    }
    Slot<unsigned>(NFS_LOCATION_ADDRESS(kPending)) = 0;
}

void SocketEventService::DrainLiveRecords(SocketRecordPrefix* record) {
    while (record != nullptr) {
        const unsigned socket = Field<unsigned>(record, 0x18);
        if (SocketRecordPrefix::Retire(record) >= 0) {
            Shutdown_862164(socket, 2);
            CloseSocket_86215e(socket);
        }
        record = Slot<SocketRecordPrefix*>(NFS_LOCATION_ADDRESS(kHead));
    }
}

int SocketEventService::Stop() {
    TransportCleanupCallbacks::Unregister(reinterpret_cast<void*>(&SocketRecordPrefix::SweepTimers),
                     reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kHead)));
    TransportCleanupCallbacks::ReleaseListHold();
    void* const event = Slot<void*>(NFS_LOCATION_ADDRESS(kEvent));
    Slot<unsigned>(NFS_LOCATION_ADDRESS(kRunning)) = 0;
    WSASetEvent_86216a(event);
    if (Slot<int>(NFS_LOCATION_ADDRESS(kPending)) > 0) {
        auto const sleep = ::nfs::platform::CaptureSleepMilliseconds();
        do { sleep(1); } while (Slot<int>(NFS_LOCATION_ADDRESS(kPending)) > 0);
    }
    ::nfs::platform::CloseHandle(Slot<void*>(NFS_LOCATION_ADDRESS(kEvent)));
    SocketRecordPrefix* const record = Slot<SocketRecordPrefix*>(NFS_LOCATION_ADDRESS(kHead));
    Slot<void*>(NFS_LOCATION_ADDRESS(kEvent)) = nullptr;
    DrainLiveRecords(record);
    SocketRecordPrefix::SweepTimers(reinterpret_cast<void**>(NFS_LOCATION_ADDRESS(kHead)));
    TransportCleanupCallbacks::Stop();
    return WSACleanup_8621c4();
}
}  // namespace nfs::net

NFS_BIND_CODE(0x0084ac10, nfs::net::SocketEventService::Pump);
NFS_DIAGNOSTIC_CODE(0x0084ac10, nfs::net::SocketEventService::Pump);
NFS_BIND_CODE(0x0084ad90, nfs::net::SocketEventService::Start);
NFS_DIAGNOSTIC_CODE(0x0084ad90, nfs::net::SocketEventService::Start);
NFS_BIND_CODE(0x0084b960, nfs::net::SocketEventService::Stop);
NFS_DIAGNOSTIC_CODE(0x0084b960, nfs::net::SocketEventService::Stop);

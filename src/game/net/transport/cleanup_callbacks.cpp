#include "game/net/transport/cleanup_callbacks.h"
#include "platform/imports.h"
#include "game/net/transport/transport_cleanup_state.h"
#include "platform/clock.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include <bit>
#include <cstddef>

namespace nfs::net {

constinit TransportCleanupState transportCleanupState{};

namespace {
static_assert(sizeof(unsigned) == sizeof(int) && sizeof(unsigned) == 4);

SessionLock& Lock() {
    return transportCleanupState.listLock.prefix;
}
void* ListLockSection() {
    return transportCleanupState.listLock.section;
}
volatile unsigned& Count() {
    return transportCleanupState.count;
}
volatile unsigned& WorkerHandle() {
    return transportCleanupState.workerHandle;
}
volatile unsigned& WorkerBusy() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(data_0090D3E0));
}
void* ListLockRecord() {
    return &Lock();
}
volatile CleanupRegistration& Registration(unsigned base, unsigned index) {
    // The original scales the index in a 32-bit address calculation, including
    // the count used with the separate one-entry-before base during compaction.
    return *reinterpret_cast<volatile CleanupRegistration*>(base + index * 8u);
}
unsigned RegistrationBase() {
    return reinterpret_cast<unsigned>(&transportCleanupState.entries[0]);
}
}

// Invalid pairs leave the physical incoming EAX unchanged. Keep the caller's
// cells borrowed so the second word is not read on the first null path.
unsigned TransportCleanupCallbacks::Register(void*, void*) {
    asm volatile("leal 4(%%esp),%%edx\n\tpushl %%eax\n\tpushl %%edx\n\t"
        "call %P[body]\n\taddl $8,%%esp\n\tret"
        :: [body] "i" (&RegisterIncoming) : "memory");
}

unsigned TransportCleanupCallbacks::RegisterIncoming(
        const volatile unsigned* cells, unsigned incoming) {
    const unsigned callback = cells[0];
    if (callback == 0u) return incoming;
    const unsigned context = cells[1];
    if (context == 0u) return incoming;
    const unsigned count = Count();
    auto& record = Registration(RegistrationBase(), count);
    record.callback = callback;
    record.context = context;
    const unsigned next = count + 1u;
    Count() = next;
    return next;
}

unsigned TransportCleanupCallbacks::Unregister(void*, void*) {
    asm volatile("leal 4(%%esp),%%edx\n\tpushl %%eax\n\tpushl %%edx\n\t"
        "call %P[body]\n\taddl $8,%%esp\n\tret"
        :: [body] "i" (&UnregisterIncoming) : "memory");
}

unsigned TransportCleanupCallbacks::UnregisterIncoming(
        const volatile unsigned* cells, unsigned incoming) {
    const unsigned callback = cells[0];
    if (callback == 0u) return incoming;
    const unsigned context = cells[1];
    if (context == 0u) return incoming;
    const unsigned count = Count();
    unsigned slot = 0u;
    while (std::bit_cast<int>(slot) < std::bit_cast<int>(count)) {
        auto& record = Registration(RegistrationBase(), slot);
        if (record.callback == callback && record.context == context) {
            record.callback = 0u;
            record.context = 0u;
            break;
        }
        slot += 1u;
    }
    return slot;
}

unsigned TransportCleanupCallbacks::ReleaseListHold() {
    SessionLock::Acquire(ListLockRecord());
    const unsigned depth = Lock().recursion;
    if (depth > 1u) {
        const unsigned remaining = depth - 1u;
        Lock().recursion = remaining;
        return remaining;
    }
    Lock().ownerThread = 0u;
    Lock().recursion = 0u;
    Lock().claimed = 0u;
    // The OS operation is void, but this native entry passes through its
    // complete physical EAX reply, as SessionLock::Release does.
    using LeaveSection = unsigned NFS_STDCALL(void*);
    auto* const leave =
        *reinterpret_cast<LeaveSection* const volatile*>(NFS_IMPORT_AT(LeaveCriticalSection));
    return leave(ListLockSection());
}

// 84C010 reads the original priority cell only after a successful thread launch.
void TransportCleanupCallbacks::Start(int) {
    asm volatile("leal 4(%%esp),%%eax\n\tjmp %P[body]"
        :: [body] "i" (&StartBorrowed) : "memory");
}

void TransportCleanupCallbacks::StartBorrowed(const volatile int* priority) {
    using Initialize = SessionLock::SectionOperation;
    auto* const initialize =
        *reinterpret_cast<Initialize* const volatile*>(NFS_IMPORT_AT(InitializeCriticalSection));
    Count() = 0u;
    WorkerBusy() = 0xffffffffu;
    SessionLock::Choose(nullptr).InitializeWith(*initialize);
    SessionLock::Choose(ListLockRecord()).InitializeWith(*initialize);

    unsigned threadId;
    WorkerHandle() = 1u;
    const unsigned thread = platform::CreateThread(nullptr, 0u,
        reinterpret_cast<unsigned>(&ThreadEntry), nullptr, 0u, &threadId);
    WorkerHandle() = thread;
    if (thread != 0u) {
        platform::SetThreadPriority(reinterpret_cast<void*>(thread), *priority);
        platform::CloseHandle(reinterpret_cast<void*>(WorkerHandle()));
    }
}

// The native body has no argument and leaves EAX zero. The platform callback
// has one word of callee cleanup even though the worker does not use it.
unsigned NFS_PLATFORM_CALL TransportCleanupCallbacks::ThreadEntry(void*) {
    return RunWorker();
}

// 84BFD0: capture the first handle before publishing the busy flag.
unsigned TransportCleanupCallbacks::RunWorker() {
    const unsigned running = WorkerHandle();
    WorkerBusy() = 1u;
    if (running != 0u) {
        auto* const sleep = platform::CaptureSleepMilliseconds();
        do {
            Drain();
            sleep(50u);
        } while (WorkerHandle() != 0u);
    }
    WorkerBusy() = 0u;
    return 0u;
}

// 84C0B0: use the initial signed busy value, then re-read it after each sleep.
void TransportCleanupCallbacks::Stop() {
    const int busy = std::bit_cast<int>(static_cast<unsigned>(WorkerBusy()));
    WorkerHandle() = 0u;
    if (busy > 0) {
        auto* const sleep = platform::CaptureSleepMilliseconds();
        do {
            sleep(1u);
        } while (std::bit_cast<int>(static_cast<unsigned>(WorkerBusy())) > 0);
    }

    using Destroy = SessionLock::SectionOperation;
    auto* const destroy =
        *reinterpret_cast<Destroy* const volatile*>(NFS_IMPORT_AT(DeleteCriticalSection));
    SessionLock::Choose(nullptr).DestroyWith(*destroy);
    SessionLock::Choose(ListLockRecord()).DestroyWith(*destroy);
}

bool TransportCleanupCallbacks::TryEnter() {
    using Exchange = long NFS_STDCALL(volatile long*, long);
    auto const currentThread = platform::CaptureCurrentThreadId();
    const unsigned thread = currentThread();
    if (Lock().ownerThread != thread) {
        auto const exchange = *reinterpret_cast<Exchange**>(NFS_IMPORT_AT(InterlockedExchange));
        if (exchange(reinterpret_cast<volatile long*>(&Lock().claimed), 1) != 0) {
            return false;
        }
        platform::EnterCriticalSection(ListLockSection());
        Lock().ownerThread = currentThread();
    }
    Lock().recursion = Lock().recursion + 1u;
    return true;
}

unsigned TransportCleanupCallbacks::Compact(unsigned slot, unsigned count) {
    auto& target = Registration(RegistrationBase(), slot);
    auto& last = Registration(RegistrationBase() - sizeof(CleanupRegistration), count);
    // Keep each late source read after the preceding target publication: the
    // two records may be the same record or overlap through native indices.
    target.callback = last.callback;
    target.context = last.context;
    last.callback = 0u;
    last.context = 0u;
    const unsigned remaining = count - 1u;
    Count() = remaining;
    return remaining;
}

void TransportCleanupCallbacks::InvokeRegistered() {
    unsigned count = Count();
    unsigned slot = 0u;
    while (std::bit_cast<int>(slot) < std::bit_cast<int>(count)) {
        auto& record = Registration(RegistrationBase(), slot);
        const unsigned callback = record.callback;
        const unsigned context = record.context;
        if (callback != 0u && context != 0u) {
            reinterpret_cast<void (*)(unsigned)>(callback)(context);
            count = Count();
            slot += 1u;
        } else {
            count = Compact(slot, count);
        }
    }
}

void TransportCleanupCallbacks::Leave() {
    const unsigned depth = Lock().recursion;
    if (depth > 1u) {
        Lock().recursion = depth - 1u;
        return;
    }
    Lock().ownerThread = 0u;
    Lock().recursion = 0u;
    Lock().claimed = 0u;
    platform::LeaveCriticalSection(ListLockSection());
}

// 0x0084BEF0: cdecl0/RET0, no semantic result. Native has no exception cleanup;
// a callback that escapes does not acquire a new release-on-unwind policy here.
void TransportCleanupCallbacks::Drain() {
    if (!TryEnter()) return;
    InvokeRegistered();
    Leave();
}
}  // namespace nfs::net

NFS_BIND_CODE(0x0084be20, nfs::net::TransportCleanupCallbacks::Register);
NFS_DIAGNOSTIC_CODE(0x0084be20, nfs::net::TransportCleanupCallbacks::Register);
NFS_BIND_CODE(0x0084be50, nfs::net::TransportCleanupCallbacks::Unregister);
NFS_DIAGNOSTIC_CODE(0x0084be50, nfs::net::TransportCleanupCallbacks::Unregister);
NFS_BIND_CODE(0x0084beb0, nfs::net::TransportCleanupCallbacks::ReleaseListHold);
NFS_DIAGNOSTIC_CODE(0x0084beb0, nfs::net::TransportCleanupCallbacks::ReleaseListHold);
NFS_BIND_CODE(0x0084bef0, nfs::net::TransportCleanupCallbacks::Drain);
NFS_DIAGNOSTIC_CODE(0x0084bef0, nfs::net::TransportCleanupCallbacks::Drain);
NFS_BIND_CODE(0x0084bfd0, nfs::net::TransportCleanupCallbacks::RunWorker);
NFS_DIAGNOSTIC_CODE(0x0084bfd0, nfs::net::TransportCleanupCallbacks::RunWorker);
NFS_BIND_CODE(0x0084c010, nfs::net::TransportCleanupCallbacks::Start);
NFS_DIAGNOSTIC_CODE(0x0084c010, nfs::net::TransportCleanupCallbacks::Start);
NFS_BIND_CODE(0x0084c0b0, nfs::net::TransportCleanupCallbacks::Stop);
NFS_DIAGNOSTIC_CODE(0x0084c0b0, nfs::net::TransportCleanupCallbacks::Stop);

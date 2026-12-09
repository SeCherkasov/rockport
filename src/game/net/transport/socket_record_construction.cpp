#include "game/net/platform/socket_imports.h"
#include "game/net/transport/socketrecordprefix.h"
#include "game/memory/allocation/network_heap.h"
#include "game/net/transport/session_lock.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {

namespace {
constexpr unsigned kNoSocket = 0xffffffffu;
constexpr unsigned kRecordSize = 0x2ecu;

struct __attribute__((packed, may_alias)) RecordRuntimeState {
    volatile unsigned resetWords[5];
};
static_assert(sizeof(RecordRuntimeState) == 0x14);
static_assert(alignof(RecordRuntimeState) == 1);

struct __attribute__((packed, may_alias)) RecordHead {
    SocketRecordPrefix* volatile record;
};
static_assert(sizeof(RecordHead) == 4);
static_assert(alignof(RecordHead) == 1);
}

SocketRecordPrefix* SocketRecordPrefix::Create(
    unsigned socket, const SocketRecordCreationArguments& arguments) {
    volatile unsigned option;
    return CreateArguments(socket, arguments, option);
}

SocketRecordPrefix* SocketRecordPrefix::CreateArguments(
    unsigned socket, const SocketRecordCreationArguments& arguments,
    volatile unsigned& option) {
    // Native holds original S8 before exposing the option word to callbacks.
    const int heldType = arguments.type;
    option = 1u;
    socket = ResolveSocket(socket, arguments, heldType);
    if (socket == kNoSocket) return nullptr;

    auto* const record = AllocateRecord(socket);
    ConfigureSocket(socket, heldType, option);
    record->InitializeIdentity(arguments, heldType);
    record->InitializeRuntimeState();
    record->Publish();
    return record;
}

unsigned SocketRecordPrefix::ResolveSocket(
    unsigned socket, const SocketRecordCreationArguments& arguments, int heldType) {
    if (socket != kNoSocket) return socket;
    const int protocol = arguments.protocol;
    const int family = arguments.family;
    return Socket_86212e(family, heldType, protocol);
}

SocketRecordPrefix* SocketRecordPrefix::AllocateRecord(unsigned socket) {
    void* const storage = ::nfs::memory::AllocateNetworkBlock(kRecordSize);
    ZeroWordsBlock(storage, kRecordSize / 4u);
    auto* const record = static_cast<SocketRecordPrefix*>(storage);
    static_cast<volatile SocketRecordPrefix*>(record)->socket = socket;
    return record;
}

void SocketRecordPrefix::ConfigureSocket(
    unsigned socket, int heldType, volatile unsigned& option) {
    auto* const optionCell = const_cast<unsigned*>(&option);
    IoctlSocket_862128(socket, static_cast<long>(0x8004667eu), reinterpret_cast<unsigned long*>(optionCell));
    if (heldType == 2) {
        SetSockOpt_862122(socket, 0xffff, 0x20, reinterpret_cast<const char*>(optionCell), 4);
    }
}

void SocketRecordPrefix::InitializeIdentity(
    const SocketRecordCreationArguments& arguments, int heldType) {
    // Both cells are reloaded after configuration, before any identity store.
    const int family = arguments.family;
    const int protocol = arguments.protocol;
    auto* const observed = static_cast<volatile SocketRecordPrefix*>(this);
    observed->family = family;
    observed->type = heldType;
    observed->protocol = protocol;
}

void SocketRecordPrefix::InitializeRuntimeState() {
    auto* const runtime = reinterpret_cast<RecordRuntimeState*>(
        reinterpret_cast<unsigned char*>(this) + 0x50);
    runtime->resetWords[0] = 0u;
    runtime->resetWords[1] = 0u;
    runtime->resetWords[2] = 0u;
    runtime->resetWords[3] = 0u;
    runtime->resetWords[4] = 0u;
    runtime->resetWords[4] = reinterpret_cast<unsigned>(WSACreateEvent_86211c());
    SessionLock::Initialize(reinterpret_cast<unsigned char*>(this) + 0x64);
}

void SocketRecordPrefix::Publish() {
    auto* const head = reinterpret_cast<RecordHead*>(NFS_AT(bss_009C36FC));
    SessionLock::Acquire(nullptr);
    static_cast<volatile SocketRecordPrefix*>(this)->link = head->record;
    head->record = this;
    SessionLock::Release(nullptr);
}
}

namespace nfs::net {

// S4 is a slot pointer until publication, then the socket record passed to BindLocal.
struct __attribute__((packed, may_alias)) SocketReopenArguments {
    volatile uintptr_t slotOrRecord;
    const void* volatile address;
    volatile int length;
};
static_assert(sizeof(SocketReopenArguments) == 12);
static_assert(offsetof(SocketReopenArguments, slotOrRecord) == 0);
static_assert(offsetof(SocketReopenArguments, address) == 4);
static_assert(offsetof(SocketReopenArguments, length) == 8);

// 0x0084AE70: retain the three physical argument cells through platform providers.
SocketRecordPrefix* SocketRecordPrefix::Open(int, int, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "lea 4(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&OpenBorrowed)
        : "eax", "ecx", "edx", "memory", "cc");
}

SocketRecordPrefix* SocketRecordPrefix::OpenBorrowed(
    const SocketRecordCreationArguments* arguments) {
    const int protocol = arguments->protocol;
    const int family = arguments->family;
    const int heldType = arguments->type;
    volatile unsigned option = 1u;
    const unsigned socket = Socket_86212e(family, heldType, protocol);
    if (socket == 0xffffffffu) return nullptr;

    auto* const record = AllocateRecord(socket);
    ConfigureSocket(socket, heldType, option);
    record->InitializeIdentity(*arguments, heldType);
    record->InitializeRuntimeState();
    record->Publish();
    return record;
}

// 0x00859C50: preserve the tail packet, including live address and length cells.
int SocketRecordPrefix::ReopenBound(SocketRecordPrefix**, const void*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "lea 4(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "test %%eax,%%eax\n\tjz 1f\n\tjmp %P[bind]\n\t"
        "1: mov $-7,%%eax\n\tret"
        :: [body] "i" (&ReopenBorrowed), [bind] "i" (&BindLocal)
        : "eax", "ecx", "edx", "memory", "cc");
}

SocketRecordPrefix* SocketRecordPrefix::ReopenBorrowed(SocketReopenArguments* arguments) {
    auto* const slot = reinterpret_cast<SocketRecordPrefix* volatile*>(arguments->slotOrRecord);
    SocketRecordPrefix* const previous = *slot;
    if (previous != nullptr) Close(previous);
    SocketRecordPrefix* const record = Open(2, 1, 0);
    *slot = record;
    if (record != nullptr) arguments->slotOrRecord = reinterpret_cast<uintptr_t>(record);
    return record;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0084ae70, nfs::net::SocketRecordPrefix::Open);
NFS_DIAGNOSTIC_CODE(0x0084ae70, nfs::net::SocketRecordPrefix::Open);
NFS_BIND_CODE(0x00859c50, nfs::net::SocketRecordPrefix::ReopenBound);
NFS_DIAGNOSTIC_CODE(0x00859c50, nfs::net::SocketRecordPrefix::ReopenBound);

#include "game/memory/allocation/heap.h"
#include "game/memory/allocation/network_heap.h"
#include "game/net/transport/socketrecordprefix.h"
#include "game/net/transport/peer_lookup_sessions.h"
#include <cstddef>

namespace nfs::net {
}
namespace nfs::time { unsigned TickCount(); }
namespace nfs::net {
namespace {
struct __attribute__((may_alias)) SessionStorage {
    void* volatile primary;
    void* volatile borrowed;
    unsigned char unk_008[8];
    volatile int firstResult;
    volatile int secondResult;
    unsigned char unk_018[0x40];
    volatile char user[0x20];
    volatile char password[0x40];
    volatile char host[0x20];
    volatile int port;
    unsigned unk_0dc;
    void* volatile listener;
    unsigned char unk_0e4[0x110];
    volatile unsigned unk_1f4;
    unsigned char unk_1f8[0x18];
    void* volatile scratch;
    volatile unsigned scratchSize;
    unsigned char unk_218[0x10];
    volatile unsigned timeout;
    unsigned char unk_22c[8];
    volatile unsigned sequence;
    volatile int state;
};
static_assert(offsetof(SessionStorage, firstResult) == 0x10);
static_assert(offsetof(SessionStorage, user) == 0x58);
static_assert(offsetof(SessionStorage, password) == 0x78);
static_assert(offsetof(SessionStorage, host) == 0xb8);
static_assert(offsetof(SessionStorage, port) == 0xd8);
static_assert(offsetof(SessionStorage, listener) == 0xe0);
static_assert(offsetof(SessionStorage, unk_1f4) == 0x1f4);
static_assert(offsetof(SessionStorage, scratch) == 0x210);
static_assert(offsetof(SessionStorage, scratchSize) == 0x214);
static_assert(offsetof(SessionStorage, timeout) == 0x228);
static_assert(offsetof(SessionStorage, sequence) == 0x234);
static_assert(offsetof(SessionStorage, state) == 0x238);
static_assert(sizeof(SessionStorage) == 0x23c);
struct __attribute__((may_alias)) CreationArguments {
    const char* volatile host;
    volatile int port;
    const char* volatile user;
    const char* volatile password;
};
struct __attribute__((may_alias)) CloseArguments {
    void* volatile record;
    int* volatile first;
    int* volatile second;
};
static_assert(sizeof(CreationArguments) == 16);
static_assert(sizeof(CloseArguments) == 12);
void CopyFixed(volatile char* destination, const char* source, unsigned count) {
    for (unsigned i = 0; i < count; ++i) {
        const char byte = reinterpret_cast<const volatile char*>(source)[i];
        destination[i] = byte;
    }
}
void ReleasePrimary(SessionStorage& self) {
    void* primary = self.primary;
    if (primary == nullptr) return;
    asm volatile("" : "+r"(primary) :: "memory");
    if (primary != self.borrowed) {
        SocketRecordPrefix::ShutdownDirections(reinterpret_cast<SocketRecordPrefix*>(primary), 2);
        SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(self.primary));
    } else {
        SocketRecordPrefix::RetireIfOwned(reinterpret_cast<SocketRecordPrefix*>(primary));
        self.borrowed = nullptr;
    }
    self.primary = nullptr;
}
}  // namespace

void* PeerLookupSessions::CreateIncoming(const void* originalArguments) {
    const auto& arguments = *static_cast<const CreationArguments*>(originalArguments);
    auto* self = static_cast<SessionStorage*>(::nfs::memory::AllocateNetworkBlock(0x23c));
    auto* words = reinterpret_cast<volatile unsigned*>(self);
    for (unsigned i = 0; i < 0x8f; ++i) words[i] = 0;
    self->listener = nullptr;
    self->unk_1f4 = 0;
    self->scratchSize = 0x400;
    void* const scratch = ::nfs::memory::AllocateNetworkBlock(0x400);
    self->scratch = scratch;
    if (scratch != nullptr) self->timeout = 0xea60;
    else {
        ::nfs::memory::HeapFree(self);
        self = nullptr;
    }
    // Preserve native continuation even on the allocation failure arm.
    asm volatile("" : "+r"(self) :: "memory");
    const unsigned ticks = ::nfs::time::TickCount();
    const char* const host = arguments.host;
    self->sequence = ticks % 0x1f40u + 0x7d0u;
    if (host != nullptr) CopyFixed(self->host, host, 0x1f);
    const char* const user = arguments.user;
    const int port = arguments.port;
    self->host[host != nullptr ? 0x1f : 0] = 0;
    self->port = port;
    if (user != nullptr) CopyFixed(self->user, user, 0x1f);
    const char* const password = arguments.password;
    self->user[user != nullptr ? 0x1f : 0] = 0;
    if (password != nullptr) CopyFixed(self->password, password, 0x3f);
    self->password[password != nullptr ? 0x3f : 0] = 0;
    return self;
}
void* PeerLookupSessions::Create(const char* host, int port, const char* user,
                                const char* password) {
    CreationArguments arguments{host, port, user, password};
    return CreateIncoming(&arguments);
}
void PeerLookupSessions::Destroy(void* record) {
    asm volatile("" : "+r"(record) :: "memory");
    auto& self = *static_cast<SessionStorage*>(record);
    ReleasePrimary(self);
    void* const listener = self.listener;
    if (listener != nullptr) {
        SocketRecordPrefix::ShutdownDirections(reinterpret_cast<SocketRecordPrefix*>(listener), 2);
        SocketRecordPrefix::Close(reinterpret_cast<SocketRecordPrefix*>(self.listener));
    }
    void* const scratch = self.scratch;
    self.listener = nullptr;
    ::nfs::memory::HeapFree(scratch);
    ::nfs::memory::HeapFree(record);
}
int PeerLookupSessions::CloseIncoming(const void* originalArguments) {
    const auto& arguments = *static_cast<const CloseArguments*>(originalArguments);
    void* record = arguments.record;
    asm volatile("" : "+r"(record) :: "memory");
    auto& self = *static_cast<SessionStorage*>(record);
    const int state = self.state;
    if (state != 2) return state == 1 || state == 4 ? 0 : -1;
    ReleasePrimary(self);
    int* const first = arguments.first;
    if (first != nullptr) {
        int* const second = arguments.second;
        if (second != nullptr) {
            *reinterpret_cast<volatile int*>(first) = self.firstResult;
            *reinterpret_cast<volatile int*>(second) = self.secondResult;
        }
    }
    self.state = 0;
    return 1;
}
int PeerLookupSessions::Close(void* record, int* first, int* second) {
    CloseArguments arguments{record, first, second};
    return CloseIncoming(&arguments);
}
}  // namespace nfs::net

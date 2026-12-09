#include "game/net/platform/socket_imports.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/transport/socketrecordprefix.h"
#include "game/net/transport/socket_operation_result.h"
#include "game/net/transport/socket_address_configuration.h"
#include "game/net/transport/session_lock.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::time { unsigned TickCount(); }
namespace nfs::net {
int NFS_STDCALL Send_86218e(unsigned, const char*, int, int);
int NFS_STDCALL SendTo_862188(unsigned, const char*, int, int, const void*, int);
int NFS_STDCALL Recv_862194(unsigned, char*, int, int);
int NFS_STDCALL RecvFrom_86219a(unsigned, char*, int, int, void*, int*);
int NFS_STDCALL WSASetEvent_86216a(void*);

// These are the physical six incoming cells, not copies of their values.
struct __attribute__((packed, may_alias)) SocketPacketArguments {
    volatile uintptr_t record;
    volatile uintptr_t payload;
    volatile int length;
    volatile uintptr_t flags;
    volatile uintptr_t address;
    volatile uintptr_t addressLength;
};
static_assert(sizeof(SocketPacketArguments) == 24);
static_assert(offsetof(SocketPacketArguments, record) == 0);
static_assert(offsetof(SocketPacketArguments, length) == 8);
static_assert(offsetof(SocketPacketArguments, flags) == 12);
static_assert(offsetof(SocketPacketArguments, address) == 16);
static_assert(offsetof(SocketPacketArguments, addressLength) == 20);

namespace {
struct __attribute__((packed, may_alias)) HeldPacket {
    unsigned char unk_00[0x88];
    volatile uint32_t sender[4];
    volatile int count;
    volatile int error;
    unsigned char unk_A0[8];
    volatile unsigned char busy;
    unsigned char payload[1];
};
static_assert(offsetof(HeldPacket, sender) == 0x88);
static_assert(offsetof(HeldPacket, count) == 0x98);
static_assert(offsetof(HeldPacket, error) == 0x9C);
static_assert(offsetof(HeldPacket, busy) == 0xA8);
static_assert(offsetof(HeldPacket, payload) == 0xA9);
struct __attribute__((packed, may_alias)) WordCell { volatile uint32_t value; };
struct __attribute__((packed, may_alias)) EventCell { void* volatile event; };

void CopyHeldPayload(void* destination, const void* source, unsigned count) {
    unsigned words = count >> 2;
    unsigned tail = count & 3;
    // The dword forward copy and byte tail preserve native overlap behavior.
    asm volatile("rep movsl" : "+D"(destination), "+S"(source), "+c"(words) :: "memory");
    asm volatile("rep movsb" : "+D"(destination), "+S"(source), "+c"(tail) :: "memory");
}
}

// S4 is first the precedence option cell, then the retained lock cell.
int SocketRecordPrefix::SendPacket(SocketRecordPrefix*, const void*, int, int,
                                    const void*, int) {
    asm volatile("pushl %[cookie]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "lea 8(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [cookie] "m" (NFS_SECURITY_COOKIE_MEMORY), [body] "i" (&SendPacketBorrowed)
        : "eax", "ecx", "edx", "memory", "cc");
}

int SocketRecordPrefix::SendPacketBorrowed(SocketPacketArguments* arguments, unsigned cookie) {
    auto* const record = reinterpret_cast<SocketRecordPrefix*>(arguments->record);
    const int kind = static_cast<volatile SocketRecordPrefix*>(record)->type;
    auto* data = reinterpret_cast<const unsigned char*>(arguments->payload);
    int room;
    if (kind == 3) {
        const unsigned precedence = static_cast<const volatile unsigned char*>(data)[8];
        const unsigned handle = static_cast<volatile SocketRecordPrefix*>(record)->socket;
        arguments->record = precedence;
        SetSockOpt_862122(handle, 0, 4, reinterpret_cast<const char*>(arguments), 4);
        const int length = arguments->length;
        const unsigned header = (static_cast<const volatile unsigned char*>(data)[0] & 15u) << 2;
        room = static_cast<int>(static_cast<unsigned>(length) - header);
        data = reinterpret_cast<const unsigned char*>(reinterpret_cast<uintptr_t>(data) + header);
        if (room < 0) room = 0;
    } else {
        room = arguments->length;
    }
    void* guard = reinterpret_cast<unsigned char*>(record) + 0x64;
    arguments->record = reinterpret_cast<uintptr_t>(guard);
    SessionLock::Acquire(guard);
    const auto* const address = reinterpret_cast<const void*>(arguments->address);
    int sent;
    if (address == nullptr) {
        const unsigned handle = static_cast<volatile SocketRecordPrefix*>(record)->socket;
        sent = Send_86218e(handle, reinterpret_cast<const char*>(data), room, 0);
    } else {
        const int addressLength = static_cast<int>(arguments->addressLength);
        unsigned char scratch[16];
        const void* const rewritten = SocketAddressConfiguration::Rewrite(address, scratch);
        const unsigned handle = static_cast<volatile SocketRecordPrefix*>(record)->socket;
        sent = SendTo_862188(handle, reinterpret_cast<const char*>(data), room, 0,
                             rewritten, addressLength);
        // Only the sendto path reloads the physical S4 after its callbacks.
        guard = reinterpret_cast<void*>(arguments->record);
    }
    SessionLock::Release(guard);
    const int mapped = MapOperationReply(sent);
    ::nfs::runtime::StackCookie::CheckNative(cookie);
    return mapped;
}

// The buffered path overwrites physical S4 with its lock pointer.
int SocketRecordPrefix::ReceiveDatagram(SocketRecordPrefix*, void*, int, int, void*, int*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&ReceiveDatagramBorrowed)
        : "eax", "ecx", "edx", "memory", "cc");
}

int SocketRecordPrefix::ReceiveDatagramBorrowed(SocketPacketArguments* arguments) {
    auto* const record = reinterpret_cast<SocketRecordPrefix*>(arguments->record);
    const int kind = static_cast<volatile SocketRecordPrefix*>(record)->type;
    int taken = 0;
    int error;
    if (kind != 2 && kind != 3) {
        auto* const sender = reinterpret_cast<unsigned char*>(arguments->address);
        auto* const payload = reinterpret_cast<char*>(arguments->payload);
        const int room = arguments->length;
        if (sender != nullptr) {
            auto* const senderLength = reinterpret_cast<int*>(arguments->addressLength);
            const unsigned handle = static_cast<volatile SocketRecordPrefix*>(record)->socket;
            taken = RecvFrom_86219a(handle, payload, room, 0, sender, senderLength);
            if (taken > 0) {
                unsigned stamp = ::nfs::time::TickCount();
                auto* const bytes = static_cast<volatile unsigned char*>(sender);
                bytes[11] = static_cast<unsigned char>(stamp); stamp >>= 8;
                bytes[10] = static_cast<unsigned char>(stamp); stamp >>= 8;
                bytes[9] = static_cast<unsigned char>(stamp); stamp >>= 8;
                bytes[8] = static_cast<unsigned char>(stamp);
            }
        } else {
            const unsigned handle = static_cast<volatile SocketRecordPrefix*>(record)->socket;
            taken = Recv_862194(handle, payload, room, 0);
        }
        error = WSAGetLastError_862116();
    } else {
        auto* const held = reinterpret_cast<HeldPacket*>(record);
        void* guard = reinterpret_cast<unsigned char*>(record) + 0x64;
        arguments->record = reinterpret_cast<uintptr_t>(guard);
        SessionLock::Acquire(guard);
        if (held->busy == 0) {
            taken = held->count;
            if (taken != 0) {
                const int room = arguments->length;
                if (room > 0) {
                    auto* const sender = reinterpret_cast<unsigned char*>(arguments->address);
                    if (sender != nullptr) {
                        for (unsigned i = 0; i != 4; ++i) {
                            const unsigned word = held->sender[i];
                            reinterpret_cast<WordCell*>(sender + i * 4)->value = word;
                        }
                        auto* const senderLength = reinterpret_cast<volatile int*>(arguments->addressLength);
                        *senderLength = 16;
                    }
                    if (taken > 0) {
                        if (taken > room) taken = room;
                        void* const payload = reinterpret_cast<void*>(arguments->payload);
                        CopyHeldPayload(payload, held->payload, static_cast<unsigned>(taken));
                        guard = reinterpret_cast<void*>(arguments->record);
                        held->error = 0;
                    }
                    held->count = 0;
                }
            }
            if (held->error != 0x3E5) {
                void* const event = reinterpret_cast<EventCell*>(NFS_AT(bss_009C3710))->event;
                held->error = 0;
                WSASetEvent_86216a(event);
            }
        }
        error = held->error;
        SessionLock::Release(guard);
    }
    if (taken == 0) return -1;
    return SocketOperationResult::Map(taken, error);
}
}  // namespace nfs::net

NFS_BIND_CODE(0x0084b110, nfs::net::SocketRecordPrefix::SendPacket);
NFS_DIAGNOSTIC_CODE(0x0084b110, nfs::net::SocketRecordPrefix::SendPacket);
NFS_BIND_CODE(0x0084b1e0, nfs::net::SocketRecordPrefix::ReceiveDatagram);
NFS_DIAGNOSTIC_CODE(0x0084b1e0, nfs::net::SocketRecordPrefix::ReceiveDatagram);

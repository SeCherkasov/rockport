#include "game/net/transport/datagramtransportprefix.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/net/transport/socketrecordprefix.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"
namespace nfs::time { unsigned TickCount(); }
namespace nfs::net {
namespace {
// Existing peer-binding boundary: peer is the one stack word, self is ESI.
__attribute__((naked)) void BindControlPeer(void*, void*) {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6, -8\n\t"
        "mov 0xc(%%esp), %%esi\n\tpush 0x8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov " NFS_ASM_IMM(0) ", %%eax\n\tcall *%%eax\n\t"
        "lea 0x4(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(0x0084fbf0u));
    __builtin_unreachable();
}
struct __attribute__((packed, may_alias)) ControlRecord {
    volatile unsigned length;
    unsigned untouched;
    volatile unsigned kind;
    volatile unsigned handle;
    unsigned char remaining[0x218];
};
static_assert(sizeof(ControlRecord) == 0x228);
}

// 84FD30: handle before length; the complete send reply survives TickCount.
int DatagramTransportPrefix::SendRecord(void* record) volatile {
    SocketRecordPrefix* const socket = socket_80;
    auto* const packet = static_cast<ControlRecord*>(record);
    const int length = static_cast<int>(packet->length + 8u);
    const int sent = SocketRecordPrefix::SendPacket(socket,
        static_cast<unsigned char*>(record) + 8, length, 0,
        const_cast<unsigned*>(peer_address_84), 0x10);
    if (sent != length) {
        last_error_e0 = sent;
        return -1;
    }
    const unsigned now = ::nfs::time::TickCount();
    const unsigned bytes = sent_bytes_5c;
    const unsigned packets = sent_packets_64;
    last_send_e4 = now;
    sent_bytes_5c = bytes + static_cast<unsigned>(length);
    sent_packets_64 = packets + 1u;
    if (packet->kind >= 0x100u) payload_total_bc = 0;
    return sent;
}

// 84FE10: kind is sampled after TickCount and remains held over BindControlPeer.
void DatagramTransportPrefix::ReceiveControl(void* record, void* peer) volatile {
    auto* const packet = static_cast<ControlRecord*>(record);
    if (packet->length != 0u) return;
    const unsigned handle = packet->handle;
    if (handle != handle_98) {
        if (packet->kind == 1u) state_94 = 5;
        return;
    }
    last_receive_e8 = ::nfs::time::TickCount() - 1000u;
    const unsigned kind = packet->kind;
    if (kind == 1u) {
        BindControlPeer(peer, const_cast<DatagramTransportPrefix*>(this));
        packet->kind = 2u;
        SendRecord(record);
    } else if (kind == 2u) {
        if (state_94 == 2) {
            BindControlPeer(peer, const_cast<DatagramTransportPrefix*>(this));
            state_94 = 4;
        }
    } else if (kind == 3u && state_94 == 4) {
        state_94 = 5;
    }
}

// 84FEA0/8504B0: handle, length, kind stores; preserve untouched scratch bytes.
void DatagramTransportPrefix::PostControl(unsigned kind) volatile {
    const unsigned cookie = ::nfs::runtime::ReadSecurityCookie();
    ControlRecord record;
    record.handle = handle_98;
    record.length = 0u;
    record.kind = kind;
    SendRecord(&record);
    ::nfs::runtime::StackCookie::CheckNative(cookie);
}
void DatagramTransportPrefix::PostOpenRequest() volatile { PostControl(1u); }
void DatagramTransportPrefix::PostRefusal() volatile { PostControl(5u); }
}  // namespace nfs::net

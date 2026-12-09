#include "game/net/platform/socket_imports.h"
#include "game/net/transport/socketrecordprefix.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::time { unsigned TickCount(); }
namespace nfs::net {
namespace {
template<class T> volatile T& ReceiveCell(uintptr_t record, unsigned offset) {
    return *reinterpret_cast<volatile T*>(record + offset);
}
// The native WSABUF scratch has exactly two DWORD cells, not payload storage.
struct ReceiveBuffer {
    unsigned length;
    unsigned char* data;
};
static_assert(sizeof(ReceiveBuffer) == 8);
}

void SocketRecordPrefix::CompleteReceive(SocketRecordPrefix* record) {
    auto* const node = static_cast<volatile SocketRecordPrefix*>(record);
    const uintptr_t base = reinterpret_cast<uintptr_t>(record);
    if (node->type != 1) {
        unsigned now = ::nfs::time::TickCount();
        ReceiveCell<unsigned char>(base, 0x93) = static_cast<unsigned char>(now);
        now >>= 8;
        ReceiveCell<unsigned char>(base, 0x92) = static_cast<unsigned char>(now);
        now >>= 8;
        ReceiveCell<unsigned char>(base, 0x91) = static_cast<unsigned char>(now);
        now >>= 8;
        ReceiveCell<unsigned char>(base, 0x90) = static_cast<unsigned char>(now);
    }
    if (node->stamp == 0xffffffffu) return;
    auto* const notify = reinterpret_cast<SocketRecordNotification*>(node->callback);
    if (notify == nullptr) return;
    if ((ReceiveCell<unsigned char>(base, 0x3c) & 2u) == 0) return;
    node->stamp = 0xffffffffu;
    const unsigned context = node->payload;
    notify(record, 0, context);
    const unsigned now = ::nfs::time::TickCount();
    node->stamp = now;
}

void SocketRecordPrefix::PostReceive(SocketRecordPrefix* record) {
    const uintptr_t base = reinterpret_cast<uintptr_t>(record);
    if (ReceiveCell<int>(base, 0x98) != 0) return;
    if (ReceiveCell<unsigned char>(base, 0xa8) == 1) return;
    auto* const bytes = reinterpret_cast<unsigned char*>(base);
    ReceiveBuffer buffer;
    buffer.data = bytes + 0xa9;
    const int kind = static_cast<volatile SocketRecordPrefix*>(record)->type;
    buffer.length = 0x240;
    ReceiveCell<unsigned>(base, 0xa4) = 0;
    int reply;
    if (kind == 2) {
        const unsigned socket = static_cast<volatile SocketRecordPrefix*>(record)->socket;
        ReceiveCell<unsigned>(base, 0xa0) = 16;
        reply = WSARecvFrom_862140(
            socket, &buffer, 1, reinterpret_cast<unsigned*>(bytes + 0x98),
            reinterpret_cast<unsigned*>(bytes + 0xa4),
            bytes + 0x88, reinterpret_cast<int*>(bytes + 0xa0), bytes + 0x50, nullptr);
    } else {
        const unsigned socket = static_cast<volatile SocketRecordPrefix*>(record)->socket;
        reply = WSARecv_86213a(
            socket, &buffer, 1, reinterpret_cast<unsigned*>(bytes + 0x98),
            reinterpret_cast<unsigned*>(bytes + 0xa4), bytes + 0x50, nullptr);
    }
    if (reply != 0) {
        ReceiveCell<int>(base, 0x98) = reply;
        const int error = WSAGetLastError_862116();
        ReceiveCell<int>(base, 0x9c) = error;
        if (error == 0x3e5) ReceiveCell<unsigned char>(base, 0xa8) = 1;
        return;
    }
    if (ReceiveCell<int>(base, 0x98) > 0) CompleteReceive(record);
}

// Native entries have no stack arguments; ESI/EAX carry the held record.
__attribute__((naked)) void CompleteSocketReceive_84aae0() {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 4(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&SocketRecordPrefix::CompleteReceive)
        : "eax", "ecx", "edx", "memory", "cc");
}
__attribute__((naked)) void PostSocketReceive_84ab40() {
    asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tlea 4(%%esp),%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&SocketRecordPrefix::PostReceive)
        : "eax", "ecx", "edx", "memory", "cc");
}
}  // namespace nfs::net
NFS_BIND_CODE(0x0084aae0, nfs::net::CompleteSocketReceive_84aae0);
NFS_DIAGNOSTIC_CODE(0x0084aae0, nfs::net::CompleteSocketReceive_84aae0);
NFS_BIND_CODE(0x0084ab40, nfs::net::PostSocketReceive_84ab40);
NFS_DIAGNOSTIC_CODE(0x0084ab40, nfs::net::PostSocketReceive_84ab40);

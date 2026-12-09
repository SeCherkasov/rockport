#include "game/net/serial/serial_transport.h"
#include "core/hook.h"
#include "core/original.h"

// A serial transport's send ring retiring the packets a message
// acknowledges; net/serialpump.cpp calls it with the message in eax and the
// transport in ecx.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x008575B0: the transport in eax, regparm, nothing else.
using Advance857680Fn = void NFS_REGPARM3(void* transport);

}  // namespace

// 0x00857680, 148 bytes. The message's kind is +0x08 and its sequence
// +0x0C, one less for kind 4. While the ring's head (+0xFC, a byte offset
// into the slots at +0x104, the latter read once) is not its tail (+0xF8,
// re-read), the packet at the head is retired unless its sequence (+0x08)
// is above the message's (unsigned): the head moves on by the stride
// +0xF0 modulo +0xF4 (signed), and a send cursor (+0x100) standing on it
// moves on the same way first. For kind 4 the send cursor then takes the
// head and the transport is handed to 0x008575B0 (a tail `jmp` in the
// original). regparm: the message in eax, the transport in ecx, edx
// written (`xor edx,edx` at 0x00857685) before it is read; bare `ret`, no
// answer read. The tail is read afresh on every turn, as the original
// reads it (`cmp edx,[ecx+0xf8]` at 0x008576F0).
void NFS_REGPARM3 SerialTransport::RetireAcknowledged(void* message,
                                     [[maybe_unused]] unsigned unusedEdx,
                                     void* transport) {
    const bool acknowledge = At<int>(message, 0x08) == 4;
    unsigned sequence = At<unsigned>(message, 0x0c);
    if (acknowledge) {
        --sequence;
    }
    if (SerialTransport::From(transport).send_head != SerialTransport::From(transport).send_tail) {
        unsigned char* const slots = SerialTransport::From(transport).send_ring;
        int head;
        do {
            head = SerialTransport::From(transport).send_head;
            if (sequence < At<unsigned>(slots, static_cast<unsigned>(head) +
                                                   0x08u)) {
                break;
            }
            const int cursor = SerialTransport::From(transport).send_cursor;
            if (cursor == head) {
                SerialTransport::From(transport).send_cursor =
                    (SerialTransport::From(transport).send_stride + cursor) %
                    SerialTransport::From(transport).send_capacity;
            }
            head = (SerialTransport::From(transport).send_stride + head) %
                   SerialTransport::From(transport).send_capacity;
            SerialTransport::From(transport).send_head = head;
        } while (head != At<volatile int>(transport, 0xf8));
    }
    if (acknowledge) {
        SerialTransport::From(transport).send_cursor = SerialTransport::From(transport).send_head;
        SerialTransport::AdvanceSendRing(transport);
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00857680, nfs::net::SerialTransport::RetireAcknowledged);
NFS_DIAGNOSTIC_CODE(0x00857680, nfs::net::SerialTransport::RetireAcknowledged);

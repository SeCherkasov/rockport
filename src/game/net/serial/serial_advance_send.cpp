#include "game/net/serial/serial_transport.h"
#include "core/hook.h"
namespace nfs::net { namespace {
template<class T> T& At(void* p,unsigned n){ return *reinterpret_cast<T*>(static_cast<unsigned char*>(p)+n); }
} // namespace
// ---------------------------------------------------------------------------
// 0x008572D0 takes two things and names neither on the stack: the packet in
// eax, which regparm can say, and the ring in ebx, which no convention can.
// The original sets both in its caller -- `mov ebx,eax` at 0x008575B1 on the
// ring it was handed, `mov eax,esi` at 0x0085763E on the packet -- and the
// callee reads `[ebx+0x1910]` and `[ebx+0x1914]` without writing ebx first.
// Declared regparm alone, the call reached the body with whatever GCC had left
// in ebx, and the two reads were off a register of ours.

// 0x008575B0 -- hands finished packets of the ring to the reader and advances
// the ring's tail past them.
//
// The object arrives in eax and is never passed on the stack: `mov ebx,eax` is
// the second instruction and the body reads no stack slot at all. GCC's
// regparm(3) puts the first integer argument in eax, so a one-argument
// declaration reaches exactly that. Nothing is answered -- the three exits
// leave three different values in eax.
//
// Ring layout as this body reads it:
//   +0x038  a callback, skipped when null; four cdecl arguments
//   +0x0EC  a sequence number; one less than it is stamped into every packet
//   +0x0F0  the stride the ring index advances by
//   +0x0F4  the modulus of the ring index
//   +0x0F8  the index the ring is filled to
//   +0x0FC  the index the writer is at
//   +0x100  the index the reader is at
//   +0x104  the base of the ring
//
// The first loop is a budget count: starting at the writer's index it walks
// the ring forward, subtracting each packet's length from 0x800, and stops
// when it comes back to the reader's index. What it leaves in the budget is
// what the second loop may still hand over.
//
// The second loop stops for a packet longer than the budget only when the
// reader has not caught up with the writer; at the writer's own index the
// length test is skipped and the packet goes out whatever its size. That
// asymmetry is the original's.
void NFS_REGPARM3 SerialTransport::AdvanceSendRing(void* ring) {
    int budget = 0x800;

    int walk = SerialTransport::From(ring).send_head;
    if (walk != SerialTransport::From(ring).send_cursor) {
        unsigned char* base = SerialTransport::From(ring).send_ring;
        const int stride = SerialTransport::From(ring).send_stride;
        const int modulus = SerialTransport::From(ring).send_capacity;
        do {
            budget -= *reinterpret_cast<int*>(base + walk);
            walk = (stride + walk) % modulus;
        } while (walk != SerialTransport::From(ring).send_cursor);
    }

    if (SerialTransport::From(ring).send_cursor == SerialTransport::From(ring).send_tail) {
        return;
    }

    for (;;) {
        const int head = SerialTransport::From(ring).send_cursor;
        unsigned char* packet = SerialTransport::From(ring).send_ring + head;
        if (head != SerialTransport::From(ring).send_head &&
            *reinterpret_cast<int*>(packet) > budget) {
            return;
        }

        const int length = *reinterpret_cast<int*>(packet);
        At<int>(packet, 0x0c) = At<int>(ring, 0xec) - 1;
        budget -= length;

        using NotifyFn = void(void*, void*, int, int);
        NotifyFn* notify = At<NotifyFn*>(ring, 0x38);
        if (notify != nullptr) {
            notify(ring, packet + 0x10, length, 0);
        }

        if (SerialTransport::WriteFrame(packet, static_cast<unsigned char*>(ring)) < 0) {
            return;
        }

        const int next =
            (SerialTransport::From(ring).send_stride + SerialTransport::From(ring).send_cursor) % SerialTransport::From(ring).send_capacity;
        SerialTransport::From(ring).send_cursor = next;
        if (next == SerialTransport::From(ring).send_tail) {
            return;
        }
    }
}

} // namespace nfs::net
NFS_BIND_CODE(0x008575b0,nfs::net::SerialTransport::AdvanceSendRing);
NFS_DIAGNOSTIC_CODE(0x008575b0,nfs::net::SerialTransport::AdvanceSendRing);

#include "game/net/serial/serial_transport.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// A data packet of the serial transport taken into its ring: the one with
// the expected sequence is copied in and handed to the listener, a later
// one is answered with a resend request for the expected sequence.

namespace nfs::net {

// 0x008572D0 -- hand a packet over: the packet in eax (`mov esi,eax` at
// 0x008572D2) and the transport in ebx (`[ebx+0x1914]` at 0x008572DE),
// nothing on the stack, bare `ret`.

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The listener at +0x3C: cdecl (transport, data, first word, second word).
using SerialAccept857720ListenerFn = void(void* transport, unsigned char* data,
                                          unsigned first, unsigned second);

// The body of 0x00857720; the thunk below hands it eax and ecx.
//
// 0x00857723..0x00857743: a full ring -- the slot after the head at +0xE0
//   (stride +0xD8, modulo +0xDC, signed) is the tail at +0xE4 -- takes
//   nothing.
// 0x00857749..0x00857774: an earlier sequence than +0xEC is dropped; a
//   later one is rewritten as a kind-4 request for +0xEC and handed over.
// 0x0085777D..0x008577FD: the expected one, when its first word is set, is
//   copied (+0xD8 bytes) to the head slot of the buffer at +0xE8; the head
//   advances, +0xEC counts, and the listener at +0x3C, if any, gets the
//   slot's data at +0x10 and its first two words, with +0x193C held up
//   around it. Bit 0 of +0x1940 is set.
} // namespace

void SerialTransport::Accept(unsigned char* packet, unsigned char* transport) {
    const int stride = SerialTransport::From(transport).receive_stride;
    const int head = SerialTransport::From(transport).receive_head;
    if ((stride + head) % SerialTransport::From(transport).receive_capacity ==
        SerialTransport::From(transport).receive_tail) {
        return;
    }
    const unsigned sequence = At<unsigned>(packet, 0x8);
    const unsigned expected = SerialTransport::From(transport).expected_sequence;
    if (sequence < expected) {
        return;
    }
    if (sequence > expected) {
        At<unsigned>(packet, 0x8) = 4;
        At<unsigned>(packet, 0xc) = SerialTransport::From(transport).expected_sequence;
        At<unsigned>(packet, 0x0) = 0;
        SerialTransport::WriteFrame(static_cast<unsigned char*>(packet), static_cast<unsigned char*>(transport));
        return;
    }
    if (At<unsigned>(packet, 0x0) == 0) {
        return;
    }
    unsigned char* const slot = SerialTransport::From(transport).receive_ring + head;
    ::nfs::CopyBlock(slot, packet, static_cast<unsigned>(stride));
    SerialTransport::From(transport).listener_busy = SerialTransport::From(transport).listener_busy + 1;
    SerialTransport::From(transport).receive_head =
        (SerialTransport::From(transport).receive_stride + SerialTransport::From(transport).receive_head) %
        SerialTransport::From(transport).receive_capacity;
    SerialAccept857720ListenerFn* const listener =
        At<SerialAccept857720ListenerFn*>(transport, 0x3c);
    SerialTransport::From(transport).expected_sequence = SerialTransport::From(transport).expected_sequence + 1;
    if (listener != nullptr) {
        listener(transport, slot + 0x10, At<unsigned>(slot, 0x0),
                 At<unsigned>(slot, 0x4));
    }
    SerialTransport::From(transport).listener_busy = SerialTransport::From(transport).listener_busy - 1;
    SerialTransport::From(transport).pending_notification = SerialTransport::From(transport).pending_notification | 1u;
}


// 0x00857720, 226 bytes. Take a data packet into the ring: the packet in
// eax (`mov esi,eax` at 0x0085772A) and the transport in ecx (`mov ebx,ecx`
// at 0x00857721), neither written first; nothing on the stack, bare `ret`.
// The one caller 0x00857810 loads `lea eax,[esp+0x18]` and `mov ecx,ebx`
// and never reads eax.
NFS_TAKE_EAX_ECX_CDECL_R(0, void, SerialTransport::AcceptEntry,
                         (),
                         SerialTransport::Accept)

}  // namespace nfs::net

NFS_BIND_CODE(0x00857720, nfs::net::SerialTransport::AcceptEntry);
NFS_DIAGNOSTIC_CODE(0x00857720, nfs::net::SerialTransport::AcceptEntry);

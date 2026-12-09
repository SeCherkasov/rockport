#include "game/net/serial/serial_transport.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "platform/clock.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

// The handshake states of the serial transport: two control packets the
// transport sends itself, and the step that answers one from the far side.
// The state word is at +0xD0 of the transport and the session key at +0xD4.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


}  // namespace

// 0x00857410, 114 bytes. Unless the state is already 1 or 7, sends a control
// packet of kind 3 with the current key (a 0x810-byte record: word 0 = 0,
// +0x08 = 3, +0x0C = the key, the rest left as the frame holds it), then
// clears the key and moves to state 7. The answer is 0 on both paths
// (`xor eax,eax` before the cookie check). Thiscall, no stack words, bare
// `ret`.
int NFS_THISCALL SerialTransport::SendClose(void* self) {
    const unsigned cookie = runtime::StackCookie::Capture();
    const int state = SerialTransport::From(self).state;
    if (state != 1 && state != 7) {
        unsigned char packet[0x810];
        At<unsigned>(packet, 0xc) = SerialTransport::From(self).connection_key;
        At<unsigned>(packet, 0x0) = 0;
        At<unsigned>(packet, 0x8) = 3;
        SerialTransport::WriteFrame(packet, static_cast<unsigned char*>(self));
        SerialTransport::From(self).connection_key = 0;
        SerialTransport::From(self).state = 7;
    }
    runtime::StackCookie::Check(cookie);
    return 0;
}

// 0x008574F0, 108 bytes. Without a key yet, draws one from the tick count
// (import 0x008900A4) mixed with the transport's own address, again until it
// is not zero; then sends a control packet of kind 1 carrying the key. The
// answer is what 0x008572D0 answers (the cookie check keeps eax). Thiscall,
// no stack words, bare `ret`.
using Ticks8574f0Fn = unsigned NFS_STDCALL();

int NFS_THISCALL SerialTransport::SendOpen(void* self) {
    const unsigned cookie = runtime::StackCookie::Capture();
    if (SerialTransport::From(self).connection_key == 0) {
        unsigned key;
        do {
            key = ::nfs::platform::MillisecondTicks() ^
                  reinterpret_cast<unsigned>(self);
            SerialTransport::From(self).connection_key = key;
        } while (key == 0);
    }
    unsigned char packet[0x810];
    At<unsigned>(packet, 0xc) = SerialTransport::From(self).connection_key;
    At<unsigned>(packet, 0x0) = 0;
    At<unsigned>(packet, 0x8) = 1;
    const int handed = SerialTransport::WriteFrame(
        packet, static_cast<unsigned char*>(self));
    runtime::StackCookie::Check(cookie);
    return handed;
}

// 0x00857490, 92 bytes. A control message (word 0 zero) for the current key
// (+0x0C equal to +0xD4) moves the handshake on: kind 1 is turned into kind 2
// and sent back (0x008572D0); kind 2 moves state 2 to 4; kind 3 moves state 4
// to 7. Anything else is left alone. No caller reads eax. Message in eax,
// transport in ecx (regparm), no stack words, bare `ret`.
void NFS_REGPARM3 SerialTransport::Answer(void* message, unsigned /*edx*/,
                                void* transport) {
    if (At<unsigned>(message, 0x0) != 0 ||
        At<unsigned>(message, 0xc) != SerialTransport::From(transport).connection_key) {
        return;
    }
    const int kind = At<int>(message, 0x8);
    if (kind == 1) {
        At<int>(message, 0x8) = 2;
        SerialTransport::WriteFrame(static_cast<unsigned char*>(message),
                                     static_cast<unsigned char*>(transport));
    } else if (kind == 2) {
        if (SerialTransport::From(transport).state == 2) {
            SerialTransport::From(transport).state = 4;
        }
    } else if (kind == 3) {
        if (SerialTransport::From(transport).state == 4) {
            SerialTransport::From(transport).state = 7;
        }
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00857410, nfs::net::SerialTransport::SendClose);
NFS_DIAGNOSTIC_CODE(0x00857410, nfs::net::SerialTransport::SendClose);
NFS_BIND_CODE(0x008574f0, nfs::net::SerialTransport::SendOpen);
NFS_DIAGNOSTIC_CODE(0x008574f0, nfs::net::SerialTransport::SendOpen);
NFS_BIND_CODE(0x00857490, nfs::net::SerialTransport::Answer);
NFS_DIAGNOSTIC_CODE(0x00857490, nfs::net::SerialTransport::Answer);

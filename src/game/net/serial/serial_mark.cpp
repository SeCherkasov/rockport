#include "game/net/serial/serial_transport.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

// One more control packet the serial transport sends itself, built like the
// handshake packets of SerialTransport::SendOpen and SendClose.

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

// 0x007D6CB0: the /GS cookie check, the saved word in ecx; keeps eax.

}  // namespace

// 0x00857560, 79 bytes. Sends a control packet in a 0x810-byte record:
// +0x08 = the transport's +0x108, +0x0C = its +0xEC less one, word 0 = 0,
// the rest left as the frame holds it. Answers what 0x008572D0 answers
// (the cookie check keeps eax; the caller 0x00857810 does not read it).
// Thiscall, no stack words, bare `ret`.
int NFS_THISCALL SerialTransport::SendMark(void* self) {
    const unsigned cookie = runtime::StackCookie::Capture();
    unsigned char packet[0x810];
    At<unsigned>(packet, 0x8) = SerialTransport::From(self).next_sequence;
    At<unsigned>(packet, 0xc) = SerialTransport::From(self).expected_sequence - 1u;
    At<unsigned>(packet, 0x0) = 0;
    const int handed = SerialTransport::WriteFrame(static_cast<unsigned char*>(packet), static_cast<unsigned char*>(self));
    runtime::StackCookie::Check(cookie);
    return handed;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00857560, nfs::net::SerialTransport::SendMark);
NFS_DIAGNOSTIC_CODE(0x00857560, nfs::net::SerialTransport::SendMark);

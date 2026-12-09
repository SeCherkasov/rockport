#include "game/net/serial/serial_transport.h"
#include "platform/clock.h"
#include "platform/threads.h"
#include "platform/files.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// The framing step of the serial transport (belongs next to
// audio/serialstate.cpp): a packet wrapped as "GS", length, inverted
// length, body, checksum, CR LF, into one of two 0x800-byte halves, and the
// half handed to the port when the last write is done.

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

// 0x008572D0, 306 bytes. The packet in eax (`mov esi,eax` first) and the
// transport in ebx (`[ebx+0x1914]`, never written), nothing on the stack,
// bare `ret`; the answer -1 (no room) or 0 in eax, which 0x008575B0 tests.
//
// 0x008572D4..0x00857393: with a packet: its size is the word at +0 plus 8;
//   fewer free bytes than size + 8 between +0x1910 and the fill at +0x1914
//   (signed) answers -1. Otherwise at the fill of the half +0x1918 (0x800
//   bytes each from +0x910) go 'G', 'S', the size byte and its complement,
//   the size bytes from packet +8 (dwords then bytes), a 16-bit checksum
//   (sum = sum * 13 + byte) low byte first, then CR LF. The first frame of
//   a half raises the port line (0x00890134 with 2); the fill grows by
//   size + 8 and +0x191C takes the tick count.
// 0x00857399..0x008573F3: a non-empty half is written out (0x00890228 with
//   the written count at +0xC8 and the overlapped block at +0xAC) when the
//   event at +0xBC is signalled; the halves swap and the fill empties.
} // namespace

int SerialTransport::WriteFrame(unsigned char* packet, unsigned char* self) {
    if (packet != nullptr) {
        const int size = At<int>(packet, 0x0) + 8;
        const int pending = SerialTransport::From(self).pending_bytes;
        if (SerialTransport::From(self).write_capacity - pending < size + 8) {
            return -1;
        }
        unsigned char* const out =
            self + 0x910 + (SerialTransport::From(self).write_half << 11) + pending;
        out[0] = 0x47;
        out[1] = 0x53;
        out[2] = packet[0];
        out[3] = static_cast<unsigned char>(~packet[0]);
        ::nfs::CopyBlock(out + 4, packet + 8, static_cast<unsigned>(size));
        unsigned sum = 0;
        for (int i = 0; i < size; ++i) {
            sum = sum * 0xd + out[4 + i];
        }
        out[size + 4] = static_cast<unsigned char>(sum);
        out[size + 5] = static_cast<unsigned char>(sum >> 8);
        out[size + 6] = 0xd;
        out[size + 7] = 0xa;
        if (SerialTransport::From(self).pending_bytes == 0) {
            ::nfs::platform::files::SetSerialMask(SerialTransport::From(self).port, 2u);
        }
        SerialTransport::From(self).pending_bytes += size + 8;
        SerialTransport::From(self).last_send_time = ::nfs::platform::MillisecondTicks();
    }
    if (SerialTransport::From(self).pending_bytes != 0 &&
        ::nfs::platform::WaitForObject(At<void*>(self, 0xbc), 0u) !=
            0x102u) {
        ::nfs::platform::files::Write(
            SerialTransport::From(self).port,
            self + 0x910 + (SerialTransport::From(self).write_half << 11),
            At<unsigned>(self, 0x1914), self + 0xc8, self + 0xac);
        SerialTransport::From(self).write_half ^= 1u;
        SerialTransport::From(self).pending_bytes = 0;
    }
    return 0;
}


// Outside the unnamed namespace: a replacement declared inside one has no
// external symbol and `make abi` reports it missing from the module.
NFS_TAKE_EAX_EBX_CDECL_R(0, int, SerialTransport::WriteFrameEntry, (), SerialTransport::WriteFrame)

}  // namespace nfs::net

NFS_BIND_CODE(0x008572d0, nfs::net::SerialTransport::WriteFrameEntry);
NFS_DIAGNOSTIC_CODE(0x008572d0, nfs::net::SerialTransport::WriteFrameEntry);

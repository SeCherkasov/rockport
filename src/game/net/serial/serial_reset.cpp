#include "game/net/serial/serial_transport.h"
#include "core/hook.h"
#include "core/preserve.h"
#include "platform/clock.h"
namespace nfs::net { namespace {
template<class T> T& At(void* p,unsigned n) { return *reinterpret_cast<T*>(static_cast<unsigned char*>(p)+n); }
} // namespace
// 0x00856FE0, 67 bytes. Clears the serial port's counters in esi (its one
// caller 0x00857E75 has the port there): zero at +0xF8, +0xFC, +0x100,
// +0xE0 and +0xE4, 0x65 at +0x108 and +0xEC, and the tick count less 5000
// at +0x191C. cdecl, bare `ret`.
void SerialTransport::Reset(void* port) {
    At<unsigned>(port, 0xf8) = 0u;
    At<unsigned>(port, 0xfc) = 0u;
    At<unsigned>(port, 0x100) = 0u;
    SerialTransport::From(port).next_sequence = 0x65u;
    At<unsigned>(port, 0xe0) = 0u;
    At<unsigned>(port, 0xe4) = 0u;
    SerialTransport::From(port).expected_sequence = 0x65u;
    SerialTransport::From(port).last_send_time =
        ::nfs::platform::MillisecondTicks() - 5000u;
}

NFS_TAKE_ESI_CDECL_R(0,void,SerialTransport::ResetEntry,(),SerialTransport::Reset)
} // namespace nfs::net
NFS_BIND_CODE(0x00856fe0,nfs::net::SerialTransport::ResetEntry);
NFS_DIAGNOSTIC_CODE(0x00856fe0,nfs::net::SerialTransport::ResetEntry);

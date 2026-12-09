#include "game/net/serial/serial_transport.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// StateClass, EA library unit 27.

namespace nfs::net {
// 0x008582E0, 64 bytes. Class of the state word at +0xD0: 2 and 3 give 2,
// 1 and 7 give 1, 4 and 5 give 3, anything else 4. Cdecl, bare `ret`.
int SerialTransport::State(const void* self) {
    switch (static_cast<const SerialTransport*>(self)->state) {
    case 2:
    case 3:
        return 2;
    case 1:
    case 7:
        return 1;
    case 4:
    case 5:
        return 3;
    default:
        return 4;
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008582e0, nfs::net::SerialTransport::State);
NFS_DIAGNOSTIC_CODE(0x008582e0, nfs::net::SerialTransport::State);

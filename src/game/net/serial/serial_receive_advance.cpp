#include "game/net/serial/serial_transport.h"
#include "game/net/transport/stream_cipher_state.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"


// Bodies of EA library unit 27 that have no file of their own yet.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x008584F0, 66 bytes. Runs 0x00858470 (cdecl, the same four words) and,
// when it does not fail (answer not negative), advances the ring position
// at +0xE4 by +0xD8 modulo +0xDC (signed `idiv`). Its answer is returned.
// Cdecl, bare `ret`.
using Advance8584f0Fn = int(void* self, unsigned first, unsigned second,
                            unsigned third);

int SerialTransport::Receive(void* self, void* out, int capacity,
                   unsigned* tag) {
    const int answer = SerialTransport::Peek(self, out, capacity, tag);
    if (answer >= 0) {
        SerialTransport::From(self).receive_tail =
            (SerialTransport::From(self).receive_stride + SerialTransport::From(self).receive_tail) % SerialTransport::From(self).receive_capacity;
    }
    return answer;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008584f0, nfs::net::SerialTransport::Receive);
NFS_DIAGNOSTIC_CODE(0x008584f0, nfs::net::SerialTransport::Receive);

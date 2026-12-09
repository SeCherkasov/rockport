#include "game/net/transport/stream_cipher_state.h"
#include "core/hook.h"
#include "core/original.h"


// The receiving side of the stream cipher beside Encrypt_85ad10
// (net/release.cpp): the state at +0x8 rather than +0x10A, and the
// flag at +0x4 that the original query at 0x0085AD30 reads.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace


// 0x0085AB60, 41 bytes. A stream with nothing at +0x0 leaves the block as
// it stands; otherwise the block is run through the cipher with the state
// at +0x8 (0x0085AEB0) and +0x4 becomes 1. Cdecl, bare `ret`; nothing
// deliberate in eax, and the callers in net/edstreampump.cpp do not read
// it.
void Decrypt_85ab60(void* self, unsigned char* data, int length) {
    if (At<void*>(self, 0x0) == nullptr) {
        return;
    }
    ::nfs::net::StreamCipherState::Transform(
        &At<unsigned char>(self, 0x8), data, length);
    At<int>(self, 0x4) = 1;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0085ab60, nfs::net::Decrypt_85ab60);
NFS_DIAGNOSTIC_CODE(0x0085ab60, nfs::net::Decrypt_85ab60);

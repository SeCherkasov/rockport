#include "game/net/transport/network_public_key_state.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/memory/byte_memory.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Open a certificate's signature with an authority's public key: the RSA
// operation in a 0x518-byte context on the stack, and the digest taken from
// the tail of the result.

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

// 0x007D6CB0: the /GS cookie check, the saved word in ecx.

}  // namespace

// 0x00858C80, 140 bytes. The digest size in ecx (`mov edi,ecx` at
// 0x00858C9B), the signature length in edx (`mov esi,edx` at 0x00858CA3),
// neither written first, eax not read; then (authority, signature, out) on
// the stack; the caller clears them, bare `ret`. The one caller 0x00858E00
// never reads eax. NFS_REGPARM3 takes eax, edx and ecx in that order, so
// the first parameter stands for the eax the body never reads.
//
// 0x00858C94..0x00858CB2: the key -- the modulus pointer and length at
//   +0x18/+0x1C of the authority, its four-byte exponent at +0x20.
// 0x00858CB7..0x00858CCF: the signature in, the operation run.
// 0x00858CD4..0x00858CF5: the last `size` bytes below the even-rounded
//   signature length of the context copied to out.
void NFS_REGPARM3 NetworkPublicKeyState::OpenSignature(unsigned /*unused_eax*/, unsigned length,
                              unsigned size, unsigned char* authority,
                              const unsigned char* signature,
                              unsigned char* out) {
    const unsigned cookie = runtime::StackCookie::Capture();
    unsigned char context[0x518];
    ::nfs::net::NetworkPublicKeyState::SetKey(
        context, At<void*>(authority, 0x18), At<unsigned>(authority, 0x1c),
        authority + 0x20, 4);
    ::nfs::memory::CopyForward(context, signature, length);
    ::nfs::net::NetworkPublicKeyState::Run(context);
    ::nfs::CopyBlock(out, context + ((length & ~1u) - size), size);
    runtime::StackCookie::Check(cookie);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00858c80, nfs::net::NetworkPublicKeyState::OpenSignature);
NFS_DIAGNOSTIC_CODE(0x00858c80, nfs::net::NetworkPublicKeyState::OpenSignature);

#include "game/string/byte_string.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x007C64E0 (msvc CopyPadded): cdecl, three words, the caller
// drops them (`add esp,0xc`); answers the destination.
// 0x00867030, 35 bytes: clear a 0x14-byte name buffer word by word, then
// copy at most 0x13 characters of the source into it. The buffer arrives
// in eax, outside any convention (`mov edx,eax` and the stores through edx
// before eax is written); the source is the one stack word. No call site
// and no pointer to it remain in the image. cdecl, bare `ret`; the answer
// is what 0x007C64E0 leaves in eax.
char* SetNameBody_867030(char* buffer, const char* source) {
    At<unsigned>(buffer, 0x0) = 0;
    At<unsigned>(buffer, 0x4) = 0;
    At<unsigned>(buffer, 0x8) = 0;
    At<unsigned>(buffer, 0xc) = 0;
    At<unsigned>(buffer, 0x10) = 0;
    return ::nfs::str::bytes::CopyPadded(buffer, source,
                                                           0x13u);
}

}  // namespace

// Outside the unnamed namespace: a replacement declared inside one has no
// external symbol and `make abi` reports it missing from the module.
NFS_TAKE_EAX_CDECL_R(1, char*, SetName_867030,
                     ([[maybe_unused]] const char* source),
                     SetNameBody_867030)

}  // namespace nfs::net

NFS_BIND_CODE(0x00867030, nfs::net::SetName_867030);
NFS_DIAGNOSTIC_CODE(0x00867030, nfs::net::SetName_867030);

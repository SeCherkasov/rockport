#include "game/string/byte_string.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// The web offer's request context (EA library unit 24, the one
// StartRequest_842e20 in net/startrequest.cpp works on).

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x0083A630 -- bounded copy, cdecl, three words (destination, size,
// source); answers the bytes copied.

}  // namespace

// 0x00842580, 39 bytes. Copies `text` into the 0x100-byte field at +0x8
// (0x0083A630) and clears the reply length +0x1210; the copy's answer is
// what eax holds on return. Cdecl, bare `ret`.
int SetName_842580(void* context, const char* text) {
    const int copied = ::nfs::str::bytes::CopyTerminated(
        static_cast<char*>(context) + 0x8, 0x100, text);
    At<int>(context, 0x1210) = 0;
    return copied;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00842580, nfs::net::SetName_842580);
NFS_DIAGNOSTIC_CODE(0x00842580, nfs::net::SetName_842580);

#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int Fetch_83ff70(unsigned* out, int size, unsigned index);
}  // namespace nfs::net



// A front for the packet builder 0x00856070 used by the ping sweep
// (net/pingsweep.cpp, 0x00844410): the four-byte code is fetched first by
// Fetch_83ff70 (net/address.cpp), then handed on in edx with the link in
// ebx.

namespace nfs::net {
namespace {

// 0x00856070 -- build and send the packet: the link in ebx, the code in
// edx, three stack words (text, length, flags; `[ebp+0x8]..[ebp+0x10]`
// behind its aligned frame), caller cleans, answer in eax.
NFS_PASS_EDX_EBX_CDECL_R(3, int, Build_856070Call,
                         ([[maybe_unused]] const char* text,
                          [[maybe_unused]] int length,
                          [[maybe_unused]] int flags,
                          [[maybe_unused]] unsigned code,
                          [[maybe_unused]] void* link),
                         0x00856070u)

}  // namespace

// 0x0083FF70 -- Fetch_83ff70: the word for an index into `out` when the
// size is at least four. cdecl, three words.
using Fetch_8563d0Fn = int(unsigned* out, int size, unsigned index);

// 0x008563D0, 50 bytes. Fetches the code word for `index` into a local
// (the slot `push ecx` reserves at 0x008563D0, size 4), then builds the
// packet with the link in ebx (0x008563EB, first word), the code in edx
// (0x008563F2), text and length as given and flags 0. cdecl, four words,
// bare `ret`; the builder's answer stays in eax (the one caller,
// 0x00844541, does not read it).
int SendCoded_8563d0(void* link, unsigned index, const char* text,
                     int length) {
    unsigned code;
    ::nfs::Named<Fetch_8563d0Fn>(&::nfs::net::Fetch_83ff70)(&code, 4, index);
    return Build_856070Call(text, length, 0, code, link);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008563d0, nfs::net::SendCoded_8563d0);
NFS_DIAGNOSTIC_CODE(0x008563d0, nfs::net::SendCoded_8563d0);

#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Two more fronts for the packet builder 0x00856070, with the code word
// given rather than fetched: flags 0 and flags 1. Belongs next to
// net/codedsend.cpp (SendCoded_8563d0).

namespace nfs::net {
namespace {

// 0x00856070 -- build and send the packet: the link in ebx, the code in
// edx, three stack words (text, length, flags), caller cleans, answer in
// eax.
NFS_PASS_EDX_EBX_CDECL_R(3, int, Build_8563b0Call,
                         ([[maybe_unused]] const char* text,
                          [[maybe_unused]] int length,
                          [[maybe_unused]] int flags,
                          [[maybe_unused]] unsigned code,
                          [[maybe_unused]] void* link),
                         0x00856070u)

}  // namespace

// 0x008563B0 (flags 0) and 0x00856410 (flags 1), 31 bytes each. Build the
// packet with the link in ebx, the code in edx, the text and length as
// given and the flags of the copy, answering the builder's eax. cdecl,
// four words, bare `ret`. No call site in the image.
template <int Flags>
int SendWithCode(void* link, unsigned code, const char* text, int length) {
    return Build_8563b0Call(text, length, Flags, code, link);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008563b0, nfs::net::SendWithCode<0>);
NFS_DIAGNOSTIC_CODE(0x008563b0, nfs::net::SendWithCode<0>);
NFS_BIND_CODE(0x00856410, nfs::net::SendWithCode<1>);
NFS_DIAGNOSTIC_CODE(0x00856410, nfs::net::SendWithCode<1>);

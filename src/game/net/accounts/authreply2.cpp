#include "game/string/byte_string.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// The head of an authentication answer, taken apart on its own; belongs
// next to net/authreply.cpp, whose 0x00835E00 writes the same lines inline.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x0083A630 -- bounded text copy (destination, capacity, source), cdecl,
// three words; its answer is not read here.
using Head835a20CopyFn = int(char* destination, int capacity,
                             const char* source);

// 0x00835A20, 55 bytes. The message's text (+0x10) is copied into the
// session's 0x200-byte buffer at +0x190, or the buffer is emptied when
// there is none; the message's tag (+0xC, read again after the copy) goes
// to +0x18C. Session in esi, message in edi, both read before any write;
// nothing on the stack, cdecl, bare `ret`, no answer. No call site or
// reference remains in the image.
void HeadBody_835a20(void* session, void* message) {
    const char* const text = At<const char*>(message, 0x10);
    if (text != nullptr) {
        ::nfs::str::bytes::CopyTerminated(&At<char>(session, 0x190),
                                              0x200, text);
        At<int>(session, 0x18c) = At<int>(message, 0xc);
        return;
    }
    At<char>(session, 0x190) = 0;
    At<int>(session, 0x18c) = At<int>(message, 0xc);
}

}  // namespace

NFS_TAKE_ESI_EDI_CDECL_R(0, void, Head_835a20,
                         ([[maybe_unused]] void* session,
                          [[maybe_unused]] void* message),
                         HeadBody_835a20)

}  // namespace nfs::net

NFS_BIND_CODE(0x00835a20, nfs::net::Head_835a20);
NFS_DIAGNOSTIC_CODE(0x00835a20, nfs::net::Head_835a20);

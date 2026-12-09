#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// One of the two ways a message goes out (net/sendchat.cpp names both).

namespace nfs::net {

// 0x00848720, 39 bytes. SendDocument (0x00847260, cdecl, six words,
// answers an int) with the channel, the tag 0x53454E44 ('SEND'), then the
// remaining four words in order; its answer stays in eax. Called from
// 0x008386B0. cdecl, five words, `ret`.
using Send848720Fn = int(void* channel, unsigned tag, char* message,
                         void* handler, void* owner, void* context);

int Send_848720(void* channel, char* message, void* handler, void* owner,
                void* context) {
    return ::nfs::CodeAt<Send848720Fn>(0x00847260u)(
        channel, 0x53454e44u, message, handler, owner, context);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00848720, nfs::net::Send_848720);
NFS_DIAGNOSTIC_CODE(0x00848720, nfs::net::Send_848720);

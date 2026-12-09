#include "game/net/transport/socketrecordprefix.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// The remaining holder-to-socket listen entry.

namespace nfs::net {

// 0x00859E30, 15 bytes. Replaces the first word by the word it points to
// and tail jumps to 0x0084B080, which reads only its two stack words.
// Called from 0x00851AE0. cdecl, two words, bare `ret` (the callee's).
int Listen_859e30(void** holder, int backlog) {
    return SocketRecordPrefix::Listen(static_cast<SocketRecordPrefix*>(*holder), backlog);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00859e30, nfs::net::Listen_859e30);
NFS_DIAGNOSTIC_CODE(0x00859e30, nfs::net::Listen_859e30);

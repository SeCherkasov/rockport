#include "core/original_data/shared/text_tokens.h"
#include "game/string/byte_string.h"
#include "game/net/sessions/session_request_queue.h"
#include "game/net/parameters/escaped_parameter.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// OnConnectResponse, EA library unit 23.


namespace nfs::net {
const char* FormatSixBytes_83fcf0();
void Answer_835e00(void*, void* message, void* session);
}  // namespace nfs::net

namespace nfs::sweep17 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline char* Bytes(void* base, unsigned offset) {
    return reinterpret_cast<char*>(static_cast<unsigned char*>(base) + offset);
}

// ---------------------------------------------------------------------------
// The four-character tags, in the byte order the record carries them.

constexpr unsigned kTagConn = 0x636f6e6eu;  // 'conn'
constexpr unsigned kTagAuth = 0x61757468u;  // 'auth'
constexpr unsigned kTagDisc = 0x64697363u;  // 'disc'
constexpr unsigned kTagDown = 0x646f776eu;  // 'down'
constexpr unsigned kTagTime = 0x74696d65u;  // 'time'

// The literals the image carries. Read through their addresses so that the
// addresses are what end up in the instructions, as they are in the original.
inline const char* Literal(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

// ===========================================================================
// 0x008360C0. The connect response. The status line of the answer is taken
// over into the session, and its tag remembered. A 'conn' that arrives while a
// login is worth attempting builds the login request out of the peer's name,
// its password and the six-byte address, and posts it under 'auth'; otherwise
// the state 2 is queued and the login marked not attempted. A 'disc' clears
// the login mark and remembers itself as the reason -- unless the reason
// already given is 'down' or 'time', which are kept.
void OnConnectResponse_8360c0(void*, void* message, void* self) {
    const char* const status = At<const char*>(message, 0x10);
    if (status != nullptr) {
        nfs::str::bytes::CopyTerminated(Bytes(self, 0x190), 0x200, status);
    } else {
        At<char>(self, 0x190) = '\0';
    }
    At<unsigned>(self, 0x18c) = At<unsigned>(message, 0xc);

    if (At<unsigned>(message, 0x8) == kTagConn) {
        if (At<unsigned char>(self, 0x8e9) == 1) {
            char* const request = Bytes(self, 0x5c8);
            *request = '\0';
            nfs::net::PutEscapedParameter(request, 0x300, Literal(NFS_AT(nameFieldToken)),
                                       Bytes(self, 0x100));
            ::nfs::str::bytes::CopyPaddedTerminated(Bytes(self, 0x390), Bytes(self, 0x100), 0x14u);
            nfs::net::PutEscapedParameter(request, 0x300, Literal(NFS_AT(rdata_008B6D24)),
                                       Bytes(self, 0x120));
            nfs::net::PutEscapedParameter(request, 0x300, Literal(NFS_AT(rdata_008C625C, 0x8)),
                                       nfs::net::FormatSixBytes_83fcf0());
            At<int>(self, 0x6c) = nfs::net::SessionRequestQueue::SendRequest(
                At<nfs::net::SessionRequestQueue*>(self, 0x0), kTagAuth, request,
                nfs::net::SessionRequestQueue::ReplyWith(&nfs::net::Answer_835e00), self);
            At<int>(self, 0x5c) = 1;
        } else {
            int pending = At<int>(self, 0x58);
            if (pending < 0xf) {
                ++pending;
                At<int>(self, 0x58) = pending;
                At<unsigned>(self, 0x18 + 4u * static_cast<unsigned>(pending)) = 2u;
            }
            At<int>(self, 0x5c) = 0;
        }
    }

    if (At<unsigned>(message, 0x8) == kTagDisc) {
        At<int>(self, 0x5c) = 2;
        At<unsigned>(self, 0x60) = 0;
        At<unsigned char>(self, 0x8e9) = 0;
        const unsigned reason = At<unsigned>(message, 0xc);
        if (reason != kTagDown && reason != kTagTime) {
            At<unsigned>(self, 0x18c) = kTagDisc;
        }
    }
}

}  // namespace nfs::sweep17

// ======================================================= registration ====

NFS_BIND_CODE(0x008360c0, nfs::sweep17::OnConnectResponse_8360c0);
NFS_DIAGNOSTIC_CODE(0x008360c0, nfs::sweep17::OnConnectResponse_8360c0);

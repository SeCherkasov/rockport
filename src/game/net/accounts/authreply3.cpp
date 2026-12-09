#include "game/net/sessions/session_request_queue.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/string/byte_string.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
const char* FormatSixBytes_83fcf0();

}  // namespace nfs::net



// Belongs next to net/authreply.cpp, whose Answer_835e00 calls this body
// through its LOCAL_PASS_ESI_EDI_EBX_CDECL2 thunk (Post): the request that
// carries the machine address and, for the persona step, the device name.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

// 0x0083FCF0, cdecl, nothing: the six address bytes as text.
using Mac8359a0Fn = const char*();
// 0x0083C880, cdecl, four words: put `name`=`value` into the text.
// 0x00840C60, cdecl, two words: the field under a tag.
using Field8359a0Fn = const char*(void* self, unsigned tag);

namespace {

// 0x008359A0, 128 bytes. "MAC" (0x008C6264) with the address text
// (0x0083FCF0) goes into `out` of `capacity` bytes. For the code 'sper'
// (0x70657273), unless the field 'vers' (0x76657273) of the link begins
// with "FLM/" (0x008C625C, four bytes, 0x007C9470; the skip is on zero),
// "CDEV" (0x008C6254) with the text at +0x8C8 is put into the 0x300 bytes
// at +0x5C8. Then the request is sent (0x008406C0: link [+0x00], code,
// out, callback, session), its answer kept at +0x6C, and +0x5C set to 1.
// Register arguments: ebx = code, esi = session, edi = out; two stack
// words (capacity, callback); bare `ret`, eax not read by the caller.
void PostBody_8359a0(unsigned code, void* session, char* out, int capacity,
                     const void* callback) {
    const char* const mac = ::nfs::Named<Mac8359a0Fn>(&::nfs::net::FormatSixBytes_83fcf0)();
    ::nfs::net::PutEscapedParameter(out, capacity,
                                            Text(NFS_AT(rdata_008C625C, 0x8)), mac);
    if (code == 0x70657273u) {
        const char* const version = ::nfs::CodeAt<Field8359a0Fn>(0x00840c60u)(
            At<void*>(session, 0x00), 0x76657273u);
        if (::nfs::str::bytes::ComparePrefix(
                version, Text(NFS_AT(rdata_008C625C)), 4u) != 0) {
            unsigned char* const base = static_cast<unsigned char*>(session);
            ::nfs::net::PutEscapedParameter(
                reinterpret_cast<char*>(base + 0x5c8), 0x300,
                Text(NFS_AT(rdata_008C6254)),
                reinterpret_cast<const char*>(base + 0x8c8));
        }
    }
    At<int>(session, 0x6c) = SessionRequestQueue::SendRequest(
        At<SessionRequestQueue*>(session, 0x00), code, out,
        static_cast<SessionRequestQueue::ReplyTarget>(reinterpret_cast<unsigned>(callback)),
        session);
    At<unsigned>(session, 0x5c) = 1;
}

}  // namespace

NFS_TAKE_EBX_ESI_EDI_CDECL_R(2, void, Post_8359a0,
                             ([[maybe_unused]] unsigned code,
                              [[maybe_unused]] void* session,
                              [[maybe_unused]] char* out,
                              [[maybe_unused]] int capacity,
                              [[maybe_unused]] const void* callback),
                             PostBody_8359a0)

}  // namespace nfs::net

NFS_BIND_CODE(0x008359a0, nfs::net::Post_8359a0);
NFS_DIAGNOSTIC_CODE(0x008359a0, nfs::net::Post_8359a0);

#include "game/net/parameters/escaped_parameter.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// The "PROMO" entry of a session's parameter text: the text of 0x1000
// characters lives at +0x210 of the handle, and the value is the string at
// +0x4F8 of the record 0x00843DD0 fills (the caller, 0x0078D430 in
// net/lib00helpers.cpp, checks it first).

namespace nfs::net {

// 0x0083C880, PutEscapedParameter (net/paramtext.cpp): cdecl, four words.

// 0x00843F10, 40 bytes. Puts the record's string at +0x4F8 under the name
// "PROMO" (0x008C6CB0) into the handle's text at +0x210, capacity 0x1000;
// 0x0083C880's answer stays in eax and is ours. Cdecl, bare `ret`.
int PutPromo_843f10(void* handle, void* record) {
    return ::nfs::net::PutEscapedParameter(
        static_cast<char*>(handle) + 0x210, 0x1000,
        reinterpret_cast<const char*>(NFS_AT(rdata_008C6CB0)),
        static_cast<const char*>(record) + 0x4f8);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00843f10, nfs::net::PutPromo_843f10);
NFS_DIAGNOSTIC_CODE(0x00843f10, nfs::net::PutPromo_843f10);

#include "game/net/parameters/escaped_parameter.h"
#include "game/string/byte_string.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Bodies of EA library unit 25 that have no file of their own yet.

namespace nfs::net {
// 0x008485A0, 58 bytes. Stores the pair into the text at +0x2D4 of the
// object (0x0083C880, cdecl, four words: text, 0x100, name, value) when
// the name (third argument) is exactly two characters long and the value
// (second argument) is not empty. eax is the name on every skipped path,
// the callee's answer otherwise. cdecl, ret.

int Store_8485a0(void* self, const char* value, const char* name) {
    if (name[0] == 0 || name[1] == 0 || name[2] != 0 || value[0] == 0) {
        return reinterpret_cast<int>(name);
    }
    return ::nfs::net::PutEscapedParameter(
        static_cast<char*>(self) + 0x2d4, 0x100, name, value);
}

}  // namespace nfs::net

namespace nfs::net {
// 0x008485F0, 30 bytes. Copies the text (second word) into the 0x80-byte
// buffer at +0x3D4 with 0x0083A630 (cdecl, three words). Answers its
// result. cdecl, `ret`.

int SetName_8485f0(void* self, const char* text) {
    return ::nfs::str::bytes::CopyTerminated(
        static_cast<char*>(self) + 0x3d4, 0x80, text);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008485a0, nfs::net::Store_8485a0);
NFS_DIAGNOSTIC_CODE(0x008485a0, nfs::net::Store_8485a0);
NFS_BIND_CODE(0x008485f0, nfs::net::SetName_8485f0);
NFS_DIAGNOSTIC_CODE(0x008485f0, nfs::net::SetName_8485f0);

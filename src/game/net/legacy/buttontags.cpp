#include "game/string/byte_string.h"
#include "game/net/parameters/form_button_reader.h"
#include "game/string/formatting/formatter.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
}  // namespace nfs::net



// Reading a numbered button entry (BTN<n>) out of a record's name=value
// text at +0x210.

namespace nfs::net {

// 0x00842130, 139 bytes. Prints "BTN<index>" (0x008C6A30, 0x007C6100)
// into a 0x20-byte frame key, finds that name in the text at record +0x210
// (0x0083A670) and copies its value into a 0x40-byte frame buffer
// (0x0083B210 with the default "" at 0x00890978). A non-empty value goes to
// `out`: a leading '^' is kept as the first byte and dropped from the rest,
// any other value gets a ' ' in front; the rest is copied into out + 1 with
// room 0x28 (0x0083A630). The /GS cookie (0x00906980, check 0x007D6CB0)
// guards only the original's frame. Cdecl, `ret`.

void FormButtonReader::Read(const void* record, char* out, int index) {
    char key[0x20];
    char value[0x40];
    ::nfs::str::format::PrintfFormatter::PrintBuffer(
        key, reinterpret_cast<const char*>(NFS_AT(rdata_008C6A30)), index);
    const char* const found = ::nfs::net::ParameterLookup::Find(
        static_cast<const char*>(record) + 0x210, key);
    ::nfs::net::ParameterValueReader::Read(
        found, value, 0x40, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)));
    if (value[0] == 0) {
        return;
    }
    const char* rest;
    if (value[0] == 0x5e) {
        out[0] = 0x5e;
        rest = value + 1;
    } else {
        out[0] = 0x20;
        rest = value;
    }
    ::nfs::str::bytes::CopyTerminated(out + 1, 0x28, rest);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00842130, nfs::net::FormButtonReader::Read);
NFS_DIAGNOSTIC_CODE(0x00842130, nfs::net::FormButtonReader::Read);

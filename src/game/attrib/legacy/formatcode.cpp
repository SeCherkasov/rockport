#include "core/field.h"
#include "game/string/formatting/formatter.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/attrib/original_data/objects.h"



namespace nfs::attrib {

namespace {

inline const char* ImageText(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

// 0x005C7880, 104 bytes. Writes a four-character code in braces into
// `out`: '{', then either the four bytes of `code` from the top down, or
// with `split` its top two bytes followed by its low half as "%04x"
// (0x7C6100); then '}' and a terminator. Cdecl, three arguments, bare
// `ret`.
void FormatCode_5c7880(unsigned code, unsigned char split, char* out) {
    *out = '{';
    char* cursor = out + 1;
    unsigned value = code;
    unsigned count = 4;
    if (split != 0) {
        value = code >> 16;
        count = 2;
    }
    for (unsigned left = count; left != 0; --left) {
        *cursor = static_cast<char>(value >> (left * 8u - 8u));
        ++cursor;
    }
    if (split != 0) {
        ::nfs::str::format::PrintfFormatter::PrintBuffer(cursor, ImageText(NFS_AT(rdata_008A3338)),
                                     code & 0xffffu);
        cursor += 4;
    }
    cursor[0] = '}';
    cursor[1] = '\0';
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005c7880, nfs::attrib::FormatCode_5c7880);
NFS_DIAGNOSTIC_CODE(0x005c7880, nfs::attrib::FormatCode_5c7880);

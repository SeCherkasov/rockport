#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// EscapeWide, zFEng.obj.

namespace nfs::frontend {
// 0x005AFDA0, 91 bytes. Narrows a wide string for a script: characters
// from 0x1F to 0x7F (signed compare) are copied as their low byte, any
// other becomes a backslash, its decimal value (0x005AFB20, value in eax,
// buffer in ecx, answers the end) and another backslash. A null or empty
// source writes an empty string. ecx is not read: stdcall, `ret 0x8`.
using Decimal5afda0Fn = char* NFS_REGPARM3(int value, unsigned unused_edx,
                                           char* out);

void NFS_THISCALL EscapeWide_5afda0(void* /*self*/, char* out, const short* text) {
    if (text == nullptr || *text == 0) {
        *out = '\0';
        return;
    }
    short c = *text;
    do {
        if (c >= 0x1f && c <= 0x7f) {
            *out++ = static_cast<char>(c);
        } else {
            *out = '\\';
            out = ::nfs::CodeAt<Decimal5afda0Fn>(0x005afb20u)(c, 0u, out + 1);
            *out++ = '\\';
        }
        ++text;
        c = *text;
    } while (c != 0);
    *out = static_cast<char>(c);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005afda0, nfs::frontend::EscapeWide_5afda0);
NFS_DIAGNOSTIC_CODE(0x005afda0, nfs::frontend::EscapeWide_5afda0);

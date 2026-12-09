#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int FormatDollarHex_83ffa0(char* destination, const unsigned* source);
}  // namespace nfs::net



// Fills an empty text with the "$%08x" spelling of a word through
// FormatDollarHex_83ffa0 (net/address.cpp). No reference to the body is
// left in the image; placed with its one callee.

namespace nfs::net {

// 0x0083FFA0, FormatDollarHex_83ffa0 (net/address.cpp): cdecl, two words.
using Format845130Fn = int(char* destination, const unsigned* source);

// 0x00845130, 28 bytes. When the text in eax is empty (first byte zero)
// and `value` is not zero, formats `value` into it, handing the callee the
// address of its own stack argument (`lea ecx,[esp+0x4]` at 0x0084513D).
// The text comes in eax, `value` on the stack, the caller cleans:
// NFS_REGPARM3 with edx and ecx unread, bare `ret`. No caller reads eax.
void NFS_REGPARM3 FormatIfEmpty_845130(char* text, int /*edx*/,
                                       int /*ecx*/, unsigned value) {
    if (text[0] != 0) {
        return;
    }
    if (value == 0) {
        return;
    }
    ::nfs::Named<Format845130Fn>(&::nfs::net::FormatDollarHex_83ffa0)(text, &value);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00845130, nfs::net::FormatIfEmpty_845130);
NFS_DIAGNOSTIC_CODE(0x00845130, nfs::net::FormatIfEmpty_845130);

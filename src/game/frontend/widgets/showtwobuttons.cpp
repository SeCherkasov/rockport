#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
}  // namespace nfs::str



// ShowTwoButtons, zFe2.obj.

namespace nfs::frontend {
// 0x00598DD0, 138 bytes. Two-button dialog from a localized format: the
// string of the ninth argument (0x56bb80, key in edx, falling back to
// 0x9BB9CCC3) is copied into a 0x200-byte frame buffer (0x460ca0) and
// shown through ShowTwoButtons (0x598ae0) with the first seven arguments,
// 0, 0, the eighth and the variadic tail after the key; its answer is
// kept in eax. Cdecl, variadic, bare ret.
void* ShowTwoButtons_598dd0(unsigned a0, unsigned a1, unsigned a2,
                            unsigned a3, unsigned a4, unsigned a5,
                            unsigned a6, unsigned a7, unsigned key, ...) {
    using SearchFn = const char* NFS_REGPARM3(unsigned, unsigned);
    using CopyFn = char* (char*, const char*, int);
    using ShowFn = void*(unsigned, unsigned, unsigned, unsigned, unsigned,
                         unsigned, unsigned, unsigned, unsigned, unsigned,
                         const char*, void*);
    const char* text = ::nfs::CodeAt<SearchFn>(0x0056bb80u)(0, key);
    if (text == nullptr) {
        text = ::nfs::CodeAt<SearchFn>(0x0056bb80u)(0, 0x9bb9ccc3u);
    }
    char buffer[0x200];
    ::nfs::CodeAt<CopyFn>(0x00460ca0u)(buffer, text, 0x200);
    __builtin_va_list arguments;
    __builtin_va_start(arguments, key);
    void* const shown = ::nfs::CodeAt<ShowFn>(0x00598ae0u)(
        a0, a1, a2, a3, a4, a5, a6, 0, 0, a7, buffer,
        reinterpret_cast<void*>(arguments));
    __builtin_va_end(arguments);
    return shown;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00598dd0, nfs::frontend::ShowTwoButtons_598dd0);
NFS_DIAGNOSTIC_CODE(0x00598dd0, nfs::frontend::ShowTwoButtons_598dd0);

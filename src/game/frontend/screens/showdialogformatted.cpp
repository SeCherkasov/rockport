#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// ShowDialogFormatted, zFe2.obj.

namespace nfs::frontend {
// 0x00598F50, 74 bytes. The variadic front of 0x00598E60 (cdecl, thirteen
// words): the twelve named words are passed on in order and the thirteenth
// is the address of the variadic part (`lea eax,[esp+0x34]`). The answer
// is the dialog 0x00598E60 leaves in eax (0x005983C0 answers it), which
// the caller 0x007919BA stores. cdecl, bare `ret`.
using Show598f50Fn = void*(unsigned, unsigned, unsigned, unsigned, unsigned,
                           unsigned, unsigned, unsigned, unsigned, unsigned,
                           unsigned, const char*, void*);

void* ShowDialogFormatted_598f50(unsigned a1, unsigned a2, unsigned a3,
                                 unsigned a4, unsigned a5, unsigned a6,
                                 unsigned a7, unsigned a8, unsigned a9,
                                 unsigned a10, unsigned a11,
                                 const char* format, ...) {
    __builtin_va_list rest;
    __builtin_va_start(rest, format);
    void* const shown = ::nfs::CodeAt<Show598f50Fn>(0x00598e60u)(
        a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, format,
        reinterpret_cast<void*>(rest));
    __builtin_va_end(rest);
    return shown;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00598f50, nfs::frontend::ShowDialogFormatted_598f50);
NFS_DIAGNOSTIC_CODE(0x00598f50, nfs::frontend::ShowDialogFormatted_598f50);

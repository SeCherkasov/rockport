#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// AlignUp, zGameplay.obj.

namespace nfs::race {
// 0x005E19B0, 22 bytes. Rounds `*value` up to a multiple of the power of
// two `align`: (*value + align - 1) & ~(align - 1). `value` stays in eax.
// Cdecl, two words, bare `ret`.
unsigned* AlignUp_5e19b0(unsigned* value, unsigned align) {
    *value = (*value + align - 1u) & ~(align - 1u);
    return value;
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005e19b0, nfs::race::AlignUp_5e19b0);
NFS_DIAGNOSTIC_CODE(0x005e19b0, nfs::race::AlignUp_5e19b0);

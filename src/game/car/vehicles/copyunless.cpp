#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"

// CopyUnless, zPhysics.obj.

namespace nfs::car {
// 0x0066F2B0, 96 bytes. remove_copy_if over 0x18-byte elements: every
// element of [first, last) the predicate (cdecl, one word, answers in al)
// rejects is copied word by word to the output, which is answered. An
// empty range answers the output untouched. Cdecl, bare `ret`.
using Keep66f2b0PredFn = bool(void* element);

unsigned char* CopyUnless_66f2b0(unsigned char* first, unsigned char* last,
                                 unsigned char* out,
                                 Keep66f2b0PredFn* reject) {
    for (; first != last; first += 0x18) {
        if (!reject(first)) {
            ::nfs::CopyWords(out, first, 6u);
            out += 0x18;
        }
    }
    return out;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0066f2b0, nfs::car::CopyUnless_66f2b0);
NFS_DIAGNOSTIC_CODE(0x0066f2b0, nfs::car::CopyUnless_66f2b0);

#include "core/hook.h"
#include "core/original.h"

// CopyCountedRange, zFoundation.obj.

namespace nfs::stl {
// 0x005D4E80 and 0x005D4EB0 -- the same thirty-nine bytes twice, one copy per
// translation unit. Walk [first, last) of counted handles, raise each one's
// count and publish it to the destination. cdecl, three words, and the answer
// left in eax is where the destination ended.
//
// The null test guards the store but not the step: a null destination is still
// advanced by four every turn, so only the first turn is actually skipped.
// That is the original's own arithmetic and it is kept -- which is also why
// the three walk as addresses rather than as pointers.
unsigned CopyCountedRange_5d4e80(unsigned first, unsigned last, unsigned dest) {
    while (first != last) {
        if (dest != 0u) {
            unsigned* const node = *reinterpret_cast<unsigned**>(first);
            ++*node;
            *reinterpret_cast<unsigned**>(dest) = node;
        }
        first += 4u;
        dest += 4u;
    }
    return dest;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x005d4e80, nfs::stl::CopyCountedRange_5d4e80);
NFS_DIAGNOSTIC_CODE(0x005d4e80, nfs::stl::CopyCountedRange_5d4e80);
NFS_BIND_CODE(0x005d4eb0, nfs::stl::CopyCountedRange_5d4e80);
NFS_DIAGNOSTIC_CODE(0x005d4eb0, nfs::stl::CopyCountedRange_5d4e80);

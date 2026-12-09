#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::dead {
bool ValidateChunks_45d770(void* node, int expected, int* used, int limit, const void* low, const void* high);
}  // namespace nfs::dead



// The front door of the chunk-block check 0x0045D770 (bChunk walking in
// zBWare.obj; the walk is in dead/arctangent2.cpp): nothing references
// it, and it is placed with the chunk code of file by content.

namespace nfs::file {

// 0x0045D770 -- whether a block of chunks adds up: the block, its expected
// length, the running length, the limit, and the low and high ends the walk
// may touch. Cdecl, `ret`, the answer in al.
using Validate45d830Fn = bool(void* block, int expected, int* used,
                              int limit, const void* low, const void* high);

// 0x0045D830, 39 bytes. Checks the whole block: expected length and limit
// both the length, a running length starting at zero on the stack, and the
// block's own two ends as bounds. The callee's answer goes back. Cdecl,
// `ret`.
bool ValidateBlock_45d830(void* block, int length) {
    int used = 0;
    return ::nfs::Named<Validate45d830Fn>(&::nfs::dead::ValidateChunks_45d770)(
        block, length, &used, length, block,
        static_cast<unsigned char*>(block) + length);
}

}  // namespace nfs::file

NFS_BIND_CODE(0x0045d830, nfs::file::ValidateBlock_45d830);
NFS_DIAGNOSTIC_CODE(0x0045d830, nfs::file::ValidateBlock_45d830);

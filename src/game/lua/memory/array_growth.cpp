#include "game/lua/memory/block_allocator.h"
#include "core/hook.h"

namespace nfs::lua {
void RunError_613880(void* state, const char* format, ...);

void* BlockAllocator::GrowArray(ValueStack* state, void* block, int* count, int size,
                                int limit, const char* message, int kind) {
    // Choose the element capacity before calling the allocator. A returning
    // error callback retains the doubled capacity, as in the native operation.
    const int current = *count;
    int grown = current * 2;
    if (grown < 4) {
        grown = 4;
    } else if (current >= limit / 2) {
        if (current < limit - 4) {
            grown = limit;
        } else {
            RunError_613880(state, message);
        }
    }

    // The error callback can change the count cell: read the old byte size
    // after it, while retaining the capacity selected from the original count.
    void* const answer = Resize(state, block, static_cast<unsigned>(*count * size),
                                static_cast<unsigned>(grown * size), kind);
    *count = grown;
    return answer;
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x00615470, nfs::lua::BlockAllocator::GrowArray);
NFS_DIAGNOSTIC_CODE(0x00615470, nfs::lua::BlockAllocator::GrowArray);

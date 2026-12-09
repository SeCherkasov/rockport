#pragma once

#define NFS_ASM_TRUNCATE_X87 "nfs_math_truncate_x87"

namespace nfs::math {

// Assembly boundary: consumes ST0, returns EDX:EAX, and takes no stack arguments.
__attribute__((naked)) void TruncateX87ToInt64() asm(NFS_ASM_TRUNCATE_X87);

// Preserve call sites that materialize the target in a register before calling.
[[gnu::always_inline]] inline auto* LoadX87TruncationEntry() {
    void (*entry)();
    asm volatile("movl $" NFS_ASM_TRUNCATE_X87 ", %0" : "=r"(entry));
    return entry;
}

}  // namespace nfs::math

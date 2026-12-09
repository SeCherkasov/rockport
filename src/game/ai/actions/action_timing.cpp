#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/ai/actions/action_timing.h"

#include "core/hook.h"
#include "game/sim/clock.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {

// Native 408220 keeps the clock's x87 result wide, reads the caller's actual
// timestamp home after the call, then returns AL while retaining the other
// EAX bytes. This short ABI/FP sequence also preserves ordered-NaN status.
__attribute__((naked)) bool NFS_STDCALL HasElapsedTwoSeconds(float) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset 5, -8\n\t"
        "movl %%esp, %%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "andl $-16, %%esp\n\t"
        "call %P[clock]\n\t"
        "fsubs 8(%%ebp)\n\t"
        "fcomps %[limit]\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne 1f\n\t"
        "movb $1, %%al\n\t"
        "jmp 2f\n\t"
        "1: xorb %%al, %%al\n\t"
        "2: movl %%ebp, %%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_restore 5\n\t"
        ".cfi_def_cfa 4, 4\n\t"
        "ret $4"
        :
        : [clock] "i" (&::nfs::sim::SimulationClock::ElapsedSeconds),
          [limit] "m" (::nfs::copy::earlySharedFloatTwo)
        : "eax", "ecx", "edx", "st", "cc", "memory");
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00408220, nfs::ai::HasElapsedTwoSeconds);
NFS_DIAGNOSTIC_CODE(0x00408220, nfs::ai::HasElapsedTwoSeconds);

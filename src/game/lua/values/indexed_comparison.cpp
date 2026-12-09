#include "game/lua/values/indexed_comparison.h"
#include "game/lua/values/value_ordering.h"
#include "core/hook.h"

namespace nfs::lua {
int IndexedComparison::LessThan(ValueStack* state, const volatile int* indices) {
    const Value* const left = state->Find(indices[0]);
    const Value* const right = state->Find(indices[1]);
    if (left == nullptr || right == nullptr) return 0;
    OrderingComparisonArguments arguments{state, left, right};
    return ValueOrdering::LessThan(arguments);
}

// The historical name is retained only at the native ABI boundary. 60AFF0
// calls the less-than operation, not Lua equality.
int __attribute__((naked, noipa)) Equal_60aff0(void*, int, int) {
    asm volatile("leal 8(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl 8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
                 : : "i"(&IndexedComparison::LessThan) : "memory");
}
}  // namespace nfs::lua
NFS_BIND_CODE(0x0060aff0, nfs::lua::Equal_60aff0);
NFS_DIAGNOSTIC_CODE(0x0060aff0, nfs::lua::Equal_60aff0);

#include "game/containers/key_heap_ordering.h"
#include "core/hook.h"

namespace nfs::containers {
namespace {
extern "C" __attribute__((noipa, force_align_arg_pointer))
void* KeyHeapPairPivotIncoming(volatile KeyHeapPivotArguments* arguments) {
    return KeyHeapOrdering::SelectPairPivotIncoming(arguments);
}
extern "C" __attribute__((noipa, force_align_arg_pointer))
unsigned KeyHeapResolversExtractIncoming(const volatile KeyHeapExtractionArguments* arguments) {
    return KeyHeapOrdering::ExtractResolversToIncoming(arguments);
}
extern "C" __attribute__((noipa, force_align_arg_pointer))
unsigned KeyHeapBuiltinsExtractIncoming(const volatile KeyHeapExtractionArguments* arguments) {
    return KeyHeapOrdering::ExtractBuiltinsToIncoming(arguments);
}
__attribute__((naked, noipa)) void* PairPivotEntry() {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "addl $4, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "ret"
                 : : "i"(&KeyHeapPairPivotIncoming)
                 : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa)) unsigned ResolversExtractEntry() {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "addl $4, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "ret"
                 : : "i"(&KeyHeapResolversExtractIncoming)
                 : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa)) unsigned BuiltinsExtractEntry() {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "addl $4, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -4\n\t"
                 "ret"
                 : : "i"(&KeyHeapBuiltinsExtractIncoming)
                 : "eax", "ecx", "edx", "memory");
}
}  // namespace
}  // namespace nfs::containers

NFS_BIND_CODE(0x004c7390, nfs::containers::PairPivotEntry);
NFS_DIAGNOSTIC_CODE(0x004c7390, nfs::containers::PairPivotEntry);
NFS_BIND_CODE(0x005d3740, nfs::containers::PairPivotEntry);
NFS_DIAGNOSTIC_CODE(0x005d3740, nfs::containers::PairPivotEntry);
NFS_BIND_CODE(0x005d37d0, nfs::containers::PairPivotEntry);
NFS_DIAGNOSTIC_CODE(0x005d37d0, nfs::containers::PairPivotEntry);
NFS_BIND_CODE(0x005d3af0, nfs::containers::ResolversExtractEntry);
NFS_DIAGNOSTIC_CODE(0x005d3af0, nfs::containers::ResolversExtractEntry);
NFS_BIND_CODE(0x005d3b30, nfs::containers::BuiltinsExtractEntry);
NFS_DIAGNOSTIC_CODE(0x005d3b30, nfs::containers::BuiltinsExtractEntry);
